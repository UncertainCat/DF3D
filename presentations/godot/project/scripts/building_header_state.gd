extends RefCounted
# One building's independently revisioned header authority; DF owns all effects.
signal changed
signal applied
const C=preload("res://scripts/management_contract.gd")
const SUPPORTED_TYPES=[0,1,2,3,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,31,32,33,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54]
enum Phase { Closed, Reading, Ready, Applying, Rejected, Stale, Unknown, Unavailable }
var service
var phase:=Phase.Closed
var building_id: int=-1
var snapshot: Dictionary={}
var ticket:=0
var generation:=0
var name_session
var refresh_ticket:=0
var refresh_age:=0.0

func _retire_refresh() -> void:
	var previous:=refresh_ticket;refresh_ticket=0;refresh_age=0.0
	if service!=null and previous!=0:service.detach(previous)

# Reads retain the displayed authority and never reserve the input controls.
# An edit retires the read and still uses the displayed revision as its guard.
func poll_refresh(delta: float) -> void:
	if phase!=Phase.Ready or ticket!=0 or name_session!=null:return
	refresh_age+=maxf(0.0,delta)
	if refresh_ticket!=0 or refresh_age<0.5:return
	refresh_age=0.0
	var owner:=generation
	refresh_ticket=service.submit("production",{"action":C.ManagementAction.ProductionInspect,"building_header":true,"building_id":building_id},func(received,result,sent):
		if owner!=generation or received!=refresh_ticket:return
		refresh_ticket=0;refresh_age=0.0
		_receive(result,sent))
	if refresh_ticket==0:_fail(Phase.Unavailable)

func configure(source) -> void:
	dispose();service=source
	if service!=null:service.session_changed.connect(_session_changed)

func dispose() -> void:
	close()
	if service!=null and service.session_changed.is_connected(_session_changed):service.session_changed.disconnect(_session_changed)
	service=null

func close() -> void:
	_retire_refresh()
	generation+=1
	var previous_name=name_session;name_session=null
	if previous_name!=null:previous_name.finish()
	var previous:=ticket;ticket=0;building_id=-1;snapshot={};phase=Phase.Closed
	if service!=null and previous!=0:service.detach(previous)
	changed.emit()

func _session_changed() -> void:
	close();phase=Phase.Unavailable;changed.emit()

func open(id: int) -> void:
	close()
	if id<0 or id>2147483647:_fail(Phase.Rejected);return
	if service==null:_fail(Phase.Unavailable);return
	building_id=id;_read()

func refresh() -> void:
	if building_id<0 or ticket!=0 or name_session!=null or phase in [Phase.Closed,Phase.Unavailable]:return
	_read()

# The read open(id) submits. An owner that already knows which building a
# pending selection will resolve to may offer it to the service as read-ahead.
static func read_intent(id: int) -> Dictionary:
	return {"action":C.ManagementAction.ProductionInspect,"building_header":true,"building_id":id}

func _read() -> void:
	_retire_refresh()
	snapshot={};phase=Phase.Reading
	_send(read_intent(building_id))

func begin_name_entry() -> bool:
	if phase!=Phase.Ready or ticket!=0 or name_session!=null or snapshot.get("type",-1) not in SUPPORTED_TYPES or snapshot.get("removing",true) or snapshot.stage!=snapshot.max_stage:return false
	_retire_refresh()
	var owner:=generation
	var owned=load("res://scripts/farm_rename_session.gd").new()
	service.add_child(owned);owned.configure(service,snapshot,true)
	if owned.stopped:return false
	name_session=owned;phase=Phase.Applying
	owned.changed.connect(func(observed):
		if owner!=generation or name_session!=owned:return
		snapshot=observed.duplicate(true);phase=Phase.Applying;changed.emit();applied.emit())
	owned.finished.connect(func():
		if owner!=generation or name_session!=owned:return
		name_session=null;phase=Phase.Ready;changed.emit())
	owned.failed.connect(func(result):
		if owner!=generation or name_session!=owned:return
		name_session=null
		var outcome: int=result.get("production",{}).get("building_header",{}).get("outcome",C.FarmEditOutcome.None)
		_fail(Phase.Unknown if result.get("outcome","")=="unknown" or outcome==C.FarmEditOutcome.Unknown else Phase.Stale if outcome==C.FarmEditOutcome.Stale else Phase.Rejected))
	changed.emit();return true

func edit_name_entry(value: String) -> void:
	if name_session!=null:name_session.edit(value)

