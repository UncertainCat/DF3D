extends SceneTree
# Deterministic work counts for the management channel: how many DF safe points
# and viewer frames a set of requests needs. No clocks; one frame() is one
# service poll followed by one producer update.
const Service = preload("res://scripts/semantic_action_service.gd")
const Contract = preload("res://scripts/management_contract.gd")
const A = Contract.ManagementAction
const S = Contract.ManagementStatus
const TasksState = preload("res://scripts/tasks_state.gd")
const Header = preload("res://scripts/building_header_state.gd")
const Contents = preload("res://scripts/building_contents_state.gd")
const Graph = preload("res://scripts/justice_graph_state.gd")
var failures := 0

# The transport and producer as the service sees them. One request in flight,
# one request served per update: the contract every existing fake also models.
class SerialWorld:
	extends RefCounted
	var epoch := 5
	var generation := 1
	var window := 1
	var per_update := 1
	var catalog := true
	var sequence := 0
	var revision := 1
	var flight := 0
	var error := ""
	var inbox: Array = []
	var replies: Array = []
	var updates: Array = []
	var silent := {}
	var unanswered: Array = []
	# Optional domain payload for a served request: (domain, request) -> Dictionary.
	# Its keys replace the reply's own, so it may also set status or message.
	var payload := Callable()
	# The transport's reason carried by a lost reply, when not empty.
	var lost_message := ""
	func reconnect_management(): pass
	func session_generation(): return generation
	func is_live(): return true
	func last_error(): return error
	func management_request(domain, request):
		if flight >= window:
			error = "Wait for the current management request"; return 0
		if request.action != A.Catalog and not catalog:
			error = "Refresh the management catalog first"; return 0
		sequence += 1; flight += 1
		inbox.append({"sequence":sequence,"domain":domain,"request":request.duplicate(true)})
		return sequence
	func poll_management_header():
		if not replies.is_empty():
			var header := {}
			for key in ["transport_alive","world_epoch","revision","request_seq","action","status","lost"]:
				if replies[0].has(key): header[key] = replies[0][key]
			header["retained"] = true
			return header
		return {"transport_alive":true,"world_epoch":epoch,"revision":revision,"request_seq":sequence,"status":S.Pending if flight > 0 else S.Idle}
	func management_payload(reply_epoch, reply_revision, reply_sequence):
		if replies.is_empty(): return {}
		var reply: Dictionary = replies[0]
		if reply_epoch != reply.world_epoch or reply_revision != reply.revision or reply_sequence != reply.request_seq: return {}
		replies.pop_front(); flight -= 1
		return reply.duplicate(true)
	# One DF safe point: queued requests in order, ending after a mutation.
	func update() -> void:
		var served: Array = []
		while not inbox.is_empty() and served.size() < per_update:
			var job: Dictionary = inbox.pop_front()
			served.append(job.request.get("name", job.request.action))
			if silent.has(job.sequence):
				unanswered.append(job); continue
			for lost in unanswered:
				replies.append({"transport_alive":true,"world_epoch":epoch,"revision":0,"request_seq":lost.sequence,"action":lost.request.action,"status":S.Rejected,"lost":true})
				if not lost_message.is_empty(): replies.back()["message"] = lost_message
			unanswered.clear()
			revision += 1
			var reply := {"transport_alive":true,"world_epoch":epoch,"revision":revision,"request_seq":job.sequence,"action":job.request.action,"status":S.Ok,"name":job.request.get("name","")}
			if payload.is_valid(): reply.merge(payload.call(job.domain, job.request), true)
			replies.append(reply)
			if job.request.action == A.Catalog: catalog = true
			if Contract.is_mutation(job.request.action): break
		if not served.is_empty(): updates.append(served)

# The pipelined transport: a window of requests in flight, replies retained in
# order, and a producer that serves the queued reads of one safe point together.
class PipelinedWorld:
	extends SerialWorld
	func _init(): per_update = 16
	var abandoned := {}
	func set_management_pipelined(enabled):
		window = 8 if enabled else 1
		return window
	# The service gave up on this request: it leaves the window, and whatever
	# the producer eventually answers for it is ignored.
	func management_abandon(given_up):
		abandoned[given_up] = true; flight -= 1
	func update() -> void:
		super.update()
		replies = replies.filter(func(reply): return not abandoned.has(reply.request_seq))

func check(ok: bool, message: String) -> void:
	if not ok:
		failures += 1
		push_error(message)

func _initialize() -> void: call_deferred("run")

func frame(service, world, delta := 0.0) -> void:
	service.poll(delta)
	world.update()

func read(name: String) -> Dictionary: return {"action":A.Preview,"name":name}
func write(name: String) -> Dictionary: return {"action":A.Place,"name":name}

func settle(service, world, done: Callable) -> int:
	var frames := 0
	while not done.call() and frames < 64:
		frame(service, world); frames += 1
	return frames

