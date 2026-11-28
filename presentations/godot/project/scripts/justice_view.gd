extends "res://scripts/standing_orders_view.gd"
# Staged Justice case/Convict view. Native190710 and230636 establish the
#1200x800 layout; full sorted artwork and other categories remain pending.
signal focus_requested(tile: Vector3i)
const C=preload("res://scripts/management_contract.gd")
const CASE_TABS=["Open cases","Closed cases","Cold cases","Fortress guard","Convicts","Intelligence"]
const NameColor=preload("res://scripts/native_name_color.gd")
const SORT_COLUMNS=[C.JusticeCandidateColumn.Name,C.JusticeCandidateColumn.Category,C.JusticeCandidateColumn.Profession,C.JusticeCandidateColumn.Crime]
var graph_view=preload("res://scripts/justice_graph_view.gd").new()
var witness_scroll
var candidate_scroll
var search
var picture=preload("res://scripts/native_unit_picture_frame.gd").new()
var portraits: Dictionary={}
var ticks_override: int=-1
var hover_help
var pointer_known:=false
var pointer_position:=Vector2.ZERO
func intelligence_capacity() -> int:return maxi(0,int((size.y-list_top()-48)/(36 if state.intelligence.selected<0 else 12)))
func intelligence_rect(index: int) -> Rect2:return Rect2(16,list_top()+24+index*36,size.x-32,36)
func guard_open() -> bool:return state.tab==3
func roster_open() -> bool:return state.tab in [3,4]
func roster():return state.guard if guard_open() else state.convicts
func guard_capacity() -> int:return maxi(0,int((size.y-list_top()-(144 if guard_open() else 120))/36))
func guard_rect(index: int) -> Rect2:return Rect2(16,list_top()+(48 if guard_open() else 24)+index*36,size.x-56 if guard_open() else maxi(336,detail_x()-40),36)
func guard_sort_rect(index: int) -> Rect2:return Rect2([56,136,208,368][index],list_top()+(24 if guard_open() else 0),[10,9,10,4][index]*8,12)
func guard_allowed() -> bool:return allowed() and roster().phase in [roster().Phase.Ready,roster().Phase.DetailReading]
func picker_open() -> bool:return state.candidates.phase not in [state.candidates.Phase.Closed,state.candidates.Phase.Unavailable]
func picker_capacity() -> int:return maxi(0,int((size.y-list_top()-120)/36))
func picker_rect(index: int) -> Rect2:return Rect2(detail_x(),list_top()+24+index*36,size.x-detail_x()-40,36)
func interrogate_rect() -> Rect2:return Rect2(detail_x(),list_top()+summary_height(),104,36)
func convict_rect() -> Rect2:return Rect2(detail_x()+104,list_top()+summary_height(),72,36)
func sort_rect(index: int) -> Rect2:return Rect2(detail_x()+[5,15,24,35][index]*8,list_top(),[10,9,10,4][index]*8,12)
func picker_allowed() -> bool:return allowed() and state.candidates.phase==state.candidates.Phase.Ready
func configure_justice(source,model,help=null) -> void:
	hover_help=help;mouse_exited.connect(_leave_hover)
	visibility_changed.connect(func():if not is_visible_in_tree():_leave_hover())
	graph_view.configure(self)
	configure_standing_orders(source,model)
	scrollbar.input_allowed=allowed;scrollbar.wheel_enabled=false
	scrollbar.row_changed.connect(func(value):
		if state.tab==5:
			if state.intelligence.mode>0:graph_view.seek(value)
			else:state.intelligence.seek(value,intelligence_capacity())
		else:state.seek(value,capacity()))
	witness_scroll=preload("res://scripts/area_location_scrollbar.gd").new();add_child(witness_scroll);witness_scroll.configure(source)
	witness_scroll.use_classic_art=true
	witness_scroll.input_allowed=allowed;witness_scroll.wheel_enabled=false
	witness_scroll.row_changed.connect(func(value):state.seek_witness(value,witness_capacity()))
	candidate_scroll=preload("res://scripts/area_location_scrollbar.gd").new();add_child(candidate_scroll);candidate_scroll.configure(source)
	candidate_scroll.use_classic_art=true
	candidate_scroll.input_allowed=func():return guard_allowed() if roster_open() else picker_allowed();candidate_scroll.wheel_enabled=false
	candidate_scroll.row_changed.connect(func(value):
		if roster_open():roster().seek(value,guard_capacity())
		else:state.candidates.seek(value,picker_capacity()))
	picture.configure(source)
	var inset:=StyleBoxTexture.new();inset.texture=art.texture("BUTTON_FILTER")
	inset.set_texture_margin(SIDE_LEFT,8);inset.set_texture_margin(SIDE_RIGHT,32)
	for side in [SIDE_TOP,SIDE_BOTTOM]:inset.set_texture_margin(side,12)
	search=preload("res://scripts/area_owner_filter.gd").new();add_child(search);search.theme=theme;search.configure(inset,colors)
	search.edited.connect(func(value):
		if roster_open():roster().search(value.get_string_from_utf8())
		else:state.candidates.search(value.get_string_from_utf8()))
	visibility_changed.connect(func():
		if not is_visible_in_tree() and search.is_inside_tree():search.release_focus())
	state.changed.connect(refresh);refresh()
