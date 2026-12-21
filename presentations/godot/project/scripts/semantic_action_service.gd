extends Node
const Contract = preload("res://scripts/management_contract.gd")
const Action = Contract.ManagementAction
const Status = Contract.ManagementStatus
# Single owner of the ordered semantic management channel. Views own only tickets.
# Requests reach DF in submission order. Consecutive reads share one safe point
# when the transport supports it, so a window's independent reads cost one
# round trip together. A mutation or catalog claim always travels alone: every
# earlier reply has been observed before it is sent, and nothing follows it
# until its own receipt.
signal session_changed
signal completed(ticket: int, result: Dictionary)
var world
var _split_payload := false
var timeout_seconds := 15.0
var retention_limit := 128
var _next_ticket := 1
var _queue: Array[int] = []
var _requests: Dictionary = {}
var _results: Dictionary = {}
var _outcomes: Dictionary = {}
# Sent tickets awaiting receipts, oldest first; _active is the oldest.
var _flight: Array[int] = []
var _window := 1
var _active := 0
# Read-ahead tickets whose reply arrived before anyone asked for it. They are
# kept only until the end of the poll that received them.
var _held: Array[int] = []
var _ready: Array[int] = []
var _epoch := 0
var _generation := -1
var _invalidating := false
var _transport_lost := false
var _bootstrap := false
var _needs_claim := false
var _claim_delay := 0.0
var _claim_refusal := ""
var _continuation_ticket := 0
var _continuation_domain := ""
var _continuation_used := false
# The ticket the latest submit() returned. Panels call read_ahead() right after
# their own submit(), so this is the owner of the predictions it makes.
var _last_submitted := 0

func configure(source, bootstrap := false) -> void:
	_bootstrap = bootstrap; _needs_claim = bootstrap; _claim_delay = 0.0
	world = source
	_split_payload = world.has_method("poll_management_header") and world.has_method("management_payload")
	_window = maxi(1, int(world.set_management_pipelined(true))) if _split_payload and world.has_method("set_management_pipelined") else 1
	world.reconnect_management()

func submit(domain: String, request: Dictionary, observer: Callable) -> int:
	_last_submitted = 0
	if _invalidating or _transport_lost: return 0
	for candidate in _requests:
		if not _adoptable(candidate, domain, request): continue
		# The predicted read is already queued, sent or answered: this
		# submission takes it over instead of asking DF again. Its owner can no
		# longer withdraw it, and the rest of that owner's predictions now
		# follow this ticket, which the reader holds from here on.
		var ahead: Dictionary = _requests[candidate]
		var owner: int = ahead.get("owner", 0)
		ahead.ahead = false; ahead.observer = observer; ahead.erase("owner")
		if owner != 0:
			for other in _requests:
				if _requests[other].get("owner", 0) == owner: _requests[other].owner = candidate
		if _held.has(candidate):
			_held.erase(candidate); _ready.append(candidate)
		_last_submitted = candidate
		return candidate
	_drop_stale(domain, request)
	var ticket := _next_ticket
	_next_ticket += 1
	_requests[ticket] = {"domain": domain, "request": request.duplicate(true),
		"observer": observer, "detached": false, "sequence": 0, "elapsed": 0.0, "unknown": false}
	_queue.append(ticket)
	_last_submitted = ticket
	return ticket

# Whether submit(domain, request) may take over predicted `ticket`. A
# prediction made before a change to DF was submitted may be answered from the
# state before that change: never hand it to a reader that asked afterwards.
func _adoptable(ticket: int, domain: String, request: Dictionary) -> bool:
	var item: Dictionary = _requests[ticket]
	return item.get("ahead", false) and not item.unknown and not item.get("stale", false) and item.domain == domain and item.request == request and not _barrier_after(ticket)