func test_reads_share_one_round_trip() -> void:
	for pipelined in [false, true]:
		var world = PipelinedWorld.new() if pipelined else SerialWorld.new()
		var service := Service.new(); service.configure(world)
		var order: Array = []
		for name in ["a","b","c","d","e","f"]:
			service.submit("construction", read(name), func(_ticket, result, _sent): order.append(result.name))
		var frames := settle(service, world, func(): return order.size() == 6)
		check(order == ["a","b","c","d","e","f"], "receipts keep submission order")
		check(world.updates.size() == (1 if pipelined else 6), "six independent reads need %d safe point(s)" % (1 if pipelined else 6))
		check(frames == (2 if pipelined else 7), "six independent reads settle in %d frames, took %d" % [2 if pipelined else 7, frames])
		service.free()

func test_window_bounds_flight() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var count := [0]
	for index in 12: service.submit("construction", read(str(index)), func(_t, _r, _s): count[0] += 1)
	var frames := settle(service, world, func(): return count[0] == 12)
	check(world.updates.size() == 2 and world.updates[0].size() == 8 and world.updates[1].size() == 4, "a window of eight reads is in flight at most")
	check(frames == 3 and world.error.is_empty(), "the service never offers the transport more than its window")
	service.free()

func test_mutations_and_claims_travel_alone() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var order: Array = []
	var seen := func(_ticket, result, _sent): order.append(result.get("name", result.get("outcome", "")))
	service.submit("construction", read("r1"), seen)
	service.submit("construction", read("r2"), seen)
	var place := service.submit("construction", write("w1"), seen)
	service.submit("construction", read("r3"), seen)
	service.submit("construction", {"action":A.Catalog,"name":"claim"}, seen)
	service.submit("construction", read("r4"), seen)
	service.submit("construction", read("r5"), seen)
	frame(service, world)
	check(world.updates == [["r1","r2"]] and service._active != 0, "a mutation waits until every earlier receipt was observed")
	check(service._queue.has(place), "the unsent mutation is still a cancellable draft")
	settle(service, world, func(): return order.size() == 7)
	check(world.updates == [["r1","r2"],["w1"],["r3"],["claim"],["r4","r5"]], "mutations and catalog claims are never batched: %s" % [world.updates])
	check(order == ["r1","r2","w1","r3","claim","r4","r5"], "barriers preserve submission order")
	# A draft cancelled behind in-flight reads never reaches DF.
	service.submit("construction", read("r6"), seen)
	var draft := service.submit("construction", write("w2"), seen)
	service.poll(); service.detach(draft); world.update()
	settle(service, world, func(): return order.size() == 8)
	frame(service, world); frame(service, world)
	check(world.updates.back() == ["r6"] and service.result(draft).outcome == "not_sent", "cancelled draft was sent")
	service.free()

func test_bootstrap_claim_precedes_reads() -> void:
	var world := PipelinedWorld.new(); world.catalog = false
	var service := Service.new(); service.configure(world, true)
	var order: Array = []
	for name in ["a","b"]: service.submit("construction", read(name), func(_t, result, _s): order.append(result.name))
	settle(service, world, func(): return order.size() == 2)
	check(world.updates.size() == 2 and world.updates[0].size() == 1 and world.updates[1] == ["a","b"], "the catalog claim is sent alone, then the queued reads together")
	check(world.error.is_empty(), "no read was offered before the claim's receipt")
	service.free()

func test_follow_ups_leave_in_the_same_poll() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var done: Array = []
	# A sheet: one selection read, then its header, then four independent parts,
	# behind background traffic already queued when the player clicks.
	for name in ["hover","refresh1","refresh2","refresh3"]: service.submit("construction", read(name), Callable())
	service.submit("construction", read("selection"), func(_t, _r, _s):
		service.submit("construction", read("header"), func(_t2, _r2, _s2):
			for part in ["contents","links","access","occupants"]:
				service.submit("construction", read(part), func(_t3, result, _s3): done.append(result.name))))
	var frames := settle(service, world, func(): return done.size() == 4)
	check(world.updates == [["hover","refresh1","refresh2","refresh3","selection"],["header"],["contents","links","access","occupants"]], "sheet open is three round trips: %s" % [world.updates])
	check(frames == 4, "sheet open settles in four frames, took %d" % frames)
	service.free()
	# The same workload on the serial channel, for the recorded comparison.
	var serial := SerialWorld.new(); var old := Service.new(); old.configure(serial)
	done = []
	for name in ["hover","refresh1","refresh2","refresh3"]: old.submit("construction", read(name), Callable())
	old.submit("construction", read("selection"), func(_t, _r, _s):
		old.submit("construction", read("header"), func(_t2, _r2, _s2):
			for part in ["contents","links","access","occupants"]:
				old.submit("construction", read(part), func(_t3, result, _s3): done.append(result.name))))
	frames = settle(old, serial, func(): return done.size() == 4)
	check(serial.updates.size() == 10 and frames == 11, "serial sheet open is ten round trips and eleven frames, took %d/%d" % [serial.updates.size(), frames])
	old.free()