func information_rows() -> Array:
	var groups:=InfoTabs.rows(wide_tabs)
	if not wide_tabs:groups.reverse()
	return groups
func list_top() -> int:
	var bottom:=0
	for index in 6:bottom=maxi(bottom,int(tab_rect(index).position.y)+36)
	return bottom
func detail_x() -> int:return int(size.x/16)*8+8
func capacity() -> int:return maxi(0,int((size.y-list_top()-24)/36))
func detail_lines(value: String) -> PackedStringArray:
	var lines: PackedStringArray=[];var columns:=maxi(1,int((size.x-detail_x()-32)/8));var offset:=0
	while value.length()-offset>columns:
		var split:=value.substr(offset,columns).rfind(" ")
		if split<=0:split=columns
		lines.append(value.substr(offset,split));offset+=split
		while offset<value.length() and value.unicode_at(offset)==32:offset+=1
	if offset<value.length():lines.append(value.substr(offset))
	return lines
func summary_height() -> int:
	return (detail_lines(state.detail.get("injured_party","")).size()+detail_lines(state.detail.get("status","")).size())*12
func witness_top() -> int:return list_top()+summary_height()+48
func witness_capacity() -> int:return maxi(0,int((size.y-witness_top()-24)/60))
func visible_first() -> int:return mini(state.first,maxi(0,state.rows.size()-capacity()))
# Native witness captions keep their full length as a minimum width and run
# past the panel; DF3D clips them at its right edge (native bug register).
func witness_cells() -> int:return maxi(0,int((size.x-detail_x()-32)/8))
func witness_first() -> int:return mini(state.witness_first,maxi(0,state.detail.get("witnesses",[]).size()-witness_capacity()))
func tab_rect(index: int) -> Rect2:
	var x:=8;var base:=36 if wide_tabs else 60;var y:=base;var result:=Rect2();var selected_y:=base
	for current in 6:
		var width: int=(CASE_TABS[current].length()+4)*8
		if x+width>size.x-8:x=8;y+=24
		if current==index:result=Rect2(x,y,width,24)
		if state!=null and current==state.tab:selected_y=y
		x+=width
	# Native rotates wrapped rows so the selected tab's row is nearest content.
	result.position.y=base+posmod(int(result.position.y-selected_y-24),y-base+24)
	return result
func case_rect(index: int) -> Rect2:
	return Rect2(16,list_top()+index*36,detail_x()-40-(16 if state.rows.size()>capacity() else 0),36)
func layout(view: Vector2) -> void:
	super.layout(view)
	if state!=null:
		state.intelligence.resize_columns(int((size.x-48)/8));refresh()
