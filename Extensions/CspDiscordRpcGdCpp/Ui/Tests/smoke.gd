extends SceneTree
# Integration driver only. All controls and signals under test come from the native DLL.
var failures = 0
var seen = []
func _initialize():
    call_deferred("run")

func check(result, label):
    if not result:
        failures += 1
    print("PASS " if result else "FAIL ",label)

func wait_frames(n=4):
    for i in n:
        await process_frame

func shot(label):
    if DisplayServer.get_name() != "headless":
        RenderingServer.force_draw(false)
        root.get_texture().get_image().save_png("res://"+label+".png")

func check_page(panel,nav,label):
    var rect=Rect2i(panel.get_global_rect())
    var status=Rect2i(panel.get_parent().get_node("StatusBar").get_global_rect())
    check(rect.position==Vector2i(nav.size.x,48) and rect.end==root.size-Vector2i(16,56),label+" page bounds")
    check(status.position==Vector2i(rect.position.x,rect.end.y+8) and status.end==root.size-Vector2i(16,16),label+" status below page")
    if DisplayServer.get_name()=="headless":
        return
    RenderingServer.force_draw(false)
    var pixels=root.get_texture().get_image()
    var shell=pixels.get_pixel(400,24)
    var fill=pixels.get_pixel(rect.position.x+30,rect.position.y+6)
    var rounded=fill!=shell
    for x in [1,-1]:
        for y in [1,-1]:
            var corner=Vector2i(rect.position.x if x==1 else rect.end.x-1,rect.position.y if y==1 else rect.end.y-1)
            var step=Vector2i(x,y)
            rounded=rounded and pixels.get_pixelv(corner+step*2)==shell and pixels.get_pixelv(corner+step*10)==fill
    check(rounded,label+" four rounded corners")

func wheel(point,button,factor=1.0):
    var move=InputEventMouseMotion.new()
    move.position=point
    move.global_position=point
    root.push_input(move,true)
    for down in [true,false]:
        var event=InputEventMouseButton.new()
        event.position=point
        event.global_position=point
        event.button_index=button
        event.pressed=down
        event.factor=factor
        root.push_input(event,true)

func mouse(node,down):
    var event=InputEventMouseButton.new()
    event.button_index=MOUSE_BUTTON_LEFT
    event.pressed=down
    event.position=node.get_global_rect().get_center()
    if node.get_viewport()!=root:
        event.position+=Vector2(node.get_viewport().position)
    event.global_position=event.position
    var move=InputEventMouseMotion.new()
    move.position=event.position
    move.global_position=move.position
    root.push_input(move,true)
    root.push_input(event,true)

func click(node):
    mouse(node,true)
    mouse(node,false)
    await wait_frames()

func key(view,code):
    for down in [true,false]:
        var event=InputEventKey.new()
        event.pressed=down
        event.keycode=code
        view.push_input(event,true)
    await wait_frames()