func test_skipped_request_is_unknown() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var results := {}
	for name in ["a","b","c"]: service.submit("construction", read(name), func(_t, result, sent): results[sent.name] = result)
	world.silent[2] = true
	settle(service, world, func(): return results.size() == 3)
	check(results.a.status == S.Ok and results.c.status == S.Ok, "replies around a skipped request are delivered")
	check(results.b.get("outcome","") == "unknown" and results.b.status == S.Rejected, "a skipped request is unknown, never a definite rejection")
	check(service._active == 0 and service._flight.is_empty() and world.flight == 0, "a skipped request releases its place in flight")
	service.free()

# As the extension reports an idle window: with no retained reply waiting, the
# header still carries the identity and status of the last reply released,
# until the next request is sent. `slow` holds a served reply back for one
# update, as a multi-page reply still in transfer does.
class LingeringHeaderWorld:
	extends PipelinedWorld
	var last := {}
	var slow := {}
	var held: Array = []
	func management_request(domain, request):
		var sent = super.management_request(domain, request)
		if sent != 0: last = {}
		return sent
	func management_payload(reply_epoch, reply_revision, reply_sequence):
		var reply: Dictionary = super.management_payload(reply_epoch, reply_revision, reply_sequence)
		if not reply.is_empty(): last = {"transport_alive":true,"world_epoch":reply.world_epoch,"revision":reply.revision,"request_seq":reply.request_seq,"status":reply.status}
		return reply
	func poll_management_header():
		if replies.is_empty() and not last.is_empty(): return last.duplicate()
		return super.poll_management_header()
	func update() -> void:
		replies.append_array(held); held.clear()
		super.update()
		for reply in replies.filter(func(candidate): return slow.has(candidate.request_seq) and not candidate.get("lost", false)):
			slow.erase(reply.request_seq); replies.erase(reply); held.append(reply)

func test_lost_reply_does_not_condemn_the_next_request() -> void:
	var world := LingeringHeaderWorld.new(); var service := Service.new(); service.configure(world)
	var results := {}
	for name in ["a","b"]: service.submit("construction", read(name), func(_t, result, sent): results[sent.name] = result)
	# DF never answers a; b is answered, but its reply is still arriving when
	# the service learns that a was lost.
	world.silent[1] = true; world.slow[2] = true
	settle(service, world, func(): return results.size() == 2)
	check(results.has("a") and results.a.get("outcome","") == "unknown", "the unanswered request is unknown")
	check(results.has("b") and results.b.status == S.Ok and results.b.get("outcome","") != "unknown", "a healthy request behind a lost reply was reported %s" % [results.get("b",{})])
	check(service._flight.is_empty() and world.flight == 0 and world.abandoned.is_empty(), "the request behind a lost reply was abandoned")
	service.free()

func test_timeouts_cover_every_sent_request() -> void:
	var world := PipelinedWorld.new(); world.per_update = 0
	var service := Service.new(); service.configure(world); service.timeout_seconds = 1.0
	var results := {}
	for name in ["a","b"]: service.submit("construction", read(name), func(_t, result, sent): results[sent.name] = result)
	service.poll(); service.poll(0.5); check(results.is_empty() and world.inbox.size() == 2, "both reads are in flight")
	service.poll(0.6)
	check(results.size() == 2 and results.a.outcome == "unknown" and results.b.outcome == "unknown", "each sent request times out as unknown")
	check(service._flight.is_empty() and service._active == 0 and service._requests.is_empty() and world.flight == 0, "given-up requests still hold the window")
	# A request DF never answers must not stop later changes from being sent.
	var later := service.submit("construction", write("w"), Callable())
	service.poll(5.0)
	check(world.inbox.size() == 3 and service._flight.size() == 1, "a change is blocked behind requests already reported unknown")
	world.per_update = 16; world.update(); service.poll()
	check(service._flight.is_empty() and service.result(later).status == S.Ok and results.size() == 2, "late receipts were delivered or revived observers")
	check(results.a.outcome == "unknown" and world.replies.is_empty(), "an unknown outcome was later replaced")
	service.free()
	# The serial transport keeps its contract: the timed-out request holds the channel.
	var serial := SerialWorld.new(); serial.per_update = 0
	var old := Service.new(); old.configure(serial); old.timeout_seconds = 1.0
	old.submit("construction", read("a"), Callable()); old.submit("construction", write("w"), Callable())
	old.poll(); old.poll(1.5); old.poll(1.5)
	check(serial.inbox.size() == 1 and old._active != 0, "serial transport released a timed-out request")
	old.free()