func refresh() -> void:
	scrollbar.position=Vector2(detail_x()-40,list_top());scrollbar.size=Vector2(16,capacity()*36)
	scrollbar.page=capacity();scrollbar.set_rows(state.rows.size(),visible_first())
	witness_scroll.position=Vector2(size.x-32,witness_top());witness_scroll.size=Vector2(16,maxi(0,int((size.y-witness_top()-24)/12))*12)
	witness_scroll.page=witness_capacity();witness_scroll.set_rows(state.detail.get("witnesses",[]).size(),witness_first())
	if picker_open():witness_scroll.hide()
	candidate_scroll.position=Vector2(size.x-32,list_top()+24);candidate_scroll.size=Vector2(16,maxi(36,size.y-list_top()-108))
	candidate_scroll.page=picker_capacity();candidate_scroll.set_rows(state.candidates.rows.size(),state.candidates.first)
	if not picker_open():candidate_scroll.hide()
	search.position=Vector2(detail_x()+16,size.y-60);search.size=Vector2(312,36);search.visible=picker_open() or roster_open()
	search.editable=allowed() and state.candidates.phase in [state.candidates.Phase.Ready,state.candidates.Phase.Reading,state.candidates.Phase.Rejected]
	search.set_bytes(state.candidates.query.to_utf8_buffer())
	if roster_open():
		scrollbar.hide();witness_scroll.hide()
		candidate_scroll.position=Vector2(size.x-32 if guard_open() else detail_x()-16,list_top()+(48 if guard_open() else 24));candidate_scroll.size=Vector2(16,maxi(36,size.y-list_top()-(132 if guard_open() else 108)))
		candidate_scroll.page=guard_capacity();candidate_scroll.set_rows(roster().rows.size(),roster().first)
		search.position.x=32;search.visible=true
		search.editable=allowed() and roster().phase in [roster().Phase.Ready,roster().Phase.Reading,roster().Phase.Rejected,roster().Phase.DetailReading]
		search.set_bytes(roster().query.to_utf8_buffer())
	if state.tab==5:
		scrollbar.position=Vector2(size.x-32,list_top()+24);scrollbar.size=Vector2(16,intelligence_capacity()*(36 if state.intelligence.selected<0 else 12));scrollbar.page=intelligence_capacity();scrollbar.set_rows(state.intelligence.rows.size() if state.intelligence.selected<0 else state.intelligence.lines.size(),state.intelligence.first)
		if state.intelligence.mode>0:
			scrollbar.size.y=graph_view.capacity()*12;scrollbar.page=graph_view.capacity();scrollbar.set_rows(graph_view.total(),state.intelligence.graph_scroll)
	if not search.visible:search.release_focus()
	var retained: Dictionary={}
	var roster_state=roster() if roster_open() else state.candidates
	var count:=guard_capacity() if roster_open() else picker_capacity()
	for index in range(roster_state.first,mini(roster_state.rows.size(),roster_state.first+count)):
		var row: Dictionary=roster_state.rows[index]
		if not row.has("sheet_icon"):continue
		var id: int=row.unit_id;var recipe: Dictionary=row.sheet_icon;var previous: Dictionary=portraits.get(id,{})
		retained[id]=previous if previous.get("recipe",{})==recipe else {"recipe":recipe.duplicate(true),"texture":world.candidate_icon(recipe)}
	portraits=retained;queue_redraw()
func _process(_delta: float) -> void:
	update_hover()
	if ticks_override<0 and is_visible_in_tree() and state!=null and picker_open():
		for index in range(state.candidates.first,mini(state.candidates.rows.size(),state.candidates.first+picker_capacity())):
			if state.candidates.rows[index].display.name_color.effect!=0:queue_redraw();break
	if ticks_override<0 and is_visible_in_tree() and state!=null and roster_open():
		for index in range(roster().first,mini(roster().rows.size(),roster().first+guard_capacity())):
			if roster().rows[index].name_color.effect!=0:queue_redraw();break