func finish_name_entry() -> void:
	if name_session!=null:name_session.finish()

func rename(value: String) -> void:
	var bytes:=value.to_utf8_buffer()
	if bytes.size()>90 or bytes.has(0):return
	_edit(C.FarmOperation.Rename,{"farm_name":value})

func request_removal() -> void:_edit(C.FarmOperation.Remove,{})
func cancel_removal() -> void:_edit(C.FarmOperation.CancelRemoval,{})
func set_depot_mode(mode: int) -> void:
	if phase!=Phase.Ready or snapshot.get("type",-1)!=6 or snapshot.get("removing",false) or mode not in [0,1,2]:return
	_edit(C.FarmOperation.DepotMode,{"item_value":mode})

func set_pump_manual(desired: bool) -> void:
	if snapshot.get("type",-1)!=33 or not snapshot.has("machinery"):return
	_edit(C.FarmOperation.PumpManual,{"item_value":int(desired)})

func set_trap_bait(bait: int) -> void:
	if snapshot.get("type",-1)!=24 or snapshot.get("trap",{}).get("state",-1)!=1 or bait not in [-1,44,48,49]:return
	_edit(C.FarmOperation.TrapBait,{"item_value":bait})

func set_hive_setting(install: bool,enabled: bool) -> void:
	if snapshot.get("type",-1)!=49:return
	_edit(C.FarmOperation.HiveInstall if install else C.FarmOperation.HiveGather,{"item_value":int(enabled)})

func set_siege_mode(mode: int) -> void:
	if snapshot.get("type",-1)!=22 or mode<0 or mode>4:return
	_edit(C.FarmOperation.SiegeMode,{"item_value":mode})

func set_siege_resting(direction: int) -> void:
	if snapshot.get("type",-1)!=22 or snapshot.get("siege",{}).get("type",-1)!=2 or direction<0 or direction>7:return
	_edit(C.FarmOperation.SiegeResting,{"item_value":direction})

func _edit(operation: int,fields: Dictionary) -> void:
	if phase!=Phase.Ready or ticket!=0 or snapshot.is_empty() or snapshot.get("type",-1) not in SUPPORTED_TYPES or snapshot.stage!=snapshot.max_stage:return
	if snapshot.removing!=(operation==C.FarmOperation.CancelRemoval):return
	_retire_refresh()
	var intent={"action":C.ManagementAction.FarmEdit,"building_header":true,"building_id":building_id,
		"expected_revision":snapshot.revision,"farm_operation":operation}
	intent.merge(fields);phase=Phase.Applying;_send(intent)

func _send(intent: Dictionary) -> void:
	var owner:=generation
	ticket=service.submit("production",intent,func(received,result,sent):
		if owner==generation and received==ticket:_receive(result,sent))
	if ticket==0:_fail(Phase.Unavailable);return
	changed.emit()

func _fail(next: Phase) -> void:
	phase=next;snapshot={};changed.emit()

static func valid_snapshot(value: Dictionary,id: int) -> bool:
	for field in ["id","type","revision","stage","max_stage"]:
		if typeof(value.get(field))!=TYPE_INT:return false
	if value.id!=id or id<0 or id>2147483647 or value.type not in SUPPORTED_TYPES or value.revision<=0 or value.stage<0 or value.max_stage<value.stage or value.max_stage>2147483647:return false
	for field in ["custom_name","native_name","header_name"]:
		if typeof(value.get(field))!=TYPE_STRING:return false
		var bytes: PackedByteArray=value[field].to_utf8_buffer()
		if bytes.size()>1536 or bytes.has(0) or (field!="custom_name" and bytes.is_empty()):return false
	for field in ["removing","suspended","has_worker","forbidden"]:
		if typeof(value.get(field))!=TYPE_BOOL:return false
	if value.has("appearance") and not preload("res://scripts/item_sheet_state.gd")._valid_recipe(value.appearance):return false
	if not valid_siege(value) or not valid_special(value) or not valid_cage(value) or not valid_funerary(value) or not valid_machinery(value) or not valid_well(value) or not valid_depot(value):return false
	return value.removing or (not value.suspended and not value.has_worker)