# A submission that matches no prediction but differs from some only in its
# paging position (a list continued from the real cursor of a page the bridge
# cut short on its byte budget, or a list restarted) shows that those
# fixed-step predictions are wrong. Unsent ones are withdrawn so DF never
# serves them; sent ones are discarded on receipt and no longer count against
# the read-ahead budget.
func _drop_stale(domain: String, request: Dictionary) -> void:
	for ticket in _requests.keys():
		var item: Dictionary = _requests[ticket]
		if not item.get("ahead", false) or item.domain != domain or _paging_differences(item.request, request) != 1: continue
		if _queue.has(ticket):
			_queue.erase(ticket); _requests.erase(ticket)
		else: item["stale"] = true

# The number of integer `offset`/`cursor` fields, at any depth, in which two
# requests of the same shape differ; any other difference counts as two.
func _paging_differences(a: Dictionary, b: Dictionary) -> int:
	if a.size() != b.size(): return 2
	var count := 0
	for key in a:
		if not b.has(key) or typeof(a[key]) != typeof(b[key]): return 2
		if typeof(a[key]) == TYPE_DICTIONARY: count += _paging_differences(a[key], b[key])
		elif a[key] != b[key]:
			if typeof(a[key]) != TYPE_INT or key not in ["offset", "cursor"]: return 2
			count += 1
		if count > 1: return 2
	return count

# Predicts the reads that will follow the request just submitted, typically
# the remaining pages of a list whose total is now known. They travel in the
# same window, and a later submit() of an identical request takes over the
# predicted ticket, so a paged list costs one round trip per window instead of
# one per page. Predictions are reads only and purely an optimization: a reply
# nobody asks for by the end of the poll that received it is discarded, and a
# wrong prediction just leaves the caller's own request to run as usual.
#
# Predictions belong to the ticket the latest submit() returned (the caller's
# own request), are withdrawn while unsent when that ticket is detached, and
# pass to whichever ticket adopts one of them.
func read_ahead(domain: String, requests: Array) -> void:
	if _invalidating or _transport_lost or _window <= 1: return
	var owner := _last_submitted
	var outstanding := 0
	for ticket in _requests:
		if _requests[ticket].get("ahead", false) and not _requests[ticket].get("stale", false): outstanding += 1
	for request in requests:
		if outstanding >= _window - 1: return
		var action = request.get("action", -1) if typeof(request) == TYPE_DICTIONARY else -1
		if typeof(action) != TYPE_INT or _solitary(action) or Contract.domain_of(action) != domain: return
		# Already covered only by a prediction the owner's reader can still
		# adopt: one that is not answered (and discarded) before the owner's own
		# request is even sent. An identical request that is not a prediction
		# answers its own ticket or nobody, never a later submit(), so it does
		# not cover anything; predicting it again costs one read in a window the
		# reader would otherwise wait a round trip for.
		var known := false
		for ticket in _requests:
			if _adoptable(ticket, domain, request) and (_queue.has(ticket) or not _queue.has(owner)): known = true; break
		if known: continue
		var ticket := _next_ticket
		_next_ticket += 1
		_requests[ticket] = {"domain": domain, "request": request.duplicate(true), "observer": Callable(),
			"detached": false, "sequence": 0, "elapsed": 0.0, "unknown": false, "ahead": true, "owner": owner}
		_queue.append(ticket)
		outstanding += 1

# The usual prediction: `intent` is one page of a list of `total` rows that is
# read `step` rows at a time through `field`. Predicts the pages after it.
func read_ahead_pages(domain: String, intent: Dictionary, total: int, step: int, field: String = "offset") -> void:
	if _window <= 1 or step <= 0 or typeof(intent.get(field)) != TYPE_INT: return
	var rest: Array = []
	for next in range(int(intent[field]) + step, total, step):
		if rest.size() >= _window - 1: break
		var later := intent.duplicate(true)
		later[field] = next
		rest.append(later)
	read_ahead(domain, rest)