func test_world_change_invalidates_the_window() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var results := {}
	service.poll()
	for name in ["a","b","c"]: service.submit("construction", read(name), func(_t, result, sent): results[sent.name] = result)
	var queued := service.submit("construction", write("w"), func(_t, result, sent): results[sent.name] = result)
	service.poll()
	world.epoch = 6; world.inbox.clear(); world.flight = 0
	service.poll()
	check(results.size() == 4 and results.a.outcome == "unknown" and results.c.outcome == "unknown", "sent reads are unknown after a world change")
	check(results.w.outcome == "not_sent" and service.result(queued).outcome == "not_sent", "the queued mutation was never sent")
	check(service._flight.is_empty() and service._active == 0 and world.inbox.is_empty(), "nothing is replayed into the new world")
	service.free()

func page(index: int) -> Dictionary: return {"action":A.Preview,"name":"page%d" % index,"offset":index * 32}

func test_read_ahead_collapses_a_paged_list() -> void:
	for pipelined in [false, true]:
		var world = PipelinedWorld.new() if pipelined else SerialWorld.new()
		var service := Service.new(); service.configure(world)
		var total := 10
		var pages: Array = []
		var owner := {"ticket":0}
		var fetch: Array = [null]
		# A list owner as the panels write it: each page is requested from the
		# previous page's receipt; once the total is known it predicts the rest.
		fetch[0] = func(index: int):
			owner.ticket = service.submit("construction", page(index), func(received, result, _sent):
				check(received == owner.ticket, "a page arrived for a ticket its owner does not hold")
				pages.append(result.name)
				if index + 1 < total: fetch[0].call(index + 1))
			if index >= 1:
				var rest: Array = []
				for later in range(index + 1, total): rest.append(page(later))
				service.read_ahead("construction", rest)
		fetch[0].call(0)
		var frames := settle(service, world, func(): return pages.size() == total)
		var expected: Array = []
		for index in total: expected.append("page%d" % index)
		check(pages == expected, "pages reach their owner once each, in order: %s" % [pages])
		if pipelined:
			check(world.updates.size() == 3 and world.updates[0] == ["page0"] and world.updates[1].size() == 8 and world.updates[2] == ["page9"], "ten pages are three round trips: %s" % [world.updates])
			check(frames == 4, "ten pages settle in four frames, took %d" % frames)
		else:
			check(world.updates.size() == 10 and frames == 11, "the serial channel is unchanged by predictions: %d/%d" % [world.updates.size(), frames])
		check(service._requests.is_empty() and service._queue.is_empty(), "no predicted ticket outlives its list")
		service.free()

func test_unclaimed_read_ahead_is_discarded() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var seen: Array = []
	var signalled: Array = []
	service.completed.connect(func(ticket, _result): signalled.append(ticket))
	var first := service.submit("construction", read("a"), func(_t, result, _s): seen.append(result.name))
	service.read_ahead("construction", [read("x"), read("y")])
	service.read_ahead("construction", [write("w")])
	service.read_ahead("areas", [read("z")])
	settle(service, world, func(): return seen.size() == 1)
	check(world.updates == [["a","x","y"]], "only predicted reads of the same domain travel: %s" % [world.updates])
	check(signalled == [first] and service._requests.is_empty() and service._held.is_empty(), "an unclaimed prediction leaves no ticket, result or signal")
	# Asking later is a fresh read of current state, not a stale prediction.
	service.submit("construction", read("x"), func(_t, result, _s): seen.append(result.name))
	settle(service, world, func(): return seen.size() == 2)
	check(world.updates.size() == 2 and world.updates[1] == ["x"] and seen == ["a","x"], "a later request reads DF again")
	# A prediction whose owner asks before it is sent, or while it is in flight, is taken over.
	service.submit("construction", read("b"), Callable())
	service.read_ahead("construction", [read("c")])
	var queued := service.submit("construction", read("c"), func(_t, result, _s): seen.append(result.name))
	service.poll()
	service.read_ahead("construction", [read("d")])
	service.poll()
	var flying := service.submit("construction", read("d"), func(_t, result, _s): seen.append(result.name))
	settle(service, world, func(): return seen.size() == 4)
	check(seen == ["a","x","c","d"] and queued != flying, "taken-over predictions answer their owner")
	check(world.updates.size() == 3 and world.updates[2] == ["b","c","d"], "a taken-over prediction is not requested twice: %s" % [world.updates])
	service.free()

# The Tasks list as shipped: its real state object over the real service.
func tasks_page(request: Dictionary, total: int) -> Dictionary:
	var rows: Array = []
	for id in range(request.offset, mini(total, request.offset + request.limit)):
		rows.append({"job_id":id,"worker_id":-1,"building_id":7,"revision":9,"caption":"fixture","worker_name":"","building_caption":"fixture","can_view_job":true,"can_repeat":false,"can_suspend":true,"can_remove_worker":false,"can_cancel":true,"repeating":false,"suspended":true})
	return {"tasks":{"outcome":Contract.TasksOutcome.None,"list_revision":8,"total":total,"offset":request.offset,"job_id":-1,"rows":rows}}