func run():
    if not FileAccess.file_exists("res://Fixture/CFUC_fixture_0.clip"):
        push_error("Use the isolated fixture project created by run_smoke.py")
        quit(1)
        return
    root.size=Vector2i(1280,720)
    var app=load("res://Resources/Scenes/MainScene.tscn").instantiate()
    root.add_child(app)
    await wait_frames(15)
    var ws=app.find_child("Workspace",true,false)
    var home=app.find_child("HomeContent",true,false)
    var settings=app.find_child("SettingsContent",true,false)
    var nav=app.find_child("Navigation",true,false)
    var group=app.find_child("SmallImageGroup",true,false)
    var toggle=group.find_child("Toggle",true,false)
    var language=app.find_child("RichPresenceTextLanguage",true,false)
    var switch_node=app.find_child("DiscordRichPresence",true,false)
    print("UI ",root.size," ",ws.size," nav ",nav.size," switch ",switch_node.size)
    check(home.visible and not settings.visible and nav.size.x==220,"home initial routing")
    if DisplayServer.get_name()!="headless":
        check(DisplayServer.window_get_vsync_mode()==DisplayServer.VSYNC_ENABLED,"VSync forced on")
    check(switch_node.size==Vector2(52,32),"switch geometry")
    var page_panel=ws.get_node("Body/PageMargin/PageColumn/Page")
    await shot("home")
    check_page(page_panel,nav,"expanded home")
    if DisplayServer.get_name()!="headless":
        var page_image=root.get_texture().get_image()
        var page_color=page_image.get_pixel(224,100)
        var title_color=page_image.get_pixel(400,24)
        var rail_color=page_image.get_pixel(40,400)
        print("SURFACE ",page_color.to_html()," TITLE ",title_color.to_html()," RAIL ",rail_color.to_html())
        check(page_color.to_html(false)=="202731" and title_color.to_html(false)=="2a333f","Cyan Dark workspace and title bar roles")
        check(rail_color==title_color and rail_color.get_luminance()>page_color.get_luminance(),"expanded rail uses lighter container")
        await wait_frames(30)
        var frames=Engine.get_frames_drawn()
        await wait_frames(30)
        var redraws=Engine.get_frames_drawn()-frames
        print("IDLE REDRAWS ",redraws," of 30")
        check(OS.low_processor_usage_mode and redraws<5,"idle workspace skips redraws")
    var tip=ws.find_child("Hint",true,false)
    var hover=InputEventMouseMotion.new()
    hover.position=nav.find_child("Menu",true,false).get_global_rect().get_center()
    hover.global_position=hover.position
    for i in 48:
        root.push_input(hover,true)
        await process_frame
    print("HINT ",tip.text," ",tip.get_global_rect()," body ",tip.get_child(0).get_child(1).get_global_rect())
    check(tip.visible and tip.text=="Collapse navigation","hover shows navigation tooltip")
    check(tip.get_child(0).get_child(1).size.y>=12,"tooltip reserves line height")
    check(tip.size.y<=32,"single-line tooltip fits its content")
    await shot("tooltip")
    if DisplayServer.get_name()!="headless":
        var pixels=root.get_texture().get_image().get_region(Rect2i(tip.get_global_rect()))
        var ink=0
        for y in range(4,pixels.get_height()-4):
            for x in range(8,pixels.get_width()-8):
                if pixels.get_pixel(x,y).get_luminance()<0.45:
                    ink+=1
        check(tip.visible and ink>75,"tooltip glyphs rendered")
    var button_one=app.find_child("Button1Group",true,false)
    var button_two=app.find_child("Button2Group",true,false)
    var warning=button_one.find_child("Warning",true,false)
    var warning_two=button_two.find_child("Warning",true,false)
    check(warning is CfucIconButton and warning_two is CfucIconButton and warning.size.x>=48 and warning.size.y>=48,"accessible warning icon buttons")
    check(not group.find_child("Warning",true,false).visible,"no warning on Small Image")
    var warnings=[]
    button_one.warning_requested.connect(func():warnings.append(1))
    button_two.warning_requested.connect(func():warnings.append(2))
    hover.position=warning.get_global_rect().get_center()
    hover.global_position=hover.position
    for i in 48:
        root.push_input(hover,true)
        await process_frame
    var body=tip.get_child(0).get_child(1)
    check(tip.visible and tip.text.contains("Discord") and body.get_line_count()>1 and body.size.y>32 and tip.size.y<180,"multiline warning fits tooltip")
    await shot("warning")
    hover.position=Vector2(12,16)
    hover.global_position=hover.position
    root.push_input(hover,true)
    await wait_frames(12)
    check(not tip.open,"unactivated warning closes on mouse exit")
    await click(warning)
    check(tip.open and tip.text==button_one.warning and warnings==[1] and button_one.expanded,"click opens warning immediately without collapsing")
    root.push_input(hover,true)
    await wait_frames(15)
    check(tip.open and tip.visible and tip.get_global_rect().end.y<=warning.global_position.y,"clicked warning stays open above button")
    await shot("warning_clicked")
    await click(warning)
    check(not tip.open and warnings==[1,1],"repeat click dismisses warning")
    warning.grab_focus()
    await key(root,KEY_SPACE)
    check(tip.open and warnings==[1,1,1],"Space activates warning once")
    await key(root,KEY_ESCAPE)
    await wait_frames(15)
    check(not tip.open and not tip.visible,"Escape suppresses focused warning")
    var update=app.find_child("UpdatePresence",true,false)
    check(update.size.y==40 and update.accessibility_name=="Update","button size and accessible name")
    if DisplayServer.get_name()!="headless":
        RenderingServer.force_draw(false)
        var sample=Vector2i(update.global_position+Vector2(34,20))
        var color=root.get_texture().get_image().get_pixelv(sample)
        print("BUTTON SRGB ",color.to_html())
        check(abs(color.r8-128)<=2 and abs(color.g8-182)<=2 and abs(color.b8-239)<=2,"cyan primary swatch")
    mouse(update,true)
    await wait_frames(10)
    check(update.is_pressed() and update.is_hovered(),"pointer feedback")
    await shot("pressed")
    mouse(update,false)
    await wait_frames(10)
    check(not update.is_pressed(),"pointer release")
    check(app.find_child("StatusBar",true,false).message.contains("enable Discord"),"disabled RPC feedback")
    await click(toggle)
    check(not group.expanded and app.find_child("Button1Group",true,false).expanded,"independent groups")
    await click(warning_two)
    check(tip.open and button_two.expanded and warnings==[1,1,1,2],"second warning opens independently")
    await click(toggle)
    check(group.expanded,"group reopened")
    check(not tip.open,"outside press dismisses warning")
    await click(nav.find_child("Menu",true,false))
    if OS.get_environment("CFUC_REDUCED_MOTION")=="1":
        check(nav.size.x==96,"reduced motion endpoint")
    else:
        print("NAV INTERMEDIATE ",nav.size.x)
        var progress=clampf((nav.custom_minimum_size.x-96.0)/124.0,0.0,1.0)
        var caption=nav.find_child("Destination0",true,false).get_node("Caption")
        check(is_equal_approx(caption.modulate.a,pow(2.0*progress-1.0,2.0)),"rail label opacity follows spring")
    await wait_frames(32)
    check(nav.size.x==96 and ws.page=="home","collapse retains page")
    await shot("compact")
    if DisplayServer.get_name()!="headless":
        var compact_image=root.get_texture().get_image()
        check(compact_image.get_pixel(40,400)==compact_image.get_pixel(400,24) and compact_image.get_pixel(100,400)==compact_image.get_pixel(224,100),"lighter rail stops at collapsed edge")
    await click(nav.find_child("Destination1",true,false))
    check(settings.visible and not home.visible and ws.page=="settings","settings route")
    await shot("selection")
    var old_pill=nav.find_child("Destination0",true,false).get_node("Pill")
    var new_pill=nav.find_child("Destination1",true,false).get_node("Pill")
    var marker=new_pill.get_node("Indicator")
    var outgoing=old_pill.get_node("Indicator")
    if OS.get_environment("CFUC_REDUCED_MOTION")=="1":
        check(marker.size.x==56 and outgoing.size.x==0,"selection snaps with reduced motion")
    else:
        check(marker.size.x>0 and marker.size.x<56 and is_equal_approx(marker.size.x+outgoing.size.x,56.0),"selection grows while old selection shrinks")
        check(is_equal_approx(marker.position.x*2+marker.size.x,56.0) and is_equal_approx(marker.self_modulate.a,marker.size.x/56.0),"indicator expands from center and fades")
        check(new_pill.has_node("Ripple"),"ripple inside pill mask")
    await wait_frames(26)
    check(marker.size.x==56 and outgoing.size.x==0 and not new_pill.has_node("Ripple"),"selection settles and releases ripple")
    var quit_radio=settings.find_child("CloseApplication",true,false)
    await click(quit_radio)
    check(settings.quit,"close action")
    await shot("settings")
    check_page(page_panel,nav,"collapsed settings")
    quit_radio.grab_focus()
    await key(root,KEY_LEFT)
    check(not settings.quit,"radio arrow navigation")
    var locale=settings.find_child("InterfaceLanguage",true,false)
    check(locale.get_node("Anchor").variant=="filled" and settings.find_child("ClipStudioCommonRootPath",true,false).variant=="filled","filled settings fields")
    var languages=["en","zh_TW","zh_CN","ja"]
    var translated=["Interface Language","介面語言","界面语言","表示言語"]
    var ui_font=locale.get_theme_default_font()
    var bundled=load("res://Resources/Fonts/NotoSansCJK-UI.res")
    check(ui_font is FontVariation and ui_font.base_font==bundled,"theme uses bundled font first")
    var glyphs=""
    for item in locale.items:
        glyphs+=item.label
    for path in ProjectSettings.get_setting("internationalization/locale/translations"):
        glyphs+="".join(load(path).get_translated_message_list())
    var missing={}
    for c in glyphs:
        if c.unicode_at(0)>=32 and not bundled.has_char(c.unicode_at(0)):
            missing[c]=true
    check(missing.is_empty(),"menu and translation glyph coverage, missing %s" % [missing.keys()])
    for i in [1,2,3,0,1]:
        await click(locale.find_child("Toggle",true,false))
        await wait_frames(26)
        var option=locale.find_child("Option"+str(i),true,false)
        check(option.get_node("Line/Caption").get_theme_font("font")==ui_font,"menu shares UI font "+languages[i])
        await click(option)
        await wait_frames(12)
        check(settings.locale==languages[i] and app.tr("Interface Language")==translated[i],"live language "+languages[i])
        check(home.language_id=="0" and JSON.parse_string(FileAccess.get_file_as_string("res://Settings.json")).InterfaceLocale==languages[i],"independent saved language "+languages[i])
        await shot(languages[i])
    await click(nav.find_child("Destination0",true,false))
    await wait_frames(28)
    await shot("localized_home")
    await click(warning)
    await wait_frames(14)
    check(tip.open and body.tr(body.text)==app.tr(button_one.warning) and body.tr(body.text)!=button_one.warning,"translated warning after switching language")
    await shot("warning_zh_TW")
    await key(root,KEY_ESCAPE)
    var icon=home.find_child("CspIcon",true,false)
    await click(icon.find_child("Toggle",true,false))
    await wait_frames(25)
    await click(icon.find_child("Option0",true,false))
    check(home.icon_id=="0" and not icon.find_child("Options",true,false).open,"brand icon selection")
    await click(language.find_child("Editor",true,false))
    await wait_frames(25)
    var menu=language.find_child("Options",true,false)
    check(menu.open,"dropdown opens")
    await shot("options")
    await key(root,KEY_DOWN)
    await key(root,KEY_DOWN)
    await key(root,KEY_ENTER)
    check(home.language_id=="1" and not menu.open,"keyboard choice")
    await click(language.find_child("Toggle",true,false))
    await key(root,KEY_ESCAPE)
    check(not menu.open and home.language_id=="1","dismiss keeps selection")
    var first=group.find_child("First",true,false)
    var editor=first.find_child("Editor",true,false)
    var inputs=home.find_children("*","CfucTextField",true,false)
    check(inputs.size()>=8 and inputs.all(func(item):return item.variant=="filled"),"all home fields and dropdown anchors filled")
    editor.grab_focus()
    await wait_frames()
    if DisplayServer.get_name()!="headless":
        await shot("filled_focus")
        var pixels=root.get_texture().get_image()
        var inside=pixels.get_pixelv(Vector2i(first.global_position+Vector2(8,8)))
        var outside=pixels.get_pixelv(Vector2i(first.global_position+Vector2(-8,8)))
        var line=pixels.get_pixelv(Vector2i(first.global_position+Vector2(8,55)))
        print("FIELD ",inside.to_html()," PAGE ",outside.to_html()," FOCUS ",line.to_html())
        check(inside.to_html(false)=="394553" and inside.get_luminance()>outside.get_luminance(),"filled surface brighter than page")
        check(line.to_html(false)=="80b6ef","filled focus indicator")
    editor.grab_focus()
    editor.text="test value"
    editor.text_changed.emit(editor.text)
    check(group.first=="test value" and first.value=="test value","accepted edit")
    var unicode_text="小圖示 / 绘画中 / お絵描き 🎨 café — Ω"
    var small_text=group.find_child("Second",true,false).find_child("Editor",true,false)
    small_text.grab_focus()
    small_text.text=unicode_text
    small_text.text_changed.emit(small_text.text)
    check(JSON.parse_string(FileAccess.get_file_as_string("res://Settings.json")).SmallImageText==unicode_text,"Small Image Text saved as UTF-8")
    Engine.time_scale=0.5
    await click(home.find_child("ChooseCSPWork",true,false))
    Engine.time_scale=1.0
    var picker=root.find_child("Picker",true,false)
    check(picker!=null,"browse fixture")
    if picker:
        var view=picker.get_viewport()
        var grid=picker.find_child("WorkGrid",true,false)
        var search=picker.find_child("Search",true,false).find_child("Editor",true,false)
        var dialog=app.find_child("WorkDialog",true,false)
        var surface=dialog.get_node("Surface")
        var chooser=dialog.get_parent()
        print("ENTRY ",dialog.modulate.a," ",surface.scale.x)
        check(dialog.open and dialog.is_ancestor_of(root.gui_get_focus_owner()) and dialog.get_node("Scrim").size==dialog.size,"dialog captures focus and covers viewport during entry")
        if OS.get_environment("CFUC_REDUCED_MOTION")=="1":
            check(surface.scale==Vector2.ONE and dialog.modulate.a==1 and not chooser.is_processing(),"dialog skips entry with reduced motion")
        else:
            check(dialog.modulate.a>0 and dialog.modulate.a<1 and surface.scale.x>0.92 and surface.scale.x<1,"dialog fades and scales on entry")
            check(surface.get_global_rect().get_center().distance_to(root.size/2.0)<1.5,"dialog zoom anchored at center")
        await shot("dialog_entry")
        await create_timer(0.38).timeout
        check(surface.scale==Vector2.ONE and dialog.modulate.a==1 and not chooser.is_processing(),"dialog settles and stops processing")
        check(dialog is CfucDialog and dialog.confirm_disabled and grid.columns==0 and picker.get_viewport()==root,"fixed dialog with adaptive grid")
        check(picker.find_child("Search",true,false) is CfucSearch and surface.get_global_rect().get_center().distance_to(root.size/2.0)<1.5,"search and centered dialog")
        var all_works=grid.items.size()
        var dlg_body=dialog.find_child("Body",true,false)
        check(not dlg_body.get_node("VerticalBar").visible,"only work grid needs scrolling")
        var before=surface.position
        var header=surface.find_child("Header",true,false)
        mouse(header,true)
        var drag=InputEventMouseMotion.new()
        drag.relative=Vector2(53,38)
        drag.position=header.get_global_rect().get_center()+drag.relative
        drag.global_position=drag.position
        drag.button_mask=MOUSE_BUTTON_MASK_LEFT
        root.push_input(drag,true)
        mouse(header,false)
        await wait_frames()
        check(before==surface.position,"dragging the header does not move the dialog")
        await click(search)
        search.text="cfuc_fixture"
        search.text_changed.emit(search.text)
        await wait_frames(24)
        await key(view,KEY_ESCAPE)
        await wait_frames(24)
        await shot("dialog")
        var large_size=surface.size
        var large_view=root.size
        var cells_node=grid.find_child("Cells",true,false)
        check(cells_node.get_node("Cell4").position.y==0,"five work tiles fit the desktop dialog")
        if DisplayServer.get_name()!="headless":
            var screen=root.get_texture().get_image()
            var field=picker.get_node("Search/Field")
            var fill=screen.get_pixelv(Vector2i(field.global_position+Vector2(field.size.x/2,28)))
            var panel=screen.get_pixelv(Vector2i(field.global_position+Vector2(field.size.x/2,-6)))
            print("SEARCH ",fill.to_html()," DIALOG ",panel.to_html())
            check(fill.get_luminance()+0.05<panel.get_luminance(),"search surface is darker than dialog")
        var grid_bar=grid.get_node("Scroll/VerticalBar")
        var grid_pointer=grid_bar.get_global_rect().get_center()
        wheel(grid_pointer,MOUSE_BUTTON_WHEEL_DOWN)
        await wait_frames()
        check(grid_bar.track_visibility and grid_bar.scroll_position>0 and not dlg_body.get_node("VerticalBar").visible,"wheel scrolls work grid without moving dialog")
        wheel(grid_pointer,MOUSE_BUTTON_WHEEL_UP,2)
        await wait_frames()
        check(grid_bar.scroll_position==0,"work grid wheel returns to top")
        for size in [Vector2i(840,560),Vector2i(440,400),large_view]:
            root.size=size
            await wait_frames(14)
            var expected=(Vector2(root.size)*Vector2(0.8,0.86)).round().max(Vector2(420,440)).min(Vector2(root.size)-Vector2(48,48))
            check(surface.size.distance_to(expected)<2 and surface.get_global_rect().get_center().distance_to(root.size/2.0)<1.5,"live dialog resize "+str(root.size))
            check(search.text=="cfuc_fixture" and grid.items.size()==16 and not dlg_body.get_node("VerticalBar").visible,"filter retained and actions visible")
            if size==Vector2i(440,400):
                check(cells_node.get_node("Cell1").position.y>0,"single column in narrow dialog")
                await shot("dialog_narrow")
            elif size==Vector2i(840,560):
                check(surface.size.x<large_size.x and surface.size.y<large_size.y and cells_node.get_node("Cell3").position.y>0,"grid reflows after shrinking")
                await shot("dialog_medium")
        await click(search)
        await wait_frames(26)
        var results=picker.find_child("Suggestions",true,false)
        check(results.visible and search.has_focus(),"search suggestions open")
        await shot("suggestions")
        await key(view, KEY_DOWN)
        await key(view, KEY_ENTER)
        await wait_frames(23)
        check(search.text.begins_with("CFUC_fixture") and not results.visible,"submit keyboard suggestion")
        await click(picker.find_child("Clear",true,false))
        check(search.text=="" and grid.items.size()==all_works,"clear restores works")
        search.text="CFUC_fixture_12"
        search.text_changed.emit(search.text)
        await wait_frames(25)
        await click(results.find_child("Suggestion0",true,false))
        await wait_frames(24)
        check(not results.visible and grid.items.size()==1 and search.text=="CFUC_fixture_12","submit suggestion by pointer")
        await click(picker.find_child("Clear",true,false))
        await key(view,KEY_ESCAPE)
        await wait_frames(24)
        check(is_instance_valid(dialog) and not results.visible,"Escape closes suggestions first")
        search.text="cfuc_fixture"
        search.text_changed.emit(search.text)
        await wait_frames(8)
        check(grid.items.size()==16,"work filter")
        grid.grab_focus()
        await key(view,KEY_END)
        await key(view,KEY_SPACE)
        check(not dialog.confirm_disabled and grid.selected_ids.size()==1,"work selection")
        await shot("picker")
        search.text="no_matches_cfuc"
        search.text_changed.emit(search.text)
        check(dialog.confirm_disabled and picker.empty,"filter invalidates selection")
        search.text="cfuc_fixture"
        search.text_changed.emit(search.text)
        await wait_frames(8)
        grid.grab_focus()
        await key(view,KEY_HOME)
        await key(view,KEY_ENTER)
        await click(dialog.find_child("Confirm",true,false))
        check(home.work_label.to_lower().contains("cfuc_fixture"),"work_chosen and data binding")
    var saved=JSON.parse_string(FileAccess.get_file_as_string("res://Settings.json"))
    check(saved.SmallImageKey=="test value" and saved.RichPresenceTextLanguage==1 and saved.CspIcon==0 and saved.CloseAction==0 and "CFUC_fixture" in saved.SelectedCSPWorkPath,"serialized settings")
    root.size=Vector2i(680,440)
    await wait_frames(15)
    await shot("narrow")
    check(ws.size.x==root.size.x,"narrow workspace follows viewport")
    var scroll=page_panel.get_node("Scroll")
    var bar=scroll.get_node("VerticalBar")
    check(bar.visible and bar.viewport_fraction<1 and bar.size.x==24,"scrollbar proportion")
    var viewport=scroll.get_node("Viewport")
    var thumb=bar.global_position+Vector2(12,10)
    var track=bar.global_position+Vector2(12,bar.size.y-10)
    check(bar.track_visibility,"page scrollbar track enabled")
    check(home.get_global_rect().end.x<=bar.global_position.x,"scrollbar hit area clears page controls")
    if DisplayServer.get_name()!="headless":
        var image=root.get_texture().get_image()
        var ink=image.get_pixelv(Vector2i(track))
        var background=image.get_pixelv(Vector2i(track+Vector2(6,0)))
        check(ink.get_luminance()>background.get_luminance()+0.04,"visible track behind thumb")
    var offsets=[]
    scroll.scrolled.connect(func(x,y):offsets.append(y))
    wheel(thumb,MOUSE_BUTTON_WHEEL_DOWN)
    await wait_frames()
    check(root.gui_get_hovered_control()==bar and abs(viewport.scroll_vertical-viewport.size.y/8.0)<=1 and offsets.size()==1,"wheel on thumb scrolls once")
    wheel(track,MOUSE_BUTTON_WHEEL_DOWN,0.5)
    wheel(track,MOUSE_BUTTON_WHEEL_DOWN,0.5)
    await wait_frames()
    check(abs(viewport.scroll_vertical-viewport.size.y/4.0)<=3,"consecutive fractional wheel events on track")
    await shot("scroll_hover")
    wheel(track,MOUSE_BUTTON_WHEEL_UP,3)
    await wait_frames()
    check(viewport.scroll_vertical==0 and bar.scroll_position==0,"wheel up on track returns to top")
    bar.grab_focus()
    await key(root,KEY_END)
    await wait_frames(14)
    check(bar.scroll_position>0.99,"scrollbar End")
    check_page(page_panel,nav,"narrow scrolled home")
    await key(root,KEY_HOME)
    await wait_frames(14)
    check(bar.scroll_position==0,"scrollbar Home")
    await click(home.find_child("ChooseCSPWork",true,false))
    var second=root.find_child("Picker",true,false)
    if second:
        await wait_frames(12)
        var small=app.find_child("WorkDialog",true,false)
        check(small.get_node("Surface").size.y<=root.size.y-48 and not small.find_child("Body",true,false).get_node("VerticalBar").visible,"small dialog keeps actions in bounds")
        await key(second.get_viewport(),KEY_ESCAPE)
        check(not is_instance_valid(second) and home.work_label.contains("CFUC_fixture"),"cancel preserves selected work")
        check(root.gui_get_focus_owner()==home.find_child("ChooseCSPWork",true,false),"focus returns to Browse")
    else:
        check(false,"second work browser")
    var strip=ClassDB.instantiate("CfucScrollView")
    strip.direction="horizontal"
    strip.size=Vector2(320,160)
    root.add_child(strip)
    strip.get_content().custom_minimum_size=Vector2(920,40)
    await wait_frames(8)
    var horizontal=strip.get_node("HorizontalBar")
    wheel(horizontal.get_global_rect().get_center(),MOUSE_BUTTON_WHEEL_DOWN)
    await wait_frames()
    check(horizontal.track_visibility and strip.get_node("Viewport").scroll_horizontal==40,"wheel moves hovered horizontal scrollbar")
    strip.disabled=true
    wheel(horizontal.get_global_rect().get_center(),MOUSE_BUTTON_WHEEL_RIGHT)
    await wait_frames()
    check(strip.get_node("Viewport").scroll_horizontal==40,"disabled scrollbar ignores wheel")
    strip.queue_free()
    await wait_frames()
    var sw=ClassDB.instantiate("CfucSwitch")
    sw.checked=true
    sw.checked_changed.connect(func(value): seen.append(value))
    root.add_child(sw)
    sw.grab_focus()
    await key(root,KEY_SPACE)
    check(seen==[false] and sw.checked,"controlled request rejected")
    sw.disabled=true
    await click(sw)
    check(seen.size()==1,"disabled suppression")
    root.remove_child(sw)
    sw.disabled=false
    root.add_child(sw)
    await click(sw)
    check(seen==[false,false],"reentry exactly once")
    sw.queue_free()
    await wait_frames()
    var command=ClassDB.instantiate("CfucButton")
    command.variant="toggle"
    command.label="Example"
    var actions=[]
    command.activated.connect(func():actions.append("wrong"))
    command.selected_changed.connect(func(proposal):actions.append(proposal))
    root.add_child(command)
    command.grab_focus()
    await key(root,KEY_ENTER)
    check(actions==[true] and not command.selected,"toggle Enter requests only once")
    command.selected=true
    command.disabled=true
    await click(command)
    check(actions==[true],"disabled toggle")
    command.queue_free()
    var field=ClassDB.instantiate("CfucTextField")
    field.value="A"
    field.error_text="Too short"
    field.variant="filled"
    root.add_child(field)
    await wait_frames()
    var draft=field.find_child("Editor",true,false)
    draft.text="AB"
    draft.text_changed.emit("AB")
    check(field.value=="A" and draft.text=="A" and draft.accessibility_description=="Too short","rejected input and error description")
    field.queue_free()
    var badge=ClassDB.instantiate("CfucBadge")
    badge.variant="large"
    badge.label="1000"
    root.add_child(badge)
    check(badge.get_child(0).text=="999+" and badge.size.y==16,"badge limit")
    badge.queue_free()
    await wait_frames()
    var hint=ClassDB.instantiate("CfucTooltip")
    hint.variant="rich"
    hint.title="Help"
    hint.action_label="Details"
    var hints=[]
    hint.action_activated.connect(func():hints.append(true))
    root.add_child(hint)
    await wait_frames()
    var action=hint.find_child("Action",true,false)
    await click(action)
    check(hints==[true] and hint.size.x==320,"rich tooltip action")
    hint.open=false
    check(action.disabled,"tooltip disables action at exit")
    await wait_frames(10)
    check(not hint.visible,"tooltip finishes exit")
    hint.queue_free()
    var edit_menu=ClassDB.instantiate("CfucExposedDropdownMenu")
    edit_menu.mode="editable"
    root.add_child(edit_menu)
    await wait_frames()
    var input=edit_menu.find_child("Editor",true,false)
    input.grab_focus()
    input.text="item 1"
    input.text_changed.emit(input.text)
    var options=edit_menu.find_child("Options",true,false)
    check(options.open and options.items.size()==1,"editable filter")
    await key(root,KEY_ESCAPE)
    check(not options.open and input.text=="Item 2" and edit_menu.selected_id=="item_2","discard draft on Escape")
    edit_menu.queue_free()
    await wait_frames()
    var big=ClassDB.instantiate("CfucGridView")
    var items=[]
    for i in 10000:
        items.append({"id":str(i),"label":"Sample "+str(i)})
    big.items=items
    big.columns=3
    big.size=Vector2(480,280)
    root.add_child(big)
    await wait_frames(5)
    var cells=big.find_child("Cells",true,false)
    check(cells.get_child_count()==12 and cells.get_child(0).size.y==96,"10000 items bounded to four rows")
    big.grab_focus()
    await key(root,KEY_END)
    await wait_frames(5)
    check(cells.has_node("Cell9999") and cells.get_child_count()<=12,"last virtual row")
    big.selection_mode="multiple"
    big.selected_ids=["2"]
    var proposals=[]
    big.selected_ids_changed.connect(func(value):proposals.append(value))
    await key(root,KEY_SPACE)
    check(proposals==[["2","9999"]] and big.selected_ids==["2"],"multi selection remains controlled")
    big.queue_free()
    app.queue_free()
    await wait_frames(5)
    var reopened=load("res://Resources/Scenes/MainScene.tscn").instantiate()
    root.add_child(reopened)
    await wait_frames(6)
    check(reopened.find_child("SettingsContent",true,false).locale=="zh_TW" and reopened.tr("Choose CSP Work")=="選擇 CSP 作品" and reopened.find_child("HomeContent",true,false).language_id=="1","restore separate interface and RPC languages")
    var restored=reopened.find_child("SmallImageGroup",true,false)
    check(restored.second==unicode_text and restored.find_child("Second",true,false).find_child("Editor",true,false).text==unicode_text,"restore multilingual Small Image Text")
    reopened.queue_free()
    await wait_frames()
    check(JSON.parse_string(FileAccess.get_file_as_string("res://Settings.json")).SmallImageText==unicode_text,"Small Image Text survives second save")
    print("TOTAL FAILURES ",failures)
    quit(failures)
