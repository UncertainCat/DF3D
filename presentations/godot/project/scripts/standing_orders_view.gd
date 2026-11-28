extends "res://scripts/location_staff_candidates_frame.gd"
# Staged scalar pages; native captures are recorded in native_standing_orders.json. Other Labor workflows remain
# unfinished and this surface must not become a public replacement yet.
signal information_requested(caption: String)
signal cancelled
signal stone_use_requested
signal kitchen_requested
signal hunter_ammunition_requested
signal chores_requested
signal work_details_requested
const InfoTabs=preload("res://scripts/work_order_info_tabs.gd")
const CAPTIONS=[["No automatic weaving", "Automatically weave dyed thread", "Automatically weave all thread"], ["Use any cloth", "Use only dyed cloth"], ["No automatic web collection", "Automatically collect webs"], ["No automatic slaughter", "Slaughter any marked animal"], ["No automatic butchery", "Automatically butcher carcasses"], ["No automatic fish cleaning", "Automatically clean fish"], ["Do not automate kitchen", "Automate kitchen"], ["Do not automate tannery", "Automate tannery"], ["Do not automate kiln", "Automate kiln"], ["Do not automate smelter", "Automate smelter"], ["Do not automate other shops", "Automate other shops"]]
const CATEGORY_CAPTIONS={1:[["Workers ignore animals", "Workers gather animals"], ["Workers ignore food", "Workers gather food"], ["Workers ignore furniture", "Workers gather furniture"], ["Workers ignore bodies", "Workers gather bodies"], ["Workers ignore minerals", "Workers gather minerals"], ["Workers ignore wood", "Workers gather wood"]],2:[["Workers ignore refuse", "Workers gather refuse"], ["Workers ignore outdoor refuse", "Workers gather outdoor refuse"], ["Workers ignore outdoor vermin remains", "Workers gather outdoor vermin remains"], ["Workers save corpses", "Workers dump corpses"], ["Workers save skulls", "Workers dump skulls"], ["Workers save bones", "Workers dump bones"], ["Workers save shells", "Workers dump shells"], ["Workers save skins", "Workers dump skins"], ["Workers save hair and wool", "Workers dump hair and wool"], ["Workers save other objects", "Workers dump other objects"]],3:[["Claim used ammunition", "Forbid used ammunition", "Forbid used ammunition during sieges"], ["Claim your dead", "Forbid your dead", "Forbid your dead during sieges"], ["Claim your death items", "Forbid your death items", "Forbid your death items during sieges"], ["Claim other dead", "Forbid other non-hunted dead", "Forbid other non-hunted dead during sieges"], ["Claim other death items", "Forbid other death items", "Forbid other death items during sieges"], ["Allow floor/wall cleaning", "Forbid floor/wall cleaning", "Forbid floor/wall cleaning during sieges"], ["Allow trap cleaning", "Forbid trap cleaning", "Forbid trap cleaning during sieges"], ["Allow trap rearming", "Forbid trap rearming", "Forbid trap rearming during sieges"], ["Claim cages from sprung traps", "Forbid cages from sprung traps", "Forbid cages from sprung traps during sieges"], ["Claim toppled building items", "Forbid toppled building items", "Forbid toppled building items during sieges"]],4:[["Citizenship petitions: reject", "Citizenship petitions: prompt", "Citizenship petitions: accept"], ["Performer petitions: reject", "Performer petitions: prompt", "Performer petitions: accept"], ["Monster slayer petitions: reject", "Monster slayer petitions: prompt", "Monster slayer petitions: accept"], ["Mercenary petitions: reject", "Mercenary petitions: prompt", "Mercenary petitions: accept"], ["Scholar petitions: reject", "Scholar petitions: prompt", "Scholar petitions: accept"], ["Sanctuary petitions: reject", "Sanctuary petitions: prompt", "Sanctuary petitions: accept"]],6:[["Announce no job cancellations", "Announce some job cancellations", "Announce most job cancellations", "Announce all job cancellations"], ["Mining cancelled near new damp stone", "Mining continues through new damp stone"], ["Mining cancelled near new warm stone", "Mining continues through new warm stone"], ["Only farmers harvest", "Everybody harvests"], ["Do not mix similar food in barrels", "Mix similar foods in barrels"], ["Prefer zones for water drinking", "Drink water only from designed zones"], ["Prefer zones for fishing", "Fish only in designated zones"]]}
const CATEGORIES=["Workshops","Hauling","Refuse","Forbidding","Petitions","Chores","Other"]
var state
var colors: Array[Color]=[]
var input_allowed: Callable
var wide_tabs:=false
func configure_standing_orders(source,model) -> void:
	configure(source);scrollbar.hide();state=model
	colors=art.installed_palette(source.assets_root());mouse_filter=Control.MOUSE_FILTER_STOP
	state.changed.connect(queue_redraw)