func test_tasks_list_round_trips() -> void:
	# [rows, serial round trips, pipelined round trips]
	for case in [[20,1,1],[64,2,2],[288,9,2],[300,10,3],[600,19,4]]:
		for pipelined in [false, true]:
			var world = PipelinedWorld.new() if pipelined else SerialWorld.new()
			world.payload = func(_domain, request): return tasks_page(request, case[0])
			var service := Service.new(); service.configure(world)
			var state := TasksState.new(); state.configure(service); state.open()
			var frames := settle(service, world, func(): return state.phase != TasksState.Phase.Reading)
			var trips: int = case[2] if pipelined else case[1]
			check(state.phase == TasksState.Phase.Ready and state.rows.size() == case[0], "Tasks list of %d rows did not populate" % case[0])
			check(world.updates.size() == trips and frames == trips + 1, "Tasks list of %d rows: expected %d round trips, took %d in %d frames" % [case[0], trips, world.updates.size(), frames])
			var requested := 0
			for served in world.updates: requested += served.size()
			check(requested == ceili(case[0] / 32.0), "Tasks list of %d rows asked DF for %d pages" % [case[0], requested])
			state.dispose(); service.free()

func test_orphaned_reply_does_not_block_later_ones() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	# A reply retained for a request the service never owned (or already retired).
	world.sequence = 3; world.flight = 1
	world.replies.append({"transport_alive":true,"world_epoch":5,"revision":9,"request_seq":3,"action":A.Preview,"status":S.Ok,"name":"orphan"})
	var seen: Array = []
	service.submit("construction", read("a"), func(_t, result, _s): seen.append(result.name))
	var frames := settle(service, world, func(): return not seen.is_empty())
	check(seen == ["a"] and world.replies.is_empty() and world.flight == 0 and frames == 2, "an orphaned reply was delivered or blocked the channel: %s in %d frames" % [seen, frames])
	service.free()

# A building sheet as its panels drive it: the header read, then the contents
# read from the header's receipt. `expected` models the map click, where the
# sheet's reads are offered as read-ahead beside the tile selection.
func sheet_payload(_domain: String, request: Dictionary) -> Dictionary:
	if request.get("building_header", false):
		return {"production":{"building_header":{"outcome":0,"operation":0,"snapshot":{"id":request.building_id,"type":10,"revision":9007199254740993,"stage":1,"max_stage":1,"custom_name":"","native_name":"native chest","header_name":"Native chest","removing":false,"suspended":false,"has_worker":false,"forbidden":false}}}}
	if request.get("contents", false):
		var rows: Array = []
		for index in 3:
			rows.append({"id":1000+index,"role":2,"name":"native caption","forbid":false,"dump":false,"melt":false,"hidden":false,"can_dump":true,"can_melt":false,"in_job":false,"in_building":true,"item_type":53,"material_token":"PLANT:POD_SWEET:SEED","subtype_raw":""})
		return {"production":{"farm_edit_outcome":0,"contents":{"building_id":request.building_id,"revision":9007199254740993,"cursor":0,"next_cursor":0,"total":3,"completed":true,"removing":false,"rows":rows}}}
	return {}

func test_sheet_open_round_trips() -> void:
	# [pipelined, selection first, round trips, frames]
	for case in [[false,false,2,3],[true,false,1,2],[false,true,3,4],[true,true,1,2]]:
		var world = PipelinedWorld.new() if case[0] else SerialWorld.new()
		world.payload = sheet_payload
		var service := Service.new(); service.configure(world)
		var header := Header.new(); header.configure(service)
		var contents := Contents.new(); contents.configure(service)
		var follow := func():
			if not header.snapshot.is_empty() and contents.building_id != header.building_id: contents.open(header.building_id)
		header.changed.connect(follow)
		var open_sheet := func():
			header.open(278)
			if service.has_method("read_ahead"): service.read_ahead("production", [Contents.read_intent(278)])
		if case[1]:
			# The click: DF resolves the tile; the sheet opens from that receipt.
			service.submit("selection", {"action":A.Selection,"name":"selection"}, func(_t, _r, _s): open_sheet.call())
			service.read_ahead("production", [Header.read_intent(278), Contents.read_intent(278)])
		else: open_sheet.call()
		var frames := settle(service, world, func(): return contents.phase == Contents.Phase.Ready)
		check(header.phase == Header.Phase.Ready and contents.phase == Contents.Phase.Ready and contents.snapshot.rows.size() == 3, "sheet did not populate")
		check(world.updates.size() == case[2] and frames == case[3], "sheet open (pipelined %s, via selection %s): expected %d round trips in %d frames, took %d in %d" % [case[0], case[1], case[2], case[3], world.updates.size(), frames])
		var requested := 0
		for served in world.updates: requested += served.size()
		check(requested == (3 if case[1] else 2), "sheet reads were requested %d times" % requested)
		header.changed.disconnect(follow)
		contents.dispose(); header.dispose(); service.free()