func _input(event: InputEvent) -> void:
	if event is InputEventMouseMotion:
		pointer_known=true;pointer_position=get_global_transform_with_canvas().affine_inverse()*event.position
		update_hover()
	if allowed() and state!=null and state.tab<3 and not picker_open() and state.phase in [state.Phase.Ready,state.Phase.DetailReading] and event is InputEventKey and event.pressed and not event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed:
		var up: bool=event.keycode in [KEY_UP,KEY_8,KEY_KP_8]
		var down: bool=event.keycode in [KEY_DOWN,KEY_2,KEY_KP_2]
		var page_up: bool=event.keycode in [KEY_PAGEUP,KEY_9,KEY_KP_9]
		var page_down: bool=event.keycode in [KEY_PAGEDOWN,KEY_3,KEY_KP_3]
		if up or down or page_up or page_down:
			state.move_case((-1 if up or page_up else 1)*(capacity() if page_up or page_down else 1),capacity())
			get_viewport().set_input_as_handled();return
	if allowed() and state!=null and (picker_open() or roster_open()) and search.visible and search.editable and event is InputEventKey and event.pressed and not event.echo and event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed and event.keycode==KEY_F:
		search.grab_focus();get_viewport().set_input_as_handled();return
	# The Name header's tooltip advertises Ctrl+n; native UNITLIST_SORT_NAME does
	# nothing. DF3D activates the header as a plain click does (native bug register).
	if allowed() and state!=null and (picker_open() or roster_open()) and event is InputEventKey and event.pressed and not event.echo and event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed and event.keycode==KEY_N:
		var sorted=roster() if roster_open() else state.candidates
		sorted.select_sort(C.JusticeCandidateColumn.Name);get_viewport().set_input_as_handled();return
	if allowed() and state!=null and picker_open() and event is InputEventKey and event.pressed and not event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed and event.keycode==KEY_LEFT:
		state.close_candidates();get_viewport().set_input_as_handled();return
	if state!=null and picker_allowed() and event is InputEventKey and event.pressed and not event.echo and not event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed and event.keycode in [KEY_ENTER,KEY_KP_ENTER]:
		if state.candidates.interrogate:state.candidates.toggle_interrogation(state.candidates.cursor_id)
		else:state.candidates.convict(state.candidates.cursor_id)
		get_viewport().set_input_as_handled();return
	if state!=null and roster_open() and guard_allowed() and event is InputEventKey and event.pressed and event.keycode in [KEY_ENTER,KEY_KP_ENTER]:
		# Native roster SELECT leaves selection, detail and filter focus intact.
		get_viewport().set_input_as_handled();return
	if state!=null and (guard_allowed() if roster_open() else picker_allowed()) and event is InputEventKey and event.pressed and not event.ctrl_pressed and not event.shift_pressed and not event.alt_pressed and not event.meta_pressed and event.keycode in [KEY_UP,KEY_DOWN,KEY_PAGEUP,KEY_PAGEDOWN]:
		var page_size:=guard_capacity() if roster_open() else picker_capacity()
		var step:=(-1 if event.keycode in [KEY_UP,KEY_PAGEUP] else 1)*(page_size if event.keycode in [KEY_PAGEUP,KEY_PAGEDOWN] else 1)
		var model=roster() if roster_open() else state.candidates
		model.move_cursor(step,page_size);get_viewport().set_input_as_handled();return
	if allowed() and state!=null and (picker_open() or roster_open()) and event is InputEventKey and event.pressed and event.keycode!=KEY_ESCAPE and search.has_focus():
		search.feed_key(event);get_viewport().set_input_as_handled();return
	if allowed() and state!=null and event is InputEventMouseButton and event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
		var point: Vector2=get_global_transform_with_canvas().affine_inverse()*event.position
		var region:=Rect2(Vector2(0,list_top()),size-Vector2(0,list_top()))
		if state.tab==5:region=graph_view.viewport_rect() if state.intelligence.mode>0 else Rect2(16,list_top()+24,size.x-32,intelligence_capacity()*(36 if state.intelligence.selected<0 else 12))
		if region.has_point(point):
			var step: int=-1 if event.button_index==MOUSE_BUTTON_WHEEL_UP else 1
			if state.tab==5:
				if event.shift_pressed:step*=graph_view.capacity() if state.intelligence.mode>0 else intelligence_capacity()
				if state.intelligence.mode>0:graph_view.seek(state.intelligence.graph_scroll+step)
				else:state.intelligence.seek(state.intelligence.first+step,intelligence_capacity())
			elif roster_open():roster().seek(roster().first+step,guard_capacity())
			elif point.x<detail_x():state.seek(visible_first()+step,capacity())
			elif picker_open():state.candidates.seek(state.candidates.first+step,picker_capacity())
			else:state.seek_witness(witness_first()+step,witness_capacity())
			get_viewport().set_input_as_handled();return
	super._input(event)