func detach(ticket: int) -> void:
	# Nobody will ask for this owner's predictions: withdraw those DF has not
	# been sent. Sent ones stay in the window and are discarded on receipt.
	if ticket > 0:
		for other in _queue.duplicate():
			if _requests[other].get("ahead", false) and _requests[other].get("owner", 0) == ticket:
				_queue.erase(other); _requests.erase(other)
	if _requests.has(ticket):
		_requests[ticket].observer = Callable()
		_requests[ticket].detached = true
		# A draft still owned by this queue has not reached DF. Cancelling it
		# must remove the intent, not merely stop observing its eventual effect.
		# Sent work instead stays owned here until its receipt is reconciled.
		if not _invalidating and _queue.has(ticket):
			_queue.erase(ticket)
			_publish(ticket, {"status": Status.Rejected, "outcome": "not_sent",
				"message": "Draft cancelled before submission"})
			_requests.erase(ticket)
	if _outcomes.has(ticket): _outcomes[ticket].detached = true

func submit_continuation(previous: int, domain: String, request: Dictionary, observer: Callable) -> int:
	# A successful mutation's one-shot observer may finish its existing intent
	# before later queued interactions. This is not a retry or a general priority
	# queue: authority expires on returning from that observer, and cannot cross
	# domains, rejection, unknown outcomes or epoch invalidation.
	var action = request.get("action",-1)
	if previous <= 0 or previous != _continuation_ticket or _continuation_used or domain != _continuation_domain:
		return 0
	if typeof(action) != TYPE_INT or not Contract.is_mutation(action) or Contract.domain_of(action) != domain: return 0
	var ticket := submit(domain,request,observer)
	if ticket != 0:
		_continuation_used = true
		_queue.erase(ticket); _queue.push_front(ticket)
	return ticket

func retire_trade_open(ticket: int) -> void:
	# The service outlives the panel. Cancel queued opens; for sent opens retain
	# only the obligation to close an exactly identified, later confirmed session.
	# This never retries opening/appraisal, even after an unknown outcome.
	if not _requests.has(ticket):return
	var item: Dictionary=_requests[ticket]
	if item.domain!="trade_session" or item.request.get("action")!=Action.TradeSessionOpen:return
	item["retire_trade_open"]=true
	detach(ticket)

func result(ticket: int) -> Dictionary:
	return _results.get(ticket, {}).duplicate(true)

func last_detached_mutation(domain: String) -> Dictionary:
	var latest := 0
	for ticket in _outcomes:
		var outcome: Dictionary = _outcomes[ticket]
		if outcome.domain == domain and outcome.detached and int(ticket) > latest:
			latest = int(ticket)
	return _outcomes.get(latest, {}).duplicate(true)

func _process(delta: float) -> void:
	poll(delta)

func _publish(ticket: int, state: Dictionary) -> void:
	# A predicted read nobody took over has no owner to tell and leaves no result.
	if _requests[ticket].get("ahead", false): return
	_results[ticket] = state.duplicate(true)
	var item: Dictionary = _requests[ticket]
	# An unknown outcome consumes the one-shot observer; late resolution is detached.
	if state.get("outcome", "") == "unknown": item.detached = true
	var raw_action = item.request.get("action", -1)
	if typeof(raw_action) == TYPE_INT and Contract.is_mutation(int(raw_action)):
		_outcomes[ticket] = {"ticket":ticket,"domain":item.domain,"detached":item.detached,"request":item.request.duplicate(true),"result":state.duplicate(true)}
	while _results.size() > retention_limit:
		var expired: int = _results.keys()[0]
		_results.erase(expired)
		_outcomes.erase(expired)
	var observer: Callable = item.observer
	item.observer = Callable()
	var previous_ticket := _continuation_ticket
	var previous_domain := _continuation_domain
	var previous_used := _continuation_used
	_continuation_ticket = 0; _continuation_domain = ""; _continuation_used = false
	if completed.has_connections(): completed.emit(ticket, state.duplicate(true))
	if not _invalidating and not item.unknown and int(item.sequence) > 0 and int(state.get("status",Status.Rejected)) == Status.Ok and str(state.get("outcome","")) != "unknown" and typeof(raw_action) == TYPE_INT and Contract.is_mutation(raw_action):
		_continuation_ticket = ticket; _continuation_domain = str(item.domain)
	# poll_management returns an owned value; retention and signal delivery above
	# already have isolated copies. Transfer this last local copy to the one-shot
	# observer instead of copying every material candidate yet again.
	if observer.is_valid(): observer.call(ticket, state, item.request.duplicate(true))
	if not _invalidating and item.get("retire_trade_open",false) and state.get("status")==Status.Ok and state.get("action")==Action.TradeSessionOpen and state.get("outcome","")!="unknown":
		var receipt: Dictionary=state.get("trade_session",{})
		if receipt.get("outcome")==Contract.TradeSessionOutcome.Available and typeof(receipt.get("session"))==TYPE_INT and receipt.session>0:
			item.retire_trade_open=false
			submit("trade_session",{"action":Action.TradeSessionClose,"session":receipt.session},Callable())
	_continuation_ticket = previous_ticket; _continuation_domain = previous_domain; _continuation_used = previous_used