func test_prediction_is_not_adopted_across_a_change() -> void:
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var seen: Array = []
	var note := func(_t, result, _s): seen.append(result.name)
	service.submit("construction", read("a"), note)
	service.read_ahead("construction", [read("x")])
	# A change to DF is submitted, then the read the prediction anticipated.
	# The prediction may be answered from before the change: the reader must
	# get its own request, sent after the change's receipt.
	service.submit("construction", write("w"), note)
	var reader := service.submit("construction", read("x"), note)
	settle(service, world, func(): return seen.size() == 3)
	check(world.updates == [["a","x"],["w"],["x"]], "a read behind a change was answered from before it: %s" % [world.updates])
	check(seen == ["a","w","x"] and service.result(reader).status == S.Ok, "reader order around a change: %s" % [seen])
	check(service._requests.is_empty() and service._held.is_empty(), "the unused prediction was not discarded")
	# The same holds while the prediction is still queued or already in flight.
	service.submit("construction", read("b"), note)
	service.read_ahead("construction", [read("y")])
	service.poll()
	service.submit("construction", write("v"), note)
	service.submit("construction", read("y"), note)
	settle(service, world, func(): return seen.size() == 6)
	check(world.updates.slice(3) == [["b","y"],["v"],["y"]] and seen.slice(3) == ["b","v","y"], "in-flight prediction adopted across a change: %s" % [world.updates])
	# Without a change in between, adoption still saves the request.
	service.submit("construction", read("c"), note)
	service.read_ahead("construction", [read("z")])
	service.submit("construction", read("z"), note)
	settle(service, world, func(): return seen.size() == 8)
	check(world.updates.back() == ["c","z"], "plain adoption regressed: %s" % [world.updates])
	service.free()

func test_bridge_reports_unknown_outcome() -> void:
	var world := PipelinedWorld.new()
	var uncertain := func(_domain, request): return {"status":S.Rejected,"outcome_unknown":true,"message":"fixture bridge reason"} if request.name in ["w","r"] else {}
	world.payload = uncertain
	var service := Service.new(); service.configure(world)
	var results := {}
	var published := {}
	service.completed.connect(func(ticket, _result): published[ticket] = published.get(ticket, 0) + 1)
	var continued: Array = []
	var note := func(_ticket, result, sent): results[sent.name] = result
	var changed := service.submit("construction", write("w"), func(ticket, result, sent):
		results[sent.name] = result
		continued.append(service.submit_continuation(ticket, "construction", write("c"), Callable())))
	service.submit("construction", write("q"), note)
	var reading := service.submit("construction", read("r"), note)
	settle(service, world, func(): return results.size() == 3)
	for i in 4: frame(service, world)
	var w: Dictionary = results.get("w", {})
	check(w.get("status") == S.Rejected and w.get("outcome") == "unknown" and w.get("message") == "fixture bridge reason" and published.get(changed) == 1, "a change the bridge could not confirm was not published once as unknown: %s" % [w])
	check(continued == [0], "an unconfirmed change authorized a continuation")
	var retained: Dictionary = service.last_detached_mutation("construction")
	check(retained.get("ticket") == changed and retained.get("result", {}).get("outcome") == "unknown", "the unconfirmed change is missing from recovery outcomes")
	check(world.updates == [["w"],["q"],["r"]] and world.sequence == 3, "an unconfirmed change was re-sent or blocked the queue: %s" % [world.updates])
	check(results.q.status == S.Ok and results.r.get("outcome") == "unknown" and service.result(reading).get("outcome") == "unknown", "a read the bridge could not confirm is not unknown")
	service.free()
	# A lost reply passes the transport's reason through beside the usual result.
	for reason in ["", "fixture transport reason"]:
		world = PipelinedWorld.new(); world.lost_message = reason
		service = Service.new(); service.configure(world)
		results.clear()
		for name in ["a","b"]: service.submit("construction", read(name), note)
		world.silent[1] = true
		settle(service, world, func(): return results.size() == 2)
		var a: Dictionary = results.get("a", {})
		check(a.get("outcome") == "unknown" and a.get("message") == "The result is unknown; it will not be retried automatically" and a.get("reason", "") == reason and a.has("reason") == not reason.is_empty(), "lost reply reason was not passed through: %s" % [a])
		service.free()
	# A prediction the bridge answers as unknown is discarded, never adopted.
	world = PipelinedWorld.new()
	var served := [0]
	world.payload = func(_domain, request):
		if request.name != "p": return {}
		served[0] += 1
		return {"status":S.Rejected,"outcome_unknown":true,"message":"fixture bridge reason"} if served[0] == 1 else {}
	service = Service.new(); service.configure(world)
	results.clear()
	var signalled: Array = []
	service.completed.connect(func(ticket, _result): signalled.append(ticket))
	var first := service.submit("construction", read("a"), note)
	service.read_ahead("construction", [read("p")])
	var later := service.submit("construction", read("b"), func(_t, _r, _s): service.submit("construction", read("p"), note))
	settle(service, world, func(): return results.has("p"))
	check(world.updates == [["a","p","b"],["p"]] and results.p.status == S.Ok and results.p.get("outcome", "") != "unknown", "an unknown prediction was adopted: %s" % [world.updates])
	check(signalled.size() == 3 and signalled[0] == first and signalled[1] == later and service._requests.is_empty(), "an unknown prediction left a result or ticket")
	service.free()