func _gui_input(event: InputEvent) -> void:
	if not allowed() or not event is InputEventMouseButton or not event.pressed:return
	accept_event()
	if event.button_index!=MOUSE_BUTTON_LEFT:return
	var roster_sort:=false
	if roster_open():
		for index in (4 if guard_open() else 3):
			if guard_sort_rect(index).has_point(event.position):roster_sort=true;break
	if not roster_sort:search.release_focus()
	var groups:=information_rows()
	for row in groups.size():
		var x:=8
		for caption in groups[row]:
			var width: int=(caption.length()+4)*8
			if Rect2(x,12+row*24,width,24).has_point(event.position):
				if caption!="Justice":information_requested.emit(caption)
				return
			x+=width
	for index in 6:
		if tab_rect(index).has_point(event.position):state.select_tab(index);return
	if state.phase not in [state.Phase.Ready,state.Phase.DetailReading]:return
	if state.tab==5:
		for index in 4:
			if intelligence_tab_rect(index).has_point(event.position):state.intelligence.select_mode(index);return
		if state.intelligence.mode>0:graph_view.click(event.position);return
		if state.intelligence.selected<0:
			for index in mini(intelligence_capacity(),state.intelligence.rows.size()-state.intelligence.first):
				if intelligence_rect(index).has_point(event.position):state.intelligence.select_report(state.intelligence.rows[state.intelligence.first+index].index);return
		return
	if roster_open():
		for index in (4 if guard_open() else 3):
			if guard_sort_rect(index).has_point(event.position):roster().select_sort(SORT_COLUMNS[index],event.shift_pressed,event.ctrl_pressed);return
		if not guard_allowed():return
		for index in mini(guard_capacity(),roster().rows.size()-roster().first):
			var row: Dictionary=roster().rows[roster().first+index];var rect:=guard_rect(index)
			if Rect2(rect.position+Vector2(288,0),Vector2(24,36)).has_point(event.position) and row.has("position"):focus_requested.emit(row.position);return
			if Rect2(rect.position+Vector2(320,0),Vector2(24,36)).has_point(event.position):roster().inspect(row.unit_id);return
			if not guard_open() and rect.has_point(event.position):state.convicts.select_unit(row.unit_id);return
		return
	if picker_open():
		for index in 4:
			if sort_rect(index).has_point(event.position):state.candidates.select_sort(SORT_COLUMNS[index],event.shift_pressed,event.ctrl_pressed);return
	for index in mini(capacity(),state.rows.size()-visible_first()):
		if case_rect(index).has_point(event.position):state.select_case(state.rows[visible_first()+index].crime_id);return
	if picker_open():
		for index in mini(picker_capacity(),state.candidates.rows.size()-state.candidates.first):
			if picker_rect(index).has_point(event.position):
				var id: int=state.candidates.rows[state.candidates.first+index].unit_id
				if state.candidates.interrogate:state.candidates.toggle_interrogation(id)
				else:state.candidates.convict(id)
				return
	elif state.tab!=1 and not state.detail.is_empty():
		if convict_rect().has_point(event.position):state.open_candidates()
		elif interrogate_rect().has_point(event.position):state.open_candidates(true)
func intelligence_tab_rect(index: int) -> Rect2:
	var x:=8
	var captions=["Interrogations","Actors","Organizations","Plots"]
	for previous in index:x+=(captions[previous].length()+4+(1 if previous==2 else 0))*8
	return Rect2(x,list_top()-12,(captions[index].length()+4+(1 if index==2 else 0))*8,24)