func layout(view: Vector2) -> void:
	wide_tabs=floori(view.x/8)>=155;frame_rows=maxi(13,floori(view.y/12)-7)
	position=Vector2(32,48+fposmod(view.y,12)*0.5);size=Vector2((floori(view.x/8)-32)*8,frame_rows*12)
	queue_redraw()
func list_top() -> int:return 96 if wide_tabs else 120
func captions() -> Array:return CAPTIONS if state.category==0 else CATEGORY_CAPTIONS[state.category]
func category_rect(index: int) -> Rect2:
	var x:=8
	for previous in index:x+=(CATEGORIES[previous].length()+4)*8
	return Rect2(x,list_top()-36,(CATEGORIES[index].length()+4)*8,24)
func work_details_rect() -> Rect2:return Rect2(8,list_top()-60,128,24)
func stone_use_rect() -> Rect2:return Rect2(376,list_top()-60,104,24)
func kitchen_rect() -> Rect2:return Rect2(288,list_top()-60,88,24)
func visible_ids() -> Array[int]:
	var ids: Array[int]=[]
	if state!=null:
		for row: Dictionary in state.settings:
			if row.visible and int(row.id)<captions().size():ids.append(int(row.id))
	return ids
func ammunition_rect() -> Rect2:return Rect2(16,list_top()+264,400,36)
# Native Workshops drawing4353ec strides41 cells but input433337 strides51, so
# the second column is clicked 10 cells right of its art. DF3D hit-tests the
# drawn rectangles (native bug register).
func setting_rect(index: int) -> Rect2:
	return Rect2(16+(index/8)*328,list_top()+(index%8)*36,400,36) if state.category==0 else Rect2(16,list_top()+index*36,400,36)
# The 50-cell buttons overlap at the 41-cell stride; the later-drawn column is
# on top, so it wins the shared cells.
func setting_at(point: Vector2) -> int:
	var ids:=visible_ids()
	for index in range(ids.size()-1,-1,-1):
		if setting_rect(ids[index] if state.category==0 else index).has_point(point):return ids[index]
	return -1
func allowed() -> bool:return is_visible_in_tree() and (not input_allowed.is_valid() or input_allowed.call())
func _input(event: InputEvent) -> void:
	if not allowed():return
	if (event is InputEventKey and event.pressed and event.keycode==KEY_ESCAPE) or (event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_RIGHT):
		cancelled.emit();get_viewport().set_input_as_handled()
func information_click(point: Vector2,selected: String="Labor") -> bool:
	var caption:=InfoTabs.caption_at(point,wide_tabs)
	if caption.is_empty():return false
	if caption!=selected:information_requested.emit(caption)
	accept_event();return true