# A panel as most are written: it reads `a`, predicts the reads that follow,
# and asks for each from the previous receipt.
func open_chain(service, names: Array, done: Array) -> int:
	var step: Array = [null]
	step[0] = func(index: int):
		var ticket: int = service.submit("construction", read(names[index]), func(_t, result, _s):
			done.append(result.name)
			if index + 1 < names.size(): step[0].call(index + 1))
		if index == 0:
			var rest: Array = []
			for name in names.slice(1): rest.append(read(name))
			service.read_ahead("construction", rest)
		return ticket
	return step[0].call(0)

func test_reopen_in_one_frame() -> void:
	var names := ["a","b","c","d"]
	# [first open before closing: 0 queued, 1 sent, 2 sent and served; serial
	# round trips, pipelined round trips, pipelined requests]. A sent prediction
	# may be answered before the reopened request is even sent, and is then
	# discarded unclaimed, so the reopened panel predicts its reads again:
	# extra reads inside a window instead of a round trip for each of them.
	for case in [[0,4,1,4],[1,5,1,8],[2,5,2,8]]:
		var trips := {}
		for pipelined in [false, true]:
			var world = PipelinedWorld.new() if pipelined else SerialWorld.new()
			var service := Service.new(); service.configure(world)
			var closed: Array = []
			var done: Array = []
			var first := open_chain(service, names, closed)
			if case[0] == 1: service.poll()
			if case[0] == 2: frame(service, world)
			service.detach(first)
			open_chain(service, names, done)
			settle(service, world, func(): return done.size() == names.size())
			for i in 3: frame(service, world)
			trips[pipelined] = world.updates.size()
			check(done == names and closed.is_empty(), "reopen delivered %s, closed panel saw %s" % [done, closed])
			check(world.updates.size() == (case[2] if pipelined else case[1]), "open-close-reopen (sent %s, pipelined %s) took %d round trips: %s" % [case[0], pipelined, world.updates.size(), world.updates])
			if pipelined: check(world.sequence == case[3], "open-close-reopen asked DF %d times" % world.sequence)
			check(service._requests.is_empty() and service._queue.is_empty(), "open-close-reopen left tickets behind")
			service.free()
		check(trips[true] <= trips[false], "open-close-reopen costs more round trips than the serial channel")
	# Closing withdraws the panel's unsent predictions: DF never serves them.
	var world := PipelinedWorld.new(); var service := Service.new(); service.configure(world)
	var closed: Array = []
	service.detach(open_chain(service, names, closed))
	for i in 3: frame(service, world)
	check(world.sequence == 0 and world.updates.is_empty() and service._requests.is_empty() and closed.is_empty(), "a closed panel's predictions reached DF: %s" % [world.updates])
	# A prediction another reader took over is no longer its first owner's to withdraw.
	var seen: Array = []
	var owner := service.submit("construction", read("a"), Callable())
	service.read_ahead("construction", [read("b"), read("c")])
	var reader := service.submit("construction", read("b"), func(_t, result, _s): seen.append(result.name))
	service.detach(owner)
	settle(service, world, func(): return not seen.is_empty())
	check(seen == ["b"] and world.updates == [["b","c"]] and service.result(reader).status == S.Ok, "an adopted prediction was withdrawn with its first owner: %s" % [world.updates])
	# The rest of that list passes to the reader that took it over.
	var holder := service.submit("construction", read("x"), Callable())
	service.read_ahead("construction", [read("y"), read("z")])
	var adopter := service.submit("construction", read("y"), Callable())
	service.detach(holder); service.detach(adopter)
	for i in 3: frame(service, world)
	check(world.updates.size() == 1 and world.sequence == 2 and service._requests.is_empty(), "the adopter's inherited predictions outlived it: %s" % [world.updates])
	service.free()