func draw_intelligence() -> void:
	var model=state.intelligence;var x:=8.0
	if model.empty():
		# Native476c10..476d32, literal strings163f158/163f110.
		text("There is no intelligence information yet.",Vector2(16,list_top()+12),7)
		text("If a crime involves a conspiracy, an interrogation may reveal the plot.",Vector2(16,list_top()+36),7)
		return
	var captions=["Interrogations","Actors","Organizations","Plots"]
	for index in 4:
		var enabled: bool=model.phase==model.Phase.Ready and not model.rows.is_empty() if index==0 else model.graph.phase==model.graph.Phase.Ready and not model.graph.graph[["actors","organizations","plots"][index-1]].is_empty()
		x+=tab(captions[index],Vector2(x,list_top()-12),"SHORT_SUBSUBTAB",model.mode==index and enabled,enabled,1 if index==2 else 0)
	if model.mode>0:graph_view.draw();return
	if model.phase!=model.Phase.Ready:return
	if model.selected<0:
		for index in mini(intelligence_capacity(),model.rows.size()-model.first):
			var row: Dictionary=model.rows[model.first+index];var rect:=intelligence_rect(index)
			patch("BUTTON_RECTANGLE",Vector2i(rect.position/Vector2(8,12)),int(rect.size.x/8),3)
			var width:=int((rect.size.x-24)/8)
			var title: String=row.title
			if title.length()>=width:title=title.left(width-3)+"..."
			var officer: String=row.officer
			if officer.length()>=width-1:officer=officer.left(width-4)+"..."
			text(title,rect.position+Vector2(16,24));text(officer,rect.position+Vector2(24,36),9)
	else:
		for index in mini(intelligence_capacity(),model.lines.size()-model.first):text(model.lines[model.first+index],Vector2(16,list_top()+36+index*12))
func draw_guard() -> void:
	if guard_open():text(roster().caption,Vector2(16,list_top()+12),roster().color)
	for index in (4 if guard_open() else 3):
		var rect:=guard_sort_rect(index);var x:=rect.position.x;var y:=rect.position.y;var width:=int(rect.size.x/8)
		var suffix: String="ACTIVE" if roster().priorities.has(SORT_COLUMNS[index]) else "INACTIVE"
		var direction: String="ASCENDING" if roster().directions[SORT_COLUMNS[index]] else "DESCENDING"
		for cell in 4:
			var arrow:=strip("SORT_"+direction+"_"+suffix,cell)
			if arrow!=null:draw_texture_rect(arrow,Rect2(x+cell*8,y,8,12),false)
		if index==3:continue
		for cell in width-4:
			var background:=strip("SORT_TEXT_"+suffix,0 if cell==0 else 2 if cell==width-5 else 1)
			if background!=null:draw_texture_rect(background,Rect2(x+32+cell*8,y,8,12),false)
		if theme.default_font!=null:theme.default_font.draw_string(get_canvas_item(),Vector2(x+40,y+12),["Name","Cat","Prof"][index],HORIZONTAL_ALIGNMENT_LEFT,-1,12,colors[0] if suffix=="ACTIVE" else Color8(160,160,160))
	for index in mini(guard_capacity(),roster().rows.size()-roster().first):
		var row: Dictionary=roster().rows[roster().first+index];var rect:=guard_rect(index)
		var selected: bool=row.unit_id==roster().cursor_id
		patch("BUTTON_RECTANGLE_SELECTED" if selected else "BUTTON_RECTANGLE",Vector2i(rect.position/Vector2(8,12)),int(rect.size.x/8),3)
		patch("",Vector2i(rect.position/Vector2(8,12)),5,3,picture.texture(selected))
		var portrait: Texture2D=portraits.get(row.unit_id,{}).get("texture")
		if portrait!=null:draw_texture_rect(portrait,Rect2(rect.position+Vector2(2,2),Vector2(32,32)),false)
		var ink:=NameColor.choose(row.name_color,ticks_override if ticks_override>=0 else Time.get_ticks_msec(),0 if ticks_override>=0 else randi_range(0,1))
		if not ink.is_empty():
			text(row.first_line,rect.position+Vector2(40,24),int(ink[0])+8*int(ink[2]))
			text(row.second_line,rect.position+Vector2(40,36),int(ink[0])+8*int(ink[2]))
		for control in [["STOCKS_RECENTER",288],["STOCKS_VIEW_ITEM",320]]:
			if control[1]==288 and not row.has("position"):continue
			var icon: Texture2D=art.texture(control[0])
			if icon!=null:draw_texture_rect(icon,Rect2(rect.position+Vector2(control[1],0),Vector2(24,36)),false)