static func valid_siege(value: Dictionary) -> bool:
	if value.type!=22:return not value.has("siege")
	if typeof(value.get("siege"))!=TYPE_DICTIONARY or value.siege.size()!=8:return false
	var body: Dictionary=value.siege
	for field in ["type","action","resting","facing","loaded","available","squads","hunters"]:
		if typeof(body.get(field))!=TYPE_INT:return false
	if body.type<0 or body.type>2 or body.action<0 or body.action>4 or body.resting<0 or body.resting>7 or body.facing<0 or body.facing>7:return false
	for field in ["loaded","available","squads","hunters"]:
		if body.type==2:
			if body[field]<0 or body[field]>2147483647:return false
		elif body[field]!=-1:return false
	return true

static func valid_special(value: Dictionary) -> bool:
	for pair in [[24,"trap"],[48,"nest"],[49,"hive"]]:
		if (value.type==pair[0])!=value.has(pair[1]):return false
		if value.has(pair[1]) and typeof(value[pair[1]])!=TYPE_DICTIONARY:return false
	if value.has("nest"):
		var body: Dictionary=value.nest
		if typeof(body.get("claimant_id"))!=TYPE_INT or body.claimant_id< -1 or body.claimant_id>2147483647:return false
		if not _special_text(body,"status",false) or not _special_text(body,"name",true):return false
		if (body.claimant_id>=0)!=body.has("name_color") or (body.claimant_id<0 and not body.name.is_empty()):return false
		if body.has("name_color"):
			if typeof(body.name_color)!=TYPE_DICTIONARY:return false
			var color: Dictionary=body.name_color
			if typeof(color.get("effect"))!=TYPE_INT or color.effect<0 or color.effect>3:return false
			for key in ["color","alternate"]:
				if typeof(color.get(key))!=TYPE_ARRAY or color[key].size()!=3:return false
				for i in range(3):
					if typeof(color[key][i])!=TYPE_INT or color[key][i]<0 or color[key][i]>(1 if i==2 else 7):return false
	if value.has("trap"):
		var body: Dictionary=value.trap
		for key in ["state","bait_type","item_id"]:
			if typeof(body.get(key))!=TYPE_INT:return false
		if body.state<0 or body.state>3 or body.bait_type< -32768 or body.bait_type>32767 or body.item_id< -1 or body.item_id>2147483647:return false
		if not _special_text(body,"status",body.state==0) or not _special_text(body,"name",true):return false
		if (body.state>=2)!=(body.item_id>=0) or (body.state<2 and not body.name.is_empty()) or (body.state==0 and not body.status.is_empty()):return false
	if value.has("hive"):
		var body: Dictionary=value.hive
		for key in ["flags","crowding","colony_race","matching_colonies"]:
			if typeof(body.get(key))!=TYPE_INT:return false
		if typeof(body.get("outdoor_access"))!=TYPE_BOOL or body.flags<0 or body.flags>4294967295 or body.crowding<0 or body.crowding>2:return false
		if body.colony_race< -1 or body.colony_race>2147483647 or body.matching_colonies<0 or body.matching_colonies>100000:return false
		if body.colony_race<0 and (body.matching_colonies!=0 or body.crowding!=0):return false
	return true

static func _special_text(body: Dictionary,key: String,empty: bool) -> bool:
	if typeof(body.get(key))!=TYPE_STRING:return false
	var bytes: PackedByteArray=body[key].to_utf8_buffer()
	return bytes.size()<=6144 and not bytes.has(0) and (empty or not bytes.is_empty())

static func valid_cage(value: Dictionary) -> bool:
	if value.type not in [27,28]:return not value.has("cage")
	if typeof(value.get("cage"))!=TYPE_DICTIONARY:return false
	var body: Dictionary=value.cage
	if value.type==27 and (body.get("glass",false) or body.get("aquarium",false)):return false
	for field in ["justice_restraint","glass","aquarium"]:
		if typeof(body.get(field))!=TYPE_BOOL:return false
	if typeof(body.get("room"))!=TYPE_DICTIONARY:return false
	var room: Dictionary=body.room
	for field in ["room_id","room_type","location_type","location_tier"]:
		if typeof(room.get(field))!=TYPE_INT:return false
	if typeof(room.get("location_has_contents"))!=TYPE_BOOL:return false
	if room.location_type< -1 or room.location_type>255 or room.location_tier< -2147483648 or room.location_tier>2147483647:return false
	if (room.room_id<0 and room.location_type!=-1) or (room.location_type==-1 and room.location_has_contents) or (not room.location_has_contents and room.location_tier!=-1):return false
	if room.room_id< -1 or room.room_id>2147483647:return false
	for field in ["introduction","name"]:
		if typeof(room.get(field))!=TYPE_STRING or room[field].to_utf8_buffer().size()>1536 or room[field].to_utf8_buffer().has(0):return false
	if typeof(room.get("notices"))!=TYPE_ARRAY or room.notices.size()>3:return false
	for notice in room.notices:
		if typeof(notice)!=TYPE_STRING or notice.is_empty() or notice.to_utf8_buffer().size()>1536 or notice.to_utf8_buffer().has(0):return false
	var single: bool=room.room_id>=0
	return single==(not room.name.is_empty()) and single==(not room.introduction.is_empty()) and ((room.room_type>=79 and room.room_type<=97 and room.notices.is_empty()) if single else room.room_type==-1)