func test_short_page_drops_fixed_step_predictions() -> void:
	var world := PipelinedWorld.new()
	var total := 600
	# Offsets in the order DF served them, which is send order here.
	var offsets: Array = []
	# The bridge cuts the page at offset 64 short on its byte budget.
	world.payload = func(_domain, request):
		offsets.append(request.offset)
		var reply := tasks_page(request, total)
		if request.offset == 64: reply.tasks.rows = reply.tasks.rows.slice(0, 20)
		return reply
	var before_short := [-1]
	var service := Service.new(); service.configure(world)
	service.completed.connect(func(_ticket, result):
		if result.get("tasks", {}).get("offset") == 64: before_short[0] = world.sequence)
	var state := TasksState.new(); state.configure(service); state.open()
	settle(service, world, func(): return state.phase != TasksState.Phase.Reading)
	check(state.phase == TasksState.Phase.Ready and state.rows.size() == total, "a list with a short page did not populate: %d rows" % state.rows.size())
	check(state.rows.map(func(row): return row.job_id) == range(total), "rows were not read exactly once in order")
	# Real pages: 0, 32, 64 (20 rows), then 84 + 32k up to 596: twenty pages.
	# The six fixed-step predictions 96..256 travelled with page 32 and are
	# discarded; 288 was still queued when the short page arrived and is withdrawn.
	var real: Array = [0, 32, 64]
	for offset in range(84, total, 32): real.append(offset)
	check(world.sequence == offsets.size() and before_short[0] == 9, "short page arrived after %d of %d requests" % [before_short[0], offsets.size()])
	check(offsets.slice(before_short[0]) == real.slice(3) and offsets.size() == real.size() + 6, "requests after the short page were not the real cursor's pages: %s" % [offsets])
	check(not offsets.has(288) and service._requests.is_empty(), "a stale fixed-step prediction reached DF")
	state.dispose(); service.free()

func graph_payload(_domain: String, request: Dictionary) -> Dictionary:
	var counts := [40, 3, 1, 40]
	var kind: int = request.graph_kind
	var data := {"kind":kind,"actor_count":counts[0],"organization_count":counts[1],"plot_count":counts[2],"node_count":counts[3],"actors":[],"organizations":[],"plots":[],"nodes":[]}
	var firsts := [0, 20, 30]
	for index in range(request.offset, mini(counts[kind - 1], request.offset + request.limit)):
		match kind:
			1: data.actors.append({"historical_figure":index,"identity":-1,"name":"fixture","aliases":[],"principal_organization":0,"organizations":[],"plots":[0]})
			2: data.organizations.append({"name":"fixture","principal_actor":index,"first_node":firsts[index],"node_count":[20,10,10][index]})
			3: data.plots.append({"agreement":11,"master":0,"name":"fixture"})
			4:
				var organization := 0 if index < 20 else (1 if index < 30 else 2)
				data.nodes.append({"organization":organization,"actor":index,"parent":-1 if index == firsts[organization] else firsts[organization]})
	return {"justice":{"outcome":Contract.JusticeOutcome.None,"tab":5,"list_revision":33,"offset":request.offset,"total":counts[kind - 1],"graph":data}}

func test_graph_kinds_share_a_window() -> void:
	# [pipelined, round trips, frames]. Each kind used to start only from the
	# previous kind's last receipt: five round trips on the pipelined channel.
	var graphs := {}
	for case in [[false,6,7],[true,2,3]]:
		var world = PipelinedWorld.new() if case[0] else SerialWorld.new()
		world.payload = graph_payload
		var service := Service.new(); service.configure(world)
		var graph := Graph.new(); graph.configure(service); graph.open()
		var frames := settle(service, world, func(): return graph.phase != Graph.Phase.Reading)
		check(graph.phase == Graph.Phase.Ready and graph.graph.actors.size() == 40 and graph.graph.nodes.size() == 40, "graph did not assemble (pipelined %s)" % case[0])
		check(world.updates.size() == case[1] and frames == case[2] and world.sequence == 6, "graph read (pipelined %s): expected %d round trips in %d frames, took %d in %d with %d requests: %s" % [case[0], case[1], case[2], world.updates.size(), frames, world.sequence, world.updates])
		check(service._requests.is_empty() and service._queue.is_empty(), "graph read left tickets behind")
		graphs[case[0]] = graph.graph.duplicate(true)
		graph.dispose(); service.free()
	check(graphs[true] == graphs[false], "the graph assembled differently over the pipelined channel")

func run() -> void:
	test_bridge_reports_unknown_outcome()
	test_reopen_in_one_frame()
	test_short_page_drops_fixed_step_predictions()
	test_graph_kinds_share_a_window()
	test_prediction_is_not_adopted_across_a_change()
	test_sheet_open_round_trips()
	test_orphaned_reply_does_not_block_later_ones()
	test_tasks_list_round_trips()
	test_read_ahead_collapses_a_paged_list()
	test_unclaimed_read_ahead_is_discarded()
	test_reads_share_one_round_trip()
	test_window_bounds_flight()
	test_mutations_and_claims_travel_alone()
	test_bootstrap_claim_precedes_reads()
	test_follow_ups_leave_in_the_same_poll()
	test_skipped_request_is_unknown()
	test_lost_reply_does_not_condemn_the_next_request()
	test_timeouts_cover_every_sent_request()
	test_world_change_invalidates_the_window()
	print("SEMANTIC_ACTION_PIPELINE_TEST ", "PASS" if failures == 0 else "FAIL")
	quit(failures)