func _invalidate(message: String = "The world changed before this action was confirmed; it will not be retried automatically") -> void:
	_invalidating = true
	_needs_claim = _bootstrap; _claim_delay = 0.0
	session_changed.emit()
	var invalidated := _requests.keys()
	_queue.clear()
	_flight.clear()
	_held.clear()
	_ready.clear()
	_active = 0
	for ticket in invalidated:
		if _requests[ticket].get("ahead", false):
			_requests.erase(ticket); continue
		_publish(ticket, {"status": Status.Rejected, "outcome": "unknown" if int(_requests[ticket].sequence) > 0 else "not_sent",
			"message": message})
		_requests.erase(ticket)
	_invalidating = false

func poll(delta: float = 0.0) -> void:
	if world == null: return
	var state: Dictionary = world.poll_management_header() if _split_payload else world.poll_management()
	# Only confirmed producer loss releases an uncertain sent operation. An
	# elapsed timeout alone must keep draining its durable private receipt.
	if not bool(state.get("transport_alive", true)):
		if not _transport_lost:
			_transport_lost = true
			_invalidate("Management connection ended; sent outcomes are unknown and will not be replayed")
			_epoch = 0
			world.reconnect_management()
		return
	var generation := int(world.session_generation()) if world.has_method("session_generation") else 0
	var epoch := int(state.get("world_epoch", 0))
	if _generation >= 0 and generation != _generation:
		_invalidate()
		_generation = generation
		_epoch = 0
		world.reconnect_management()
		return
	if _epoch > 0 and epoch > 0 and epoch != _epoch:
		_invalidate()
	_generation = generation
	if epoch > 0: _epoch = epoch
	if _transport_lost:
		_transport_lost = false
		# Reconcile model identity first: a new generation must not invalidate
		# the replacement connection's fresh read-only claim.
		if not _bootstrap: submit("construction", {"action": Action.Catalog}, Callable())
	for sent in _flight:
		var waiting: Dictionary = _requests[sent]
		waiting.elapsed += maxf(0.0, delta)
	# Receipts arrive in send order. A pipelined transport hands over one
	# retained reply per header, so drain every reply that is already here.
	for _reply in maxi(1, _flight.size()) + _window:
		if not _receive(state, epoch): break
		_settle_ready()
		if _window <= 1: break
		state = world.poll_management_header()
		if not bool(state.get("transport_alive", true)) or int(state.get("world_epoch", 0)) != epoch: break
	_settle_ready()
	for unclaimed in _held: _requests.erase(unclaimed)
	_held.clear()
	if not bool(state.get("transport_alive", true)) or int(state.get("world_epoch", 0)) != epoch: return
	var abandoned: Array[int] = []
	for sent in _flight:
		var item: Dictionary = _requests[sent]
		# On the serial transport a revisionless rejection can only describe the
		# one request in flight. A pipelined transport reports producer loss
		# through transport_alive and a lost reply per request; its idle header may
		# still name an earlier lost reply, which says nothing about this ticket.
		var stalled: bool = _window <= 1 and sent == _flight[0] and int(state.get("revision", 0)) == 0 and int(state.get("status", Status.Idle)) == Status.Rejected
		if not item.unknown and (float(item.elapsed) >= timeout_seconds or stalled):
			item.unknown = true
			_publish(sent, {"status": Status.Rejected, "outcome": "unknown", "message": "The result is unknown; it will not be retried automatically"})
			# On the serial transport, keep draining this sequence: releasing a
			# timed-out mutation could let its late receipt be taken for another's.
			# A pipelined transport matches every receipt to its own sequence, so
			# the ticket leaves the window instead of holding it forever; a late
			# receipt is then ignored and the outcome stays unknown.
			if _window > 1 and world.has_method("management_abandon"): abandoned.append(sent)
	for sent in abandoned:
		world.management_abandon(int(_requests[sent].sequence))
		_flight.erase(sent)
		_requests.erase(sent)
	_active = 0 if _flight.is_empty() else _flight[0]
	if _flight.is_empty() and _needs_claim:
		_claim_delay = maxf(0.0, _claim_delay - maxf(0.0, delta))
		if _claim_delay > 0.0 or epoch <= 0 or not world.is_live(): return
		# The native client requires its own Catalog receipt before any other
		# request. Claim first on startup and after session invalidation.
		var claim := submit("construction", {"action": Action.Catalog}, func(_ticket, result, _sent):
			if int(result.get("status", Status.Rejected)) != Status.Ok or int(result.get("action", -1)) != Action.Catalog or result.get("outcome", "") == "unknown":
				_needs_claim = true; _claim_delay = 0.5
				# Every other request waits behind this claim, so a standing refusal must be visible.
				var refusal := str(result.get("message", ""))
				if refusal != _claim_refusal:
					_claim_refusal = refusal
					push_warning("Management catalog claim refused; retrying: " + refusal))
		if claim == 0: return
		_needs_claim = false
		_queue.erase(claim); _queue.push_front(claim)
	elif _needs_claim: return
	while not _queue.is_empty() and _flight.size() < _window:
		var ticket: int = _queue[0]
		var item: Dictionary = _requests[ticket]
		var raw_action = item.request.get("action", -1)
		var action := int(raw_action) if typeof(raw_action) == TYPE_INT else -1
		if not _flight.is_empty() and (_solitary(action) or _solitary(int(_requests[_flight[-1]].request.get("action", -1)))): break
		_queue.pop_front()
		var action_domain := Contract.domain_of(action)
		if not Contract.is_runtime(action) or (action != Action.Catalog and (action_domain.is_empty() or action_domain != item.domain)):
			_publish(ticket, {"status":Status.Rejected,"outcome":"not_sent","message":"Management action does not match a runtime domain"})
			_requests.erase(ticket)
			continue
		if not world.is_live():
			_publish(ticket, {"status": Status.Rejected, "outcome": "not_sent", "message": "Requires a live fortress"})
			_requests.erase(ticket)
			continue
		var sequence := int(world.management_request(item.domain, item.request))
		if sequence == 0:
			_publish(ticket, {"status": Status.Rejected, "outcome": "not_sent", "message": world.last_error()})
			_requests.erase(ticket)
		else:
			item.sequence = sequence
			_flight.append(ticket)
			_active = _flight[0]