func set_cage_aquarium(desired: bool) -> void:
	var body: Dictionary=snapshot.get("cage",{})
	if snapshot.get("type",-1)!=28 or body.get("justice_restraint",true) or not body.get("glass",false):return
	_edit(C.FarmOperation.CageAquarium,{"item_value":int(desired)})

static func valid_depot(value: Dictionary) -> bool:
	if value.type!=6:return not value.has("depot")
	if typeof(value.get("depot"))!=TYPE_DICTIONARY:return false
	var body: Dictionary=value.depot
	for field in ["requested","anyone","goods_available","trade_available","bright","accessible"]:
		if typeof(body.get(field))!=TYPE_BOOL:return false
	for field in ["awaiting_items","worker_id","broker_id","foreground","background"]:
		if typeof(body.get(field))!=TYPE_INT:return false
	for field in ["broker_name","activity"]:
		if typeof(body.get(field))!=TYPE_STRING or body[field].to_utf8_buffer().size()>512 or body[field].to_utf8_buffer().has(0):return false
	if body.size()!=(14 if body.has("broker_appearance") else 13) or body.awaiting_items<0 or body.awaiting_items>1048576 or body.worker_id< -1 or body.worker_id>2147483647 or body.broker_id< -1 or body.broker_id>2147483647 or body.foreground<0 or body.foreground>7 or body.background<0 or body.background>7 or (body.trade_available and not body.goods_available):return false
	if body.has("broker_appearance") and not preload("res://scripts/item_sheet_state.gd")._valid_recipe(body.broker_appearance):return false
	return not body.broker_name.is_empty() if body.broker_id>=0 else (body.broker_name.is_empty() and body.activity.is_empty() and body.foreground==7 and body.background==0 and not body.bright and not body.accessible and not body.has("broker_appearance"))

static func valid_well(value: Dictionary) -> bool:
	if value.type!=18:return not value.has("well")
	return typeof(value.get("well"))==TYPE_DICTIONARY and value.well.size()==1 and typeof(value.well.get("status"))==TYPE_INT and value.well.status in [0,1,2,3]

static func valid_machinery(value: Dictionary) -> bool:
	if value.type not in [33,40,41,42,43,44,50]:return not value.has("machinery")
	if typeof(value.get("machinery"))!=TYPE_DICTIONARY:return false
	var body: Dictionary=value.machinery
	if body.size()!=8:return false
	for field in ["machine_id","produced","required","status","pump_manual","pump_direction"]:
		if typeof(body.get(field))!=TYPE_INT or body[field]<-2147483648 or body[field]>2147483647:return false
	for field in ["stable_foundation","disengaged"]:
		if typeof(body.get(field))!=TYPE_BOOL:return false
	if body.status<0 or body.status>4 or body.machine_id<-1 or (body.status!=0)!=(body.machine_id>=0):return false
	if body.status==0 and (body.produced!=0 or body.required!=0):return false
	if body.disengaged and value.type!=40:return false
	return (body.pump_manual in [0,1] and body.pump_direction in [0,1,2,3]) if value.type==33 else (body.pump_manual==-1 and body.pump_direction==-1)

