extends SceneTree
# Presentation corrections recorded in ENGINEERING.md's native bug register.
# Fixtures keep the native (defective) captures; each block names its entry and
# asserts DF3D's corrected behavior.
const PlacesView=preload("res://scripts/places_view.gd")
const StandingView=preload("res://scripts/standing_orders_view.gd")
const WorkView=preload("res://scripts/work_details_view.gd")
const WorkState=preload("res://scripts/work_details_state.gd")
const JusticeView=preload("res://scripts/justice_view.gd")
const JusticeState=preload("res://scripts/justice_state.gd")
const CageView=preload("res://scripts/cage_sheet_view.gd")
const ResidentsState=preload("res://scripts/residents_state.gd")
const Help=preload("res://scripts/native_hover_view.gd")
const C=preload("res://scripts/management_contract.gd")
const Service=preload("res://tests/work_details_state_test.gd").Service
const FIXTURES="res://../../../fixtures/production/"
var failures:=0
class Settings extends RefCounted:
	enum Phase { Ready }
	var phase:=Phase.Ready
	var category:=0
	var settings: Array=[]
	var changed: Array=[]
	func set_value(id: int,value: int) -> void:changed.append([id,value])
func check(ok: bool,message: String) -> void:
	if not ok:failures+=1;push_error(message)
func fixture(name: String) -> Dictionary:
	return JSON.parse_string(FileAccess.get_file_as_string(FIXTURES+name))
func key(view,code: int,control:=true,shift:=false,echo:=false) -> void:
	var event:=InputEventKey.new();event.pressed=true;event.keycode=code;event.ctrl_pressed=control;event.shift_pressed=shift;event.echo=echo;view._input(event)
func _initialize() -> void:call_deferred("run")
func run() -> void:
	places()
	standing_orders()
	work_details()
	justice()
	cage()
	residents()
	tasks()
	await process_frame
	if failures==0:print("NATIVE_BUG_CORRECTIONS_PASS")
	quit(1 if failures else 0)

func places() -> void:
	# Register: Places empty Stockpiles text lacks its period.
	var places: Dictionary=fixture("native_places.json")
	var native: Array=places.empty_reference.captions
	check(str(native[2][0])=="You do not have any stockpiles","fixture keeps the native caption without its period")
	for tab in 6:
		check(str(PlacesView.EMPTY_CAPTIONS[tab][0]).ends_with("."),"empty Places tab %d ends its first sentence" % tab)
		var expected: String=str(native[tab][0])+("." if tab==2 else "")
		check(PlacesView.EMPTY_CAPTIONS[tab][0]==expected and PlacesView.EMPTY_CAPTIONS[tab][1]==native[tab][1],"empty Places tab %d otherwise keeps native copy" % tab)
	# Register: Places hospital patient count is drawn over the staff count.
	var view:=PlacesView.new()
	var hospital: Dictionary=places.hospital_queue_reference.hospital_row
	check(hospital.status_caption=="4 assigned" and hospital.status_overlay=="1 patient","fixture hospital row changed")
	check(view.status_overlay_offset(hospital)==36,"patients are drawn on the line below the staff count")
	var unstaffed: Dictionary=hospital.duplicate();unstaffed.status_caption=""
	check(view.status_overlay_offset(unstaffed)==24,"patients keep the first line when no staff caption shares it")
	view.free()

func standing_orders() -> void:
	# Register: Standing orders Workshops second column draws and clicks at
	# different positions. Native draws column two 41 cells right and clicks 51.
	var view:=StandingView.new();var state:=Settings.new();root.add_child(view)
	for id in 11:state.settings.append({"id":id,"value":0,"visible":true,"editable":true})
	view.state=state;view.layout(Vector2(1200,800))
	var top: int=view.list_top()
	check(view.setting_rect(8).position==Vector2(16+41*8,top),"second column hit box sits on its drawn button")
	check(view.setting_at(Vector2(300,top+10))==0,"first column still toggles its own setting")
	# Native x 444 (panel x 412) is on the second column's art but toggled weaving.
	check(view.setting_at(Vector2(412,top+10))==8,"a click on the second column's art toggles the second column")
	check(view.setting_at(Vector2(700,top+46))==9,"second column rows follow their drawn rows")
	check(view.setting_at(Vector2(760,top+10))==-1,"the native hit strip right of the art is no longer active")
	var click:=InputEventMouseButton.new();click.pressed=true;click.button_index=MOUSE_BUTTON_LEFT;click.position=Vector2(412,top+10)
	view._gui_input(click)
	check(state.changed==[[8,1]],"clicking the drawn second-column button changes that setting: "+str(state.changed))
	view.state=null;view.queue_free()

