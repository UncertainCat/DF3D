extends SceneTree
# Live, read-only: through the viewer's own action service, claim the catalog and send the first
# read of each management domain to the running bridge. Launched by
# tools/smoke/management_read_smoke.ps1 on the staged DF3D runtime, which carries no DFHack
# scripts or other plugins, so a bridge helper that leans on something DFHack only provides
# as a side effect of its tools fails here instead of in a player's session.
const Contract = preload("res://scripts/management_contract.gd")
const Service = preload("res://scripts/semantic_action_service.gd")
const A = Contract.ManagementAction
const Ok = Contract.ManagementStatus.Ok

# Each read must be answered Ok. A refusal, an unknown outcome or no reply fails the lane.
const READS := [
	{"action": A.NoblesRead, "offset": 0, "limit": 32, "expected_list_revision": 0, "choices": []},
	{"action": A.TasksRead, "offset": 0, "limit": 32, "expected_list_revision": 0},
	{"action": A.JusticeRead, "tab": 0, "offset": 0, "limit": 32, "expected_list_revision": 0},
	{"action": A.WorkOrderList, "workshop_id": -2, "cursor": 0, "expected_list_revision": 0},
	{"action": A.AgreementList, "tracker": true},
	{"action": A.ObjectsRead, "tab": 0, "offset": 0, "limit": 32, "expected_list_revision": 0},
	{"action": A.PlacesRead, "tab": 0, "offset": 0, "limit": 32, "expected_list_revision": 0},
	{"action": A.StandingOrdersRead, "category": 0},
	{"action": A.StoneUseRead},
	{"action": A.CitizenList},
	{"action": A.WorkDetailList},
	{"action": A.ProductionList},
]

var world
var service
var rows: Array = []
var reasons: Array[String] = []

func _initialize() -> void:
	call_deferred("run")

func name_of(action: int) -> String:
	return str(A.find_key(action))

func send(domain: String, request: Dictionary) -> Dictionary:
	var box := {"done": false, "result": {}}
	var start := Time.get_ticks_msec()
	var ticket: int = service.submit(domain, request, func(_received, result, _sent): box.done = true; box.result = result)
	if ticket == 0: return {"sent": false}
	while not box.done and Time.get_ticks_msec() - start < 30000:
		world.poll(); service.poll(0.01)
		await create_timer(0.01).timeout
	if not box.done: return {"sent": true, "answered": false}
	return {"sent": true, "answered": true, "ms": Time.get_ticks_msec() - start, "status": int(box.result.get("status", -1)),
		"outcome": str(box.result.get("outcome", "")), "message": str(box.result.get("message", ""))}

func judge(label: String, reply: Dictionary) -> void:
	reply["read"] = label
	rows.append(reply)
	if not reply.get("sent", false): reasons.append(label + ": not sent")
	elif not reply.get("answered", false): reasons.append(label + ": no reply")
	elif reply.outcome == "unknown": reasons.append(label + ": unknown outcome: " + reply.message)
	elif reply.status != Ok: reasons.append(label + ": refused: " + reply.message)

func run() -> void:
	var output := OS.get_environment("DF3D_MANAGEMENT_READ_OUT")
	world = Df3dWorld.new()
	root.add_child(world)
	if not world.attach():
		reasons.append("bridge attach failed: " + str(world.last_error()))
	else:
		var deadline := Time.get_ticks_msec() + 120000
		while not world.terrain_loaded() and Time.get_ticks_msec() < deadline:
			world.poll(); await create_timer(0.01).timeout
		if not world.terrain_loaded(): reasons.append("no loaded fortress")
		else:
			service = Service.new()
			root.add_child(service)
			# Without bootstrap, so the claim below is this test's own and its reply is observed.
			service.configure(world)
			judge("Catalog", await send("construction", {"action": A.Catalog}))
			if reasons.is_empty():
				for request in READS:
					judge(name_of(request.action), await send(Contract.domain_of(request.action), request))
	var file := FileAccess.open(output, FileAccess.WRITE)
	file.store_string(JSON.stringify({"status": "passed" if reasons.is_empty() else "failed", "reasons": reasons, "reads": rows}, "  "))
	file.close()
	print("MANAGEMENT_READ_LIVE ", "passed" if reasons.is_empty() else "failed", " ", reasons)
	quit(0 if reasons.is_empty() else 1)