func _gui_input(event: InputEvent) -> void:
	if not allowed() or not event is InputEventMouseButton or not event.pressed:return
	accept_event()
	if event.button_index!=MOUSE_BUTTON_LEFT:return
	if information_click(event.position):return
	if work_details_rect().has_point(event.position):work_details_requested.emit();return
	if stone_use_rect().has_point(event.position):stone_use_requested.emit();return
	if kitchen_rect().has_point(event.position):kitchen_requested.emit();return
	if category_rect(5).has_point(event.position):chores_requested.emit();return
	for category in [0,1,2,3,4,6]:
		if category_rect(category).has_point(event.position):state.select_category(category);return
	if state.phase!=state.Phase.Ready:return
	if state.category==6 and ammunition_rect().has_point(event.position):hunter_ammunition_requested.emit();return
	var id:=setting_at(event.position)
	if id>=0:state.set_value(id,(int(state.settings[id].value)+1)%captions()[id].size())
# Keeps a caption inside its row or panel: one glyph per 8-pixel cell.
static func clip_cells(value: String,cells: int) -> String:return value.left(maxi(0,cells))
func text(value: String,point: Vector2,color: int=15) -> void:
	if theme.default_font!=null:theme.default_font.draw_string(get_canvas_item(),point,value,HORIZONTAL_ALIGNMENT_LEFT,-1,12,colors[color])
func tab(value: String,point: Vector2,token: String,selected: bool,enabled:=true,extra_columns:=0) -> float:
	var width:=value.length()+4+extra_columns
	var texture: Texture2D=art.texture(token+("_SELECTED" if selected else ""))
	if texture!=null:
		for y in 2:
			for x in width:
				var sx:=x if x<2 else x-width+5 if x>=width-2 else 2
				draw_texture_rect_region(texture,Rect2(point+Vector2(x*8,y*12),Vector2(8,12)),Rect2(sx*8,y*12,8,12))
	# Native selected tab ink differs by hierarchy; captured114349.
	var ink:=Color8(70,0,44) if token=="SHORT_SUBSUBTAB" else Color8(70,44,0)
	if theme.default_font!=null:theme.default_font.draw_string(get_canvas_item(),point+Vector2(16,18),value,HORIZONTAL_ALIGNMENT_LEFT,-1,12,ink if selected else colors[15 if enabled else 8])
	return width*8
func draw_chrome(category: int) -> void:
	draw_rect(Rect2(Vector2(4,4),size-Vector2(8,8)),Color8(28,28,28));patch("HOVER_RECTANGLE",Vector2i.ZERO,int(size.x/8),frame_rows)
	var groups:=InfoTabs.rows(wide_tabs)
	for index in groups.size():
		var x:=8.0
		for caption in groups[index]:x+=tab(caption,Vector2(x,12+index*24),"SHORT_TAB",caption=="Labor")
	var x:=8.0
	for caption in ["Work Details","Standing orders","Kitchen","Stone use"]:x+=tab(caption,Vector2(x,list_top()-60),"SHORT_SUBTAB",caption=="Standing orders")
	x=8.0
	for caption in CATEGORIES:x+=tab(caption,Vector2(x,list_top()-36),"SHORT_SUBSUBTAB",caption==CATEGORIES[category])
func _draw() -> void:
	if world==null:return
	draw_chrome(state.category)
	var ids:=visible_ids()
	for index in ids.size():
		var id:=ids[index];var rect:=setting_rect(id if state.category==0 else index)
		patch("BUTTON_CATEGORY_RECTANGLE",Vector2i(rect.position/Vector2(8,12)),50,3)
		text(captions()[id][int(state.settings[id].value)],rect.position+Vector2(16,24),15 if state.settings[id].editable else 0)
	if state.category==3:text("Forbidding of death objects occurs at time of death.",Vector2(32,list_top()+420),7)
	if state.category==6:
		var rect:=ammunition_rect()
		patch("HORIZONTAL_OPTION_ACTIVE",Vector2i(rect.position/Vector2(8,12)),50,3)
		text("Set hunter ammunition",rect.position+Vector2(16,24),10)
func _exit_tree() -> void:
	if state!=null and state.changed.is_connected(queue_redraw):state.changed.disconnect(queue_redraw)
