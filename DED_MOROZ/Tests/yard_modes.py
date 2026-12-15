def modes():
    def check(foundation):
        assert s["active"] == "survivor" and not s["fighters"]
        stats = s["hud"]["Stats"]
        if foundation:
            assert s["materials"] == 24 and "FighterButton" in s["hud"] and "24" in stats
        else:
            assert all(x in stats for x in ["Дерево", "Золото", "Металл", "40", "12"]), stats
            assert "FighterButton" not in s["hud"] and "ReviveButton" not in s["hud"]
        note(stats)
    def launch(foundation):
        check(foundation)
        world = s["world"]
        console("Yard.Foundation "+("0" if foundation else "1"))
        yield from button("ResetButton")
        yield from until(lambda: s["world"] > world, "Смена мира")
        yield from frames(10)
        check(foundation)
    first = os.environ.get("YARD_MODE") == "switch"
    yield from launch(first)
    if first:
        old = s["world"]
        level.editor_request_end_play()
        def restart(delta):
            if editor.get_game_world() is None:
                unreal.unregister_slate_post_tick_callback(again)
                unreal.SystemLibrary.execute_console_command(editor.get_editor_world(), "Yard.Foundation 0")
                level.editor_request_begin_play()
        again = unreal.register_slate_post_tick_callback(restart)
        while s["world"] == old:
            yield
        yield from frames(20)
        probe("focus")
        yield from launch(False)