func work_details() -> void:
	var service:=Service.new();root.add_child(service)
	var state:=WorkState.new();state.configure(service);state.phase=WorkState.Phase.Ready
	state.selected={"index":0,"revision":7,"name":"Synthetic detail","mode":3,"cannot_be_everybody":false}
	var view:=WorkView.new();root.add_child(view);view.state=state;view.layout(Vector2(1200,800))
	view.search=preload("res://scripts/area_owner_filter.gd").new();view.add_child(view.search)
	# Register: Work Details sort tooltips advertise keyboard shortcuts that do
	# nothing. keyboard_discovery.dispatch_reference records native ignoring both.
	check(Help.WORK_DETAIL_WIDGET_HELP.name.key=="Ctrl+n" and Help.WORK_DETAIL_WIDGET_HELP.skills.key=="Ctrl+i","native tooltips still advertise the two shortcuts")
	key(view,KEY_N);check(state.priorities==[C.WorkDetailWorkerSort.Skills],"sort shortcut needs the right-panel gate Filter uses")
	key(view,KEY_RIGHT,false)
	key(view,KEY_N,true,true);key(view,KEY_N,true,false,true)
	check(state.priorities==[C.WorkDetailWorkerSort.Skills],"Shift and key repeat are not the advertised binding")
	var before: int=service.next
	key(view,KEY_N)
	check(state.priorities==[C.WorkDetailWorkerSort.Name] and service.next==before+1,"Ctrl+n sorts by name like a click on the header")
	key(view,KEY_I)
	check(state.priorities==[C.WorkDetailWorkerSort.Skills] and service.next==before+2,"Ctrl+i sorts by skills like a click on the header")
	var direction: bool=state.directions[C.WorkDetailWorkerSort.Skills]
	key(view,KEY_I);check(state.directions[C.WorkDetailWorkerSort.Skills]!=direction,"repeating the shortcut reverses the active sort as a second click does")
	state.editing_settings=true;key(view,KEY_N)
	check(state.priorities==[C.WorkDetailWorkerSort.Skills],"settings page has no roster to sort");state.editing_settings=false
	# Register: Work Details skill text exceeds its fixed worker row.
	var skills: Array=[]
	for index in 11:skills.append({"caption":"Synthetic skill %d" % index})
	check(view.visible_skills({"skills":skills})==2,"a 36-pixel worker row shows the two skill captions that fit it")
	check(view.visible_skills({"skills":skills.slice(0,1)})==1 and view.visible_skills({"skills":[]})==0,"short skill lists are unchanged")
	# Register: Work Details long names spill across the worker roster.
	var button: Rect2=view.detail_rect(view.detail_first)
	check(view.detail_name_width()>0 and button.position.x+48+view.detail_name_width()<=button.end.x-8,"detail names are clipped inside the sidebar button")
	check(button.position.x+48+view.detail_name_width()<264,"detail names stop before the worker roster")
	view.state=null;view.queue_free();state.dispose();service.queue_free()