func draw_convict_detail() -> void:
	var detail: Dictionary=state.convicts.detail
	if detail.is_empty():return
	var x:=detail_x()+8;var y:=list_top()+12
	for line in detail.sentence:text(line,Vector2(x,y));y+=12
	y+=12
	if detail.has("officer"):text(detail.officer,Vector2(x,y),9);y+=24
	for crime in detail.crimes:
		for field in ["caption","injured_party"]:
			if not crime.has(field) or crime[field].is_empty():continue
			var indent:=16 if field=="injured_party" else 0
			var lines:=preload("res://scripts/reports_view.gd").wrap_report(crime[field],maxi(1,int((size.x-32-x-indent)/8)))
			for line in lines:
				if y<=size.y-24:
					# Native text cells cover row artwork where columns overlap.
					draw_rect(Rect2(x+indent,y-12,line.length()*8,12),Color8(28,28,28))
					text(line,Vector2(x+indent,y),7 if indent else 15)
				y+=12
func draw_picker() -> void:
	for index in 4:
		var x: int=detail_x()+[5,15,24,35][index]*8;var width: int=[10,9,10,4][index]
		var suffix: String="ACTIVE" if state.candidates.priorities.has(SORT_COLUMNS[index]) else "INACTIVE"
		var direction: String="ASCENDING" if state.candidates.directions[SORT_COLUMNS[index]] else "DESCENDING"
		for cell in 4:
			var arrow:=strip("SORT_"+direction+"_"+suffix,cell)
			if arrow!=null:draw_texture_rect(arrow,Rect2(x+cell*8,list_top(),8,12),false)
		if index==3:continue
		for cell in width-4:
			var background:=strip("SORT_TEXT_"+suffix,0 if cell==0 else 2 if cell==width-5 else 1)
			if background!=null:draw_texture_rect(background,Rect2(x+32+cell*8,list_top(),8,12),false)
		if theme.default_font!=null:theme.default_font.draw_string(get_canvas_item(),Vector2(x+40,list_top()+12),["Name","Cat","Prof"][index],HORIZONTAL_ALIGNMENT_LEFT,-1,12,colors[0] if suffix=="ACTIVE" else Color8(160,160,160))
	for index in mini(picker_capacity(),state.candidates.rows.size()-state.candidates.first):
		var row: Dictionary=state.candidates.rows[state.candidates.first+index];var rect:=picker_rect(index)
		var selected: bool=row.unit_id==state.candidates.cursor_id
		patch("BUTTON_RECTANGLE_SELECTED" if selected else "BUTTON_RECTANGLE",Vector2i(rect.position/Vector2(8,12)),int(rect.size.x/8),3)
		patch("",Vector2i(rect.position/Vector2(8,12)),5,3,picture.texture(selected,state.candidates.interrogate and row.interrogation_pending))
		var portrait: Texture2D=portraits.get(row.unit_id,{}).get("texture")
		if portrait!=null:draw_texture_rect(portrait,Rect2(rect.position+Vector2(2,2),Vector2(32,32)),false)
		var d: Dictionary=row.display
		var ink:=NameColor.choose(d.name_color,ticks_override if ticks_override>=0 else Time.get_ticks_msec(),0 if ticks_override>=0 else randi_range(0,1))
		if not ink.is_empty():text(d.name,rect.position+Vector2(40,24),int(ink[0])+8*int(ink[2]))
		var witness_x:=320 if state.candidates.interrogate else 280
		text(d.witness_label,rect.position+Vector2(witness_x,12),d.witness_color)
		text(d.deceased,rect.position+Vector2(witness_x,24),13)
		if state.candidates.interrogate:
			var checkbox: Texture2D=art.texture("LABOR_WORKER_ASSIGNED" if row.interrogation_pending else "LABOR_WORKER_UNASSIGNED")
			if checkbox!=null:draw_texture_rect(checkbox,Rect2(rect.position+Vector2(280,0),Vector2(32,36)),false)
			if row.interrogation_pending:text("Interview Scheduled",rect.position+Vector2(40,36),14)
