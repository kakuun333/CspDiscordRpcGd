extends SceneTree
# Run with Godot --headless --script <this file> -- /path/to/NotoSansCJK-VF.otf.ttc

func _initialize():
    var args = OS.get_cmdline_user_args()
    if args.size() != 1:
        push_error("Expected Sans/Variable/OTC/NotoSansCJK-VF.otf.ttc from Noto CJK Sans2.004")
        quit(1)
        return

    var source = "res://Extensions/CspDiscordRpcGdCpp/Source/"
    var paths = [source + "CspDiscordRpcGdCppMainControl.cpp"]
    for folder in ["res://Resources/Translations", source + "Ui/Generated"]:
        for file in DirAccess.get_files_at(folder):
            if file.get_extension() in ["po", "inc"]:
                paths.append(folder.path_join(file))
    var chars = {}
    for path in paths:
        for c in FileAccess.get_file_as_string(path):
            if c.unicode_at(0) >= 128:
                chars[c] = true

    # TC is face 3. Keep OpenType locl for Japanese and Simplified Chinese forms.
    var temp = FileAccess.create_temp(FileAccess.WRITE, "ui-font", "otf")
    if not temp:
        quit(FileAccess.get_open_error())
        return
    var output = temp.get_path_absolute()
    temp.close()
    var status = OS.execute("hb-subset", [
        args[0], "--face-index=3", "--variations=wght=500", "--name-IDs+=13,14",
        "--unicodes=20-7E,A0-FF,2000-206F,3000-30FF,FF01-FF9F",
        "--text+=" + "".join(chars.keys()), "--output-file=" + output,
    ])
    if status != 0:
        push_error("hb-subset failed")
        quit(1)
        return

    var font = FontFile.new()
    font.data = FileAccess.get_file_as_bytes(output)
    if font.get_font_name() != "Noto Sans CJK TC":
        push_error("Unexpected font face")
        quit(1)
        return
    # The static instance still reports Regular to Godot. Match fallback weight.
    font.font_weight = 500
    for c in chars:
        if not font.has_char(c.unicode_at(0)):
            push_error("Missing glyph for " + c)
            quit(1)
            return
    # The project theme loads before Godot imports assets on a fresh checkout.
    quit(ResourceSaver.save(font, "res://Resources/Fonts/NotoSansCJK-UI.res", ResourceSaver.FLAG_COMPRESS))