func justice() -> void:
	var service:=Service.new();root.add_child(service)
	var state:=JusticeState.new();state.configure(service)
	var view:=JusticeView.new();root.add_child(view);view.layout(Vector2(1200,800));view.state=state
	view.search=preload("res://scripts/area_owner_filter.gd").new();view.add_child(view.search)
	# Register: Witness captions extend past the panel edge.
	var long: String=fixture("native_justice.json").witness_intrinsic_width_reference.long_widgets[0].text
	var cells: int=view.witness_cells()
	check(cells>0 and long.length()>cells,"fixture witness caption is wider than the panel")
	var shown: String=JusticeView.clip_cells(long,cells)
	check(view.detail_x()+shown.length()*8<=view.size.x-32 and long.begins_with(shown),"witness caption is clipped inside the panel")
	check(JusticeView.clip_cells("Witness: Mosus Paintposts.",cells)=="Witness: Mosus Paintposts.","captions that fit are unchanged")
	# Register: Name sort shortcut does nothing (filter_keyboard_reference).
	state.open(3);var guard=state.guard
	service.reply(guard.ticket,{"justice":{"outcome":C.JusticeOutcome.None,"tab":3,"list_revision":31,"offset":0,"total":1,"rows":[],"guard":{"caption":"fixture","color":12,"rows":[{"unit_id":42,"rank":2000,"first_line":"fixture","second_line":"","name_color":{"color":[5,0,1],"alternate":[5,0,1],"effect":0},"position":Vector3i(1,2,3)}]}}})
	check(guard.phase==guard.Phase.Ready,"guard roster fixture did not load")
	var before: int=service.next
	key(view,KEY_N,true,true);key(view,KEY_N,true,false,true);key(view,KEY_N,false)
	check(service.next==before,"only plain Ctrl+n is the advertised binding")
	var direction: bool=guard.directions[C.JusticeCandidateColumn.Name];var active: bool=guard.priorities.has(C.JusticeCandidateColumn.Name)
	key(view,KEY_N)
	check(service.next==before+1 and guard.priorities==[C.JusticeCandidateColumn.Name],"Ctrl+n sorts the roster by name")
	check(guard.directions[C.JusticeCandidateColumn.Name]==((not direction) if active else direction),"Ctrl+n follows the header click's direction rule")
	check(service.calls[service.next].intent.sorts.back().column==C.JusticeCandidateColumn.Name,"name sort reaches the roster request")
	view.state=null;view.queue_free();state.dispose();service.queue_free()

func cage() -> void:
	# Register: Cage sheet draws a blank row for a contained animal item.
	var view:=CageView.new()
	check(view._occupant_visible({"id":5969,"entity":2,"contained":true,"assigned":false,"resolved":true}),"a caged pet item has a drawn row")
	check(view._occupant_visible({"id":6960,"entity":1,"contained":false,"assigned":true,"resolved":true}),"assigned units keep their row")
	check(not view._occupant_visible({"id":7,"entity":1,"contained":true,"assigned":false,"resolved":false}),"unresolved references stay blank slots")
	view.free()

func residents() -> void:
	# Register: Residents accented search misses the matching activity caption.
	# Native normalizes the textbox's UTF-8 as CP437; DF3D sends CP437 bytes.
	var typed:=PackedByteArray([0x54,0xc3,0xa2,0x6d,0x6f,0x6c]) # "Tâmol" as the textbox stores it
	var native:=PackedByteArray([0x54,0x83,0x6d,0x6f,0x6c])
	check(ResidentsState.native_query_bytes(typed)==native,"accented query reaches the native normalizer as CP437")
	check(ResidentsState.native_query_bytes("tamol".to_ascii_buffer())=="tamol".to_ascii_buffer(),"ASCII queries are unchanged")
	check(ResidentsState.native_query_bytes(PackedByteArray([0x54,0xc3]))==PackedByteArray([0x54,0xc3]),"a partial character at the byte limit is passed through")
	check(ResidentsState.native_query_bytes(PackedByteArray([0xe6,0x97,0xa5]))==PackedByteArray([0xe6,0x97,0xa5]),"characters DF cannot display are passed through")
	var service:=Service.new();root.add_child(service)
	var state:=ResidentsState.new();state.configure(service);state.open()
	state.set_query(typed)
	var intent: Dictionary=service.calls[service.next].intent
	check(intent.action==C.ManagementAction.ResidentsQuery and intent.query_bytes==native,"Residents query sends CP437 bytes")
	check(state.query==typed,"the textbox keeps what was typed")
	state.close();service.queue_free()

func tasks() -> void:
	# Register: Tasks destination names spill outside the panel at narrow widths.
	var Tasks=preload("res://scripts/tasks_view.gd")
	check(Tasks.destination_caption("Craftsdwarf's Workshop",-4)=="","a negative column width draws no destination name")
	check(Tasks.destination_caption("Craftsdwarf's Workshop",0)=="" and Tasks.destination_caption("Craftsdwarf's Workshop",3)=="Cra","native zero-to-three cell truncation is unchanged")
	check(Tasks.destination_caption("Craftsdwarf's Workshop",10)=="Craftsd..." and Tasks.destination_caption("Still",10)=="Still","native abbreviation is unchanged where the column has room")
