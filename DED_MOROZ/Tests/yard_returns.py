def returns():
    probe("group")
    probe("hurt santa 100")
    yield from frames(5)
    yield from left(s["extra"]["pos"])
    yield from right((-400, -800))
    yield from until(lambda: near(s["extra"]["pos"], (-400,-800), 16), "Боец занимает резерв")
    probe("warp survivor -400 -400")
    yield from frames(3)
    fixed = s["survivor"]["pos"], s["extra"]["pos"]
    yield from button("ReviveButton")
    assert s["santa"]["hp"] == 100
    assert min(math.dist(s["santa"]["pos"][:2], p[:2]) for p in fixed) >= 70, s["santa"]
    assert near(s["survivor"]["pos"], fixed[0], 1) and near(s["extra"]["pos"], fixed[1], 1)
    note(f"Обе площадки заняты, возврат к {s['santa']['pos']}")

    yield from reset()
    yield from button("FighterButton")
    probe("warp survivor 600 600")
    probe("warp extra 600 200")
    probe("warp santa 600 650")
    yield from frames(3)
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from left((600,1000))
    yield from until(lambda: s["arena"], "Вход с занятыми выходами")
    mouse("down", (0,4000,100))
    yield from until(lambda: not structure(0,4000), "Разрушение рубежа")
    mouse("up", (0,4000,100))
    yield
    probe("restrict on")
    yield from left((0,4600))
    yield from until(lambda: s["waiting"], "Ожидание у занятых выходов")
    yield from wait(1)
    assert s["xp"] == 3 and not s["finish_at"] and not s["respawn_at"]
    assert s["active"] == "survivor" and not s["revive"] and "места" in s["hud"]["Status"]
    yield from shot("waiting")
    probe("restrict off")
    yield from until(lambda: not s["waiting"], "Выход после освобождения места", .4)
    assert s["xp"] == 3 and 79 < math.dist(s["santa"]["pos"][:2], (600,200)) < 81
    assert near(s["extra"]["pos"], (600,200), 1) and near(s["survivor"]["pos"], (600,600), 1)
    note("Арена, ожидание и возврат в 80 см от резерва без повторной награды")

    for action in ("free", "reset", "result"):
        probe("hurt santa 100")
        probe("warp survivor -400 -400")
        probe("warp extra -400 -800")
        probe("restrict on")
        yield from frames(4)
        if action == "free":
            console("slomo 10")
            yield from wait(61)
            console("slomo 1")
            yield from frames(3)
        else:
            yield from button("ReviveButton")
        yield from press("Tab")
        assert s["waiting"] and s["active"] == "survivor" and not s["revive"]
        assert not s["respawn_at"] and not s["santa"]["hp"] and "места" in s["hud"]["Status"]
        if action == "reset":
            yield from reset()
            yield from button("FighterButton")
        elif action == "result":
            probe("hurt survivor 100")
        probe("restrict off")
        yield from wait(.7)
        assert not s["waiting"]
        if action == "free":
            assert s["xp"] == 3 and 79 < math.dist(s["santa"]["pos"][:2], (-400,-800)) < 81
        elif action == "reset":
            assert s["xp"] == 0 and near(s["santa"]["pos"], (-400,-400), 1)
        else:
            assert s["finished"] and not s["santa"]["hp"]
        note(f"Ожидание возрождения, {action}")
