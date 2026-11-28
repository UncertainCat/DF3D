extends SceneTree
# Work order details choices: paged reads, and a search that changes while a
# continuation page is in flight.
const State=preload("res://scripts/work_order_details_state.gd")
const C=preload("res://scripts/management_contract.gd")
class Service extends RefCounted:
	signal session_changed
	var next:=0
	var calls: Dictionary={}
	func submit(domain,request,callback):
		next+=1;calls[next]={"domain":domain,"request":request.duplicate(true),"callback":callback};return next
	func detach(_id):pass
	# Answers a choices read as DF would: one page of the rows matching its query.
	func reply(id: int,totals: Dictionary) -> void:
		var request: Dictionary=calls[id].request
		var details: Dictionary=request.details
		var value:={"id":request.id,"revision":9,"selected_option":details.get("option",-1),"dye_target":-1,
			"options":[{"kind":0,"caption":"Fixture option"}]}
		if details.has("option"):
			var query: String=details.get("query","")
			var cursor: int=details.get("cursor",0)
			var total: int=totals.get(query,0)
			var rows: Array=[]
			for index in range(cursor,mini(total,cursor+128)):rows.append({"id":index,"caption":"%s%d"%[query,index]})
			value.merge({"choices":rows,"choices_revision":10,"total":total,"next_cursor":cursor+rows.size() if cursor+rows.size()<total else 0})
		calls[id].callback.call(id,{"action":request.action,"status":C.ManagementStatus.Ok,"work_order":{"details":value}},request)
var failures:=0
func check(ok: bool,message: String) -> void:
	if not ok:failures+=1;push_error(message)
func settle(service: Service,state,totals: Dictionary) -> void:
	for step in 16:
		if state.ticket==0:return
		service.reply(state.ticket,totals)
func _initialize() -> void:call_deferred("run")
func run() -> void:
	var totals:={"":300,"x":3}
	var service:=Service.new();var state:=State.new();state.configure(service)
	state.open(7,55);service.reply(state.ticket,totals)
	check(state.phase==State.Phase.Ready and state.rows.is_empty(),"root read publishes the options")
	state.select_option(0);service.reply(state.ticket,totals)
	check(state.phase==State.Phase.Reading and state.rows.size()==128 and service.calls[state.ticket].request.details.cursor==128,"second page is requested after the first")
	settle(service,state,totals)
	check(state.phase==State.Phase.Ready and state.rows.size()==300,"paged choices complete")
	# A search that supersedes a continuation page restarts from the first row.
	state.select_option(0);service.reply(state.ticket,totals)
	state.set_query("x");settle(service,state,totals)
	check(state.phase==State.Phase.Ready and state.rows.size()==3 and state.rows[0].caption=="x0","superseded continuation restarts with the new search")
	# The search returns to its sent text while that continuation is still in
	# flight: the page no longer continues anything shown, and is read again.
	state.set_query("");service.reply(state.ticket,totals)
	check(state.rows.size()==128 and service.calls[state.ticket].request.details.cursor==128,"continuation of the restored search is in flight")
	state.set_query("x");state.set_query("")
	settle(service,state,totals)
	check(state.phase==State.Phase.Ready and state.rows.size()==300 and state.rows[299].caption=="299","a search changed and restored during a continuation ended %s with %d rows"%[State.Phase.find_key(state.phase),state.rows.size()])
	var ids:={}
	for row in state.rows:ids[row.id]=true
	check(ids.size()==300,"restarted choices contain each row once")
	state.dispose()
	print("WORK_ORDER_DETAILS_STATE_TEST ","PASS" if failures==0 else "FAIL")
	quit(failures)