static func valid_funerary(value: Dictionary) -> bool:
	if value.type not in [3,46]:return not value.has("funerary")
	if typeof(value.get("funerary"))!=TYPE_DICTIONARY:return false
	var body: Dictionary=value.funerary
	for field in ["unit_id","historical_figure_id","room_id","room_type"]:
		if typeof(body.get(field))!=TYPE_INT or body[field]<-1 or body[field]>2147483647:return false
	for field in ["introduction","name","room_introduction","room_name","deceased"]:
		if typeof(body.get(field))!=TYPE_STRING:return false
		var bytes: PackedByteArray=body[field].to_utf8_buffer()
		if bytes.size()>1536 or bytes.has(0):return false
	if typeof(body.get("notices"))!=TYPE_ARRAY or body.notices.size()>3:return false
	for notice in body.notices:
		if typeof(notice)!=TYPE_STRING or notice.is_empty():return false
		var bytes: PackedByteArray=notice.to_utf8_buffer()
		if bytes.size()>1536 or bytes.has(0):return false
	var named: bool=not body.name.is_empty()
	var owner: bool=body.unit_id>=0
	var room: bool=body.room_id>=0
	if named!=not body.introduction.is_empty():return false
	if room!=(body.room_type==97) or (not room and body.room_type!=-1):return false
	if room!=not body.room_name.is_empty() or room!=not body.room_introduction.is_empty():return false
	if owner!=body.has("owner_appearance") or (not owner and not body.deceased.is_empty()):return false
	if owner and not preload("res://scripts/item_sheet_state.gd")._valid_recipe(body.owner_appearance):return false
	if value.type==3:
		return body.historical_figure_id==-1 and named==owner and (not owner or room) and (body.notices.is_empty() or (not named and not room))
	return not owner and not room and body.notices.is_empty() and named==(body.historical_figure_id>=0)

func _receive(result: Dictionary,sent: Dictionary) -> void:
	ticket=0
	var editing: bool=sent.action==C.ManagementAction.FarmEdit
	var state: Dictionary=result.get("production",{}).get("building_header",{})
	var outcome: int=state.get("outcome",C.FarmEditOutcome.None)
	if result.get("outcome","")=="unknown" or outcome==C.FarmEditOutcome.Unknown:_fail(Phase.Unknown);return
	if result.get("status",C.ManagementStatus.Rejected)!=C.ManagementStatus.Ok:
		_fail(Phase.Stale if editing and outcome==C.FarmEditOutcome.Stale else Phase.Rejected);return
	var observed: Dictionary=state.get("snapshot",{})
	var operation: int=state.get("operation",-1)
	var missing=state.get("missing_building_id",-1)
	if typeof(missing)!=TYPE_INT or missing< -1:_fail(Phase.Unknown if editing else Phase.Rejected);return
	if missing>=0:
		if editing or missing!=building_id or result.get("action",-1)!=sent.action or state.has("snapshot") or outcome!=C.FarmEditOutcome.None or operation!=C.FarmOperation.Crop:
			_fail(Phase.Unknown if editing else Phase.Rejected);return
		close();return
	if result.get("action",-1)!=sent.action or not valid_snapshot(observed,building_id) or \
		outcome!=(C.FarmEditOutcome.Completed if editing else C.FarmEditOutcome.None) or \
		operation!=(sent.farm_operation if editing else C.FarmOperation.Crop):
		_fail(Phase.Unknown if editing else Phase.Rejected);return
	if editing:
		if observed.stage!=observed.max_stage or observed.removing!=(operation==C.FarmOperation.Remove) or \
			(operation==C.FarmOperation.Rename and observed.custom_name!=sent.farm_name) or \
			(operation==C.FarmOperation.PumpManual and (observed.type!=33 or observed.machinery.pump_manual!=sent.item_value)) or \
			(operation==C.FarmOperation.CageAquarium and (observed.type!=28 or observed.cage.justice_restraint or not observed.cage.glass or observed.cage.aquarium!=(sent.item_value==1))) or \
			(operation==C.FarmOperation.TrapBait and (observed.type!=24 or observed.trap.state!=1 or observed.trap.bait_type!=sent.item_value)) or \
			(operation==C.FarmOperation.SiegeMode and (observed.type!=22 or observed.siege.action!=sent.item_value)) or \
			(operation==C.FarmOperation.SiegeResting and (observed.type!=22 or observed.siege.type!=2 or observed.siege.resting!=sent.item_value)) or \
			(operation in [C.FarmOperation.HiveInstall,C.FarmOperation.HiveGather] and (observed.type!=49 or bool(observed.hive.flags & (1 if operation==C.FarmOperation.HiveInstall else 2))!=(sent.item_value==1))) or \
			(operation==C.FarmOperation.DepotMode and (observed.type!=6 or observed.depot.requested!=(sent.item_value!=2) or (sent.item_value!=2 and observed.depot.anyone!=(sent.item_value==1)))):
			_fail(Phase.Unknown);return
	var different: bool=phase!=Phase.Ready or snapshot!=observed
	snapshot=observed.duplicate(true);phase=Phase.Ready
	if different:changed.emit()
	if editing:applied.emit()