func _barrier_after(ticket: int) -> bool:
	for other in _requests:
		if int(other) > ticket and _solitary(int(_requests[other].request.get("action", -1))): return true
	return false

# Reads may share a safe point. Anything that changes DF, and the catalog
# claim every other request depends on, is sent only once all earlier
# receipts were observed and holds later requests until its own arrives.
func _solitary(action: int) -> bool:
	return action == Action.Catalog or not Contract.is_runtime(action) or Contract.is_mutation(action)

# Publishes the oldest sent ticket when `state` is its terminal receipt.
func _receive(state: Dictionary, epoch: int) -> bool:
	if int(state.get("status", Status.Idle)) not in [Status.Ok, Status.Rejected]: return false
	var sequence := int(state.get("request_seq", 0))
	var expected := 0 if _flight.is_empty() else int(_requests[_flight[0]].sequence)
	if sequence != expected:
		# A retained reply to a request this service no longer owns, such as
		# one invalidated before its receipt, must not hold back later ones.
		if not state.get("retained", false) or (expected != 0 and sequence > expected): return false
		return not world.management_payload(epoch, int(state.get("revision", 0)), sequence).is_empty()
	var ticket: int = _flight[0]
	var item: Dictionary = _requests[ticket]
	if _split_payload:
		state = world.management_payload(epoch,int(state.get("revision",0)),int(item.sequence))
		if state.is_empty(): return false # Identity changed; retain the ticket and drain.
	_flight.pop_front()
	_active = 0 if _flight.is_empty() else _flight[0]
	if state.get("lost", false):
		# The producer answered a later request instead. Never a definite rejection.
		if not item.unknown and not item.get("ahead", false):
			var lost := {"status": Status.Rejected, "outcome": "unknown", "message": "The result is unknown; it will not be retried automatically"}
			# The transport's own account of the loss, for diagnosis.
			if typeof(state.get("message")) == TYPE_STRING and not str(state.message).is_empty(): lost["reason"] = state.message
			_publish(ticket, lost)
		_requests.erase(ticket)
		return true
	if item.get("ahead", false):
		# Nobody has asked for this predicted read yet; an observer running
		# later in this same poll still may.
		if item.unknown or item.get("stale", false) or int(state.get("status", Status.Rejected)) != Status.Ok or state.get("outcome_unknown", false): _requests.erase(ticket)
		else:
			item.reply = state; _held.append(ticket)
		return true
	_settle(ticket, state)
	return true

