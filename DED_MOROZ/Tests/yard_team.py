def team():
    assert "FighterButton" in s["hud"], s["hud"]
    yield from shot(f"squad-start-{width}")
    assert "рамк" in s["hud"].get("SquadHint","").lower() and "ПКМ" in s["hud"]["SquadHint"]
    for i in range(3):
        yield from button("FighterButton")
        assert s["fighters"] == i + 1 and s["orders"] == 0 and s["units"] == 1
        assert s["materials"] == 24 and not s["reserved"]

    assert not s["hud"]["FighterButton"]
    probe("add")
    yield
    assert s["fighters"] == 3 and any("3 / 3" in str(v) for v in s["hud"].values())
    ids = ("survivor", "extra", "extra2", "extra3")
    points = [s[key]["pos"] for key in ids]
    assert all(70 <= math.dist(a, b) for i,a in enumerate(points) for b in points[i+1:])
    mouse("down", (340,-1010,98))
    yield
    mouse("hold", (-300,-225,98))
    yield
    mouse("up", (-300,-225,98))
    yield from frames(3)
    assert s["units"] == 4 and "WallButton" not in s["hud"]
    for count in (3, 4):
        probe("key LeftShift down")
        yield
        yield from left(points[1])
        probe("key LeftShift up")
        yield
        assert s["units"] == count
    yield from shot(f"team-{width}")
    yield from pan(0, 1, .2)
    yield from right((-130,-770))
    yield from until(lambda: all(not near(s[key]["pos"],p,10) for key,p in zip(ids,points)), "Начали движение", 1)
    keys = ("orders", "extra_orders", "extra2_orders", "extra3_orders")
    assert all(s[key] == 1 for key in keys)
    assert all(not near(s[key]["pos"],p,10) for key,p in zip(ids,points))
    yield from right(s["santa"]["pos"])
    yield from until(lambda: min(s[key]["throws"] for key in ids) >= 2, "По два броска каждому", 5)
    assert all(s[key] == 2 for key in keys)
    note(f"Четверо получили два приказа, выпуски {[s[key]['throws'] for key in ids]}")
    probe("hurt santa 100")
    yield
    yield from button("ReviveButton")
    probe("warp extra -300 -480")
    probe("warp santa -300 -300")
    probe("hurt extra 90")
    yield from frames(3)
    yield from press("Tab")
    yield from left(s["extra"]["pos"])
    yield from until(lambda: s["fighters"] == 2, "Удар по бойцу", 4)
    assert s["units"] == 3 and s["fallen"] == 1 and not s["fallen_collision"]
    assert s["hud"]["FighterButton"] and not s["finished"]
    yield from until(lambda: not s["fallen"], "Исчезновение после падения")
    yield from button("FighterButton")
    note(f"Фокус после добавления {s['focused']}")
    assert s["fighters"] == 3 and s["active"] == "santa" and s["units"] == 3
    yield from press("Tab")
    note(f"Фокус при возврате {s['focused']}")
    yield from right((250,-760))
    yield from frames(3)
    assert s["extra"]["route"]
    probe("hurt survivor 100")
    yield from frames(2)
    assert s["finished"] and "FighterButton" not in s["hud"]
    assert not any(s[key]["route"] or s[key]["attack"] for key in ids)
    yield from reset()
    assert s["fighters"] == 0 and s["hud"]["FighterButton"]
    yield from right((0,-1250))
    probe("restrict on")
    yield from button("FighterButton")
    assert "места" in s["notice"] and not s["fighters"] and s["survivor"]["route"]
    probe("restrict off")
    yield from button("FighterButton")
    assert s["fighters"] == 1 and s["survivor"]["route"] and s["units"] == s["orders"] == 1
    yield from until(lambda: near(s["survivor"]["pos"], (0,-1250)), "Сохранён старый маршрут")
    note("Выбытие, повторное добавление, итог, сброс и отказ без отмены маршрута")
