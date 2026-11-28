extends SceneTree
const C = preload("res://scripts/management_contract.gd")
const Data = preload("res://scripts/area_menu_data.gd")
var failures := 0

func check(value: bool, message: String) -> void:
	if not value:
		failures += 1
		push_error(message)

func values(rows: Array, key: String) -> Array:
	var result: Array = []
	for row in rows:
		# JSON numbers are floats; IDs/bits are integral semantic values.
		result.append(int(row[key]) if key in ["bit", "preset", "id"] else row[key])
	return result

func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	root.size = Vector2i(1200,800)
	var data := Data.read()
	check(values(data.categories, "key") == ["ammo","animals","armor","bars_blocks","cloth","coins","finished_goods","food","furniture","gems","leather","corpses","refuse","sheet","stone","weapons","wood"], "native category display order")
	check(values(data.categories, "bit") == [6,0,15,8,12,7,10,1,2,9,11,3,4,16,5,14,13], "display order maps to wire bits")
	check(values(data.presets, "preset") == [1,8,2,17,10,14,9,5,12,3,4,11,13,6,18,7,16,15,19,0], "native preset grid maps to semantic preset IDs; Custom is local")
	check(values(data.presets, "label") == ["All","Ammo","Animals","Armor","Bars and Blocks","Cloth","Coins","Corpses","Finished Goods","Food","Furniture","Gem","Leather","Refuse","Sheets","Stone","Weapons","Wood","None","Custom"], "native preset captions and column-major order")
	check(values(data.zones, "name") == ["MeetingHall","Bedroom","DiningHall","Pen","Pond","WaterSource","Dungeon","FishingArea","SandCollection","Office","Dormitory","Barracks","ArcheryRange","Dump","AnimalTraining","Tomb","PlantGathering","ClayCollection"], "native zone grid order")
	var observed := Data.observed_zones(data, [{"id":97,"name":"Office","label":"Office"},{"id":0,"name":"Bedroom"},{"id":3,"name":"UnknownFutureZone"}])
	check(values(observed, "id") == [0,97] and values(observed, "label") == ["Bedroom","Office"], "catalog IDs are observed, including zero; unknown routes remain hidden")
	check(Data.observed_zones(data, []).is_empty(), "no fabricated zone IDs before catalog")
	check(Data.category_labels_by_bit(data)[13] == "Wood", "legacy controls retain wire category identity")
	var assets := Df3dWorld.new(); root.add_child(assets)
	check(assets.load_assets(OS.get_environment("DF3D_DF_PATH")), "installed assets available")
	for group in ["categories","presets","zones","paint_tools","stockpile_controls"]:
		for row in data[group]:
			check(str(row.evidence).begins_with("build/evidence/native/"), "menu entry retains evidence reference")
			check(assets.ui_texture(str(row.icon)) != null, "installed icon resolves: " + str(row.icon))
	var view := preload("res://scripts/area_stockpile_view.gd").new()
	root.add_child(view); view.configure(assets)
	check(view.controls.rename.get_node("Icon").texture != null, "native feather artwork resolves")
	view.display({"name":"Wood Stockpile #39","categories":8192,"links_only":true}, true)
	check(view.preset_buttons.size() == 20 and view.preset_buttons[10].position == Vector2(112,36), "second native preset column begins with Furniture")
	check(view.preset_buttons[19].position == Vector2(112,360), "Custom occupies last row of second column")
	check(not view.warning.visible and view.heading.text == "Wood Stockpile #39", "native name and nonempty flag state rendered")
	check(view.preset_buttons[17].get_node("Caption").get_theme_color("font_color") == Color("00ff00"), "observed Wood category highlighted")
	view.display({"name":"Stockpile #39","categories":0}, false)
	check(view.warning.visible and view.preset_buttons[0].disabled and view.controls.remove.disabled, "empty warning and busy gating")
	view.free()
	var zones := preload("res://scripts/area_zone_menu_view.gd").new()
	root.add_child(zones); zones.configure(assets)
	var chosen: Array = []; zones.type_selected.connect(func(id): chosen.append(id))
	zones.display(observed,true)
	check(zones.buttons.Office.position == Vector2(158,214), "partial catalog preserves native Office slot")
	check(not zones.buttons.MeetingHall.visible, "unobserved zone type stays hidden")
	zones.buttons.Bedroom.pressed.emit()
	check(chosen == [0], "zone menu forwards observed zero ID")
	zones.display(observed,false); zones.buttons.Office.pressed.emit()
	check(chosen == [0], "busy zone menu cannot submit a selection")
	for overlap in [1,0,-1,1]:
		zones.display(observed,true,{"zone_type":0,"zone_label":"Bedroom","overlapping":overlap})
		check(zones.overlap_label.visible == (overlap == 1),"caption uses observed collision, including legacy unknown")
		check(zones.type_label.has_theme_color_override("font_color") == (overlap == 1),"type color clears on changed observation")
		if overlap == 1:
			check(zones.overlap_label.text == "Overlapping" and zones.type_label.get_theme_color("font_color") == Color.RED,"native overlap text and type color")
			check(zones.overlap_label.position == Vector2(46,46) and zones.overlap_label.size == Vector2(168,12),"native overlap row geometry: "+str(zones.overlap_label.position)+" "+str(zones.overlap_label.size))
	zones.display(observed,true,{"zone_type":97,"zone_label":"Office"})
	check(not zones.overlap_label.visible and not zones.type_label.has_theme_color_override("font_color"),"selection without observation clears overlap heading")
	zones.display(observed,true)
	check(not zones.overlap_label.visible and not zones.selected_panel.visible,"empty selection clears heading")
	var pond_changes: Array=[]
	zones.setting_requested.connect(func(key,value):pond_changes.append([key,value]))
	for mode in [1,2]:
		zones.display([{"id":86,"name":"Pond","icon":"ZONE_POND"}],true,{"zone_type":86,"zone_settings":{"pond_mode":mode}})
		for index in [0,1]:zones.setting_buttons[index].pressed.emit()
	check(pond_changes==[["pond_mode",2],["pond_mode",2],["pond_mode",1],["pond_mode",1]],"Both native Pit/Pond icons toggle current mode")
	for owner in [-1,5813]:
		zones.display([{"id":97,"name":"Tomb","icon":"ZONE_TOMB"}],true,{"zone_type":97,"owner_id":owner,"zone_settings":{"tomb_citizens":1,"tomb_pets":0}})
		for index in [2,3]:
			check(zones.setting_buttons[index].visible==(owner==-1) and zones.setting_buttons[index].disabled==(owner!=-1),"Assigned Tomb hides and disables burial permissions")
	for allowed in [true,false,true]:
		zones.display([{"id":97,"name":"Tomb","icon":"ZONE_TOMB"}],true,{"zone_type":97,"owner_id":5813,"owner_allowed":allowed,"owner_rows":[{"id":5813,"caption":"Native caption","status":"" if allowed else "Deceased"}]})
		check(zones.controls.owner.visible==allowed and zones.owner_status.visible==not allowed,"Tomb owner eligibility controls assignment and native Deceased caption")
	zones.display([{"id":97,"name":"Tomb","icon":"ZONE_TOMB"}],true,{"zone_type":97,"owner_id":5813,"owner_allowed":false,"owner_rows":[{"id":5813,"caption":"Native caption","status":""}]})
	check(not zones.owner_status.visible,"Inactive owner does not imply native Deceased caption")
	zones.display([{"id":80,"name":"Bedroom","icon":"ZONE_BEDROOM"}],true,{"zone_type":80,"owner_rows":[{"id":5813,"caption":"First native row","status":""},{"id":5814,"caption":"Second native row","status":""}]})
	check(zones.owner_label.text=="First native row" and zones.spouse_label.text=="Second native row" and zones.spouse_sprite_id==5814,"Native spouse row is retained without local assembly")
	zones.display([],true,{"zone_type":80})
	check(zones.owner_label.text.is_empty() and not zones.spouse_label.visible and zones.owner_sprite_id==-1 and zones.spouse_sprite_id==-1,"Absent owner rows retire captions and sprite identities")
	zones.free()
	var state := preload("res://scripts/area_settings_state.gd").new()
	var settings := preload("res://scripts/area_settings_view.gd").new()
	root.add_child(settings); settings.configure(assets,state)
	state.area = {"id":39,"revision":11}; state.category = "wood"; state.leaf = "wood"
	state.rows = [[{"key":"wood","label":"Wood","kind":1,"state":1}],[],[{"key":"wood/0","label":"Oak","kind":4,"state":1}]]
	state.changed.emit()
	var original_button: Button = settings.rendered_rows[2][0]
	state.queue_search("oak")
	check(settings.rendered_rows[2][0] == original_button and original_button.disabled, "search busy state preserves row widgets and disables edits")
	check(settings.search.editable, "pending search leaves native search field editable")
	check(settings.search.position.y + settings.search.size.y <= 48, "search field cannot overlap first leaf row")
	check(settings.native_scrolls[0].texture("SCROLLBAR") != null, "native scrollbar texture resolves")
	# Native status-icon clicks select categories/sublists, including partial
	# states. Exercise actual pointer dispatch so a nested edit button fails.
	var settings_requests: Array = []
	state.request_ready.connect(func(request): settings_requests.append(request))
	settings.size = settings.custom_minimum_size
	for column in [0,1]:
		state.clear(); state.area = {"id":39,"revision":11,"categories":64}
		state.category = "ammo"; state.subcategory = "ammo/type"; state.leaf = state.subcategory
		state.rows = [[{"key":"ammo","label":"Ammo","kind":1,"state":3}],
			[{"key":"ammo/quality_core","label":"Core quality","kind":2,"state":3}],[]]
		state.changed.emit()
		await process_frame; await process_frame
		var status: Control = settings.rendered_rows[column][0].get_node("Status")
		var status_rect := status.get_global_rect()
		check(status_rect.size == Vector2(32,36),"status artwork retains native dimensions")
		settings_requests.clear()
		for pressed in [true,false]:
			var event := InputEventMouseButton.new(); event.button_index = MOUSE_BUTTON_LEFT
			event.pressed = pressed; event.position = status_rect.get_center()
			root.push_input(event, true)
			await process_frame
		check(settings_requests.size() == 1 and int(settings_requests[0].action) == C.ManagementAction.AreaInspect and int(settings_requests[0].operation) == 1,
			"status icon selects through one read instead of changing filters: %s at %s viewport %s" % [settings_requests,status_rect,root.size])
		if settings_requests.size() == 1:
			check(settings_requests[0].list_key == ("ammo" if column == 0 else "ammo/quality_core"),"status selection retains native hierarchy")
	settings.free()
	var storage := preload("res://scripts/area_storage_view.gd").new()
	root.add_child(storage); storage.configure(assets)
	var edits: Array = []; storage.value_requested.connect(func(key,value): edits.append([key,value]))
	storage.display({"id":39,"revision":11,"tile_count":4,"storage_limit":4,"barrels":4,"bins":1,"wheelbarrows":4},true)
	check(storage.controls.barrels[1].disabled and storage.controls.wheelbarrows[1].disabled,"storage limits use the observed native bound for all three fields")
	storage.controls.bins[1].pressed.emit()
	check(edits == [["bins",2]] and storage.labels.bins.text == "1","storage emits chosen value without optimistic count")
	storage.activate("bins",0); storage.edit_entry("5")
	check(edits[-1] == ["bins",4] and storage.editing == "bins","typing applies the native-clamped value immediately")
	storage.edit_entry("3")
	check(edits[-1] == ["bins",3] and storage.editing == "bins","next accepted text requests its value before Enter")
	var before_enter := edits.size(); storage.submit_entry("3")
	check(edits.size() == before_enter and storage.editing.is_empty(),"Enter ends entry without another mutation")
	storage.activate("barrels",0); storage.cancel_edit()
	check(edits.size() == before_enter and not storage.entry.visible,"cancel numeric entry does not submit")
	storage.display({"id":39,"revision":12,"tile_count":4,"storage_limit":4,"barrels":4,"bins":3,"wheelbarrows":4},false)
	check(storage.controls.bins[0].disabled and storage.labels.bins.text == "3","busy controls display authoritative new count")
	storage.display({"id":39,"revision":13,"tile_count":4,"barrels":0,"bins":0,"wheelbarrows":0},true)
	check(storage.controls.barrels[0].disabled and storage.controls.wheelbarrows[1].disabled,"legacy unknown storage bound is not inferred from geometry")
	# Native bug register: container-limit arrows misbehave on out-of-range stored
	# values. The decrement returns to the usable tile count; the increment stays off.
	edits.clear()
	storage.display({"id":39,"revision":14,"tile_count":4,"storage_limit":4,"barrels":32767,"bins":0,"wheelbarrows":0},true)
	check(storage.controls.barrels[1].disabled and not storage.controls.barrels[2].disabled and storage.controls.bins[2].disabled,"out-of-range limit can only be lowered")
	storage.controls.barrels[2].pressed.emit()
	check(edits == [["barrels",4]],"lowering an out-of-range limit clamps it to the usable tile count: " + str(edits))
	storage.free()
	# Native bug register: Workshop Connections collapses at narrow widths (328
	# pixels at 1200x800, 112 at 960x600, 64 at 912x552 in native).
	var links := preload("res://scripts/area_links_view.gd").new()
	root.add_child(links); links.stockpile_only = true; links.configure(assets)
	var picks: Array = []; links.pick_requested.connect(func(give): picks.append(give))
	links.display([{"direction":1,"name":"A stockpile caption far longer than its row can show beside the remove button"}],false,false,true)
	for window in [Vector2(912,552),Vector2(960,600),Vector2(1200,800)]:
		links.layout_workshop(window)
		check(links.size.x == 328.0 and links.position.x >= 32.0,"workshop connections keep their full width at %s" % window)
		var add := Rect2(links.add_buttons[0].position,Vector2(64,36))
		check(not add.intersects(Rect2(links.close.position,links.close.size)),"Add and Done do not overlap at %s" % window)
		check(links.close.position.x + links.close.size.x <= links.size.x - 16,"Done stays inside the panel at %s" % window)
		var caption: Label = links.rows_box.get_child(0).get_child(1)
		check(caption.clip_text and caption.position.x + caption.size.x <= links.scroll.size.x - 40,"linked stockpile caption is clipped before its remove button at %s" % window)
		check(links.scroll.clip_contents,"connection rows are clipped to the panel at %s" % window)
	links.add_buttons[0].pressed.emit()
	check(picks == [true],"Add give link starts a pick through the ordinary button")
	links.free(); assets.free()
	await process_frame
	print("AREA_MENU PASS" if failures == 0 else "AREA_MENU FAIL")
	quit(failures)