# Delivers predicted reads that were answered before their submission.
func _settle_ready() -> void:
	while not _ready.is_empty():
		var ticket: int = _ready.pop_front()
		if not _requests.has(ticket): continue
		var state: Dictionary = _requests[ticket].reply
		_requests[ticket].erase("reply")
		_settle(ticket, state)

func _settle(ticket: int, state: Dictionary) -> void:
	# The bridge itself may report that a change could not be confirmed.
	if (state.get("outcome_unknown", false)
		or int(state.get("area",{}).get("location_entry_outcome",0)) == Contract.LocationEntryOutcome.Unknown
		or int(state.get("area",{}).get("location_edit_outcome",0)) == Contract.LocationEditOutcome.Unknown
		or int(state.get("production",{}).get("farm_edit_outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("cage",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("independent_item",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("building_header",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("door_controls",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("pending_building",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("workshop_orders",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("production",{}).get("workshop_workers",{}).get("outcome",0)) == Contract.FarmEditOutcome.Unknown
		or int(state.get("job_settings_edit",{}).get("outcome",-1)) == Contract.JobSettingsEditOutcome.Unknown
		or int(state.get("creature_expel",{}).get("outcome",-1)) == Contract.CreatureExpelOutcome.Unknown
		or int(state.get("nobles",{}).get("outcome",-1)) == Contract.NoblesOutcome.Unknown
		or int(state.get("justice",{}).get("outcome",-1)) == Contract.JusticeOutcome.Unknown
		or int(state.get("depot_commit",{}).get("outcome",-1)) == Contract.DepotGoodsCommitOutcome.Unknown
		or int(state.get("trade_session",{}).get("outcome",-1)) == Contract.TradeSessionOutcome.Unknown
		or int(state.get("construction",{}).get("outcome",0)) == Contract.ConstructionOutcome.Unknown):
		state["outcome"] = "unknown"
	elif int(state.get("construction",{}).get("outcome",0)) == Contract.ConstructionOutcome.Partial:
		state["outcome"] = "partial"
	_publish(ticket, state)
	_requests.erase(ticket)