func _draw() -> void:
	if world==null or state==null:return
	draw_rect(Rect2(Vector2(4,4),size-Vector2(8,8)),Color8(28,28,28));patch("HOVER_RECTANGLE",Vector2i.ZERO,int(size.x/8),frame_rows)
	var groups:=information_rows()
	for index in groups.size():
		var x:=8.0
		for caption in groups[index]:x+=tab(caption,Vector2(x,12+index*24),"SHORT_TAB",caption=="Justice")
	for index in 6:tab(CASE_TABS[index],tab_rect(index).position,"SHORT_SUBTAB",index==state.tab)
	if state.tab==5:draw_intelligence();return
	if roster_open():
		draw_guard()
		if not guard_open():draw_convict_detail()
		return
	for index in mini(capacity(),state.rows.size()-visible_first()):
		var row: Dictionary=state.rows[visible_first()+index];var rect:=case_rect(index)
		patch("BUTTON_CATEGORY_RECTANGLE_SELECTED" if row.crime_id==state.selected_id else "BUTTON_CATEGORY_RECTANGLE",Vector2i(rect.position/Vector2(8,12)),int(rect.size.x/8),3)
		text(row.caption,rect.position+Vector2(16,24))
	if picker_open():draw_picker();return
	if state.detail.is_empty():return
	var d: Dictionary=state.detail;var x:=detail_x();var top:=list_top()
	var y:=top
	for line in detail_lines(d.get("injured_party","")):y+=12;text(line,Vector2(x,y),7)
	for line in detail_lines(d.status):y+=12;text(line,Vector2(x,y),11 if d.resolution==C.JusticeCaseResolution.Unsolved else 13)
	if state.tab!=1:
		patch("HORIZONTAL_OPTION_ACTIVE",Vector2i(x/8,y/12),13,3)
		patch("HORIZONTAL_OPTION_ACTIVE",Vector2i((x+104)/8,y/12),9,3)
		text("Interrogate",Vector2(x+8,y+24));text("Convict",Vector2(x+112,y+24))
	var witnesses: Array=d.witnesses
	if witnesses.is_empty() and state.tab!=1:text("No witnesses.",Vector2(x,witness_top()+12),13)
	for index in mini(witness_capacity(),witnesses.size()-witness_first()):
		var row: Dictionary=witnesses[witness_first()+index];var row_y:=witness_top()+index*60
		var cells:=witness_cells()
		text(clip_cells(row.witness,cells),Vector2(x,row_y+12));text(clip_cells(row.description,cells),Vector2(x,row_y+24),14)
		text(clip_cells(row.date,cells),Vector2(x,row_y+36),7);text(clip_cells(row.reported,cells),Vector2(x,row_y+48),7)
func hover_target(point: Vector2) -> String:
	if state==null:return ""
	if picker_open() and picker_allowed():
		if search.get_rect().has_point(point):return "filter"
		for index in 3:
			if sort_rect(index).has_point(point):return ["name","category","profession"][index]
		return ""
	if not roster_open() or not guard_allowed():return ""
	if search.get_rect().has_point(point):return "filter"
	for index in 3:
		if guard_sort_rect(index).has_point(point):return ["name","category","profession"][index]
	for index in mini(guard_capacity(),roster().rows.size()-roster().first):
		var row: Dictionary=roster().rows[roster().first+index];var rect:=guard_rect(index)
		if row.has("position") and Rect2(rect.position+Vector2(288,0),Vector2(24,36)).has_point(point):return "recenter"
		if Rect2(rect.position+Vector2(320,0),Vector2(24,36)).has_point(point):return "details"
	return ""
func update_hover() -> void:
	if not is_instance_valid(hover_help):return
	var target:=hover_target(pointer_position) if pointer_known and allowed() else ""
	if target=="filter":hover_help.enter_owner_filter(get_instance_id());return
	if target in ["name","category","profession"]:hover_help.enter_work_detail_widget(get_instance_id(),target);return
	if hover_help.widget_owner==get_instance_id():hover_help.leave(get_instance_id())
	if target in ["recenter","details"]:hover_help.enter_residents(get_instance_id(),target)
	else:hover_help.leave(get_instance_id())
func _leave_hover() -> void:
	pointer_known=false
	if is_instance_valid(hover_help):hover_help.leave(get_instance_id())
func _exit_tree() -> void:
	_leave_hover()
	if state!=null and state.changed.is_connected(refresh):state.changed.disconnect(refresh)
	super._exit_tree()
