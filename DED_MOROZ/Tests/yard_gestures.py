def gestures():
    # Смерть выбранного бойца приходится на уже начатый жест за Клауса.
    foundation = "FighterButton" in s["hud"]
    for pan_camera in (True, False):
        if not pan_camera:
            yield from reset()
        if foundation:
            yield from button("FighterButton")
        else:
            probe("block barracks 200 -1000")
            yield from frames(10)
            yield from left((200,-1000,80))
            yield from frames(3)
            yield from button("HireButton")
            yield from until(lambda: s["fighters"] == 1, "Найм солдата")
        probe("warp extra -300 -480")
        probe("warp santa -300 -300")
        probe(f"hurt extra {s['extra']['hp'] - 1}")
        yield from frames(3)
        assert s["extra"]["hp"] == 1
        yield from left(s["extra"]["pos"])
        assert s["units"] == 1 and "WallButton" not in s["hud"]
        if not foundation:
            assert "Солдат" in s["hud"]["Selection"]
        yield from press("Tab")
        assert s["active"] == "santa"
        yield from left(s["extra"]["pos"])
        yield from until(lambda: s["santa"]["windup"], "Замах по бойцу", 2)
        x, y = width//2, height//2
        if pan_camera:
            probe(f"screen middledown {x} {y}")
            yield from frames(2)
            assert near(s["grab"], (x,y), 2)
        else:
            mouse("down", (-420,-800))
            yield from frames(2)
            assert s["left_down"] and s["santa"]["deferred"]
        assert s["santa"]["windup"] and s["fighters"] == s["units"] == 1
        yield from until(lambda: not s["fighters"], "Контакт по бойцу", 1)
        assert not s["units"] and s["active"] == "santa" and not s["finished"]
        if pan_camera:
            old = s["focus"]
            probe(f"screen middlehold {x+90} {y+35}")
            yield from frames(4)
            distance = math.dist(old, s["focus"])
            moved = distance > 10 and near(s["grab"], (x+90,y+35), 2)
            note(f"После удара выбор пуст, смещение камеры при СКМ {distance:.2f} см")
            probe(f"screen middleup {x+90} {y+35}")
            yield from frames(3)
        else:
            assert s["left_down"] and s["hero_orders"] == 1
            goal = (-350,-1250)
            mouse("hold", goal)
            yield from wait(.18)
            mouse("up", goal)
            yield from wait(2.6)
            assert s["hero_orders"] == 1
            followed = near(s["santa"]["pos"],goal)
            note(f"После удара выбор пуст, ЛКМ, приказов 1, Клаус {s['santa']['pos']}, цель {goal}")
    if not foundation:
        for method in ("Tab", "ПКМ", "Esc", "Стоп", "ЛКМ"):
            yield from reset()
            probe("worker")
            yield from frames(5)
            probe("key LeftShift down")
            yield
            yield from left(s["extra"]["pos"])
            probe("key LeftShift up")
            yield from frames(3)
            assert s["units"] == 2
            goal = (200,-700)
            if method != "ПКМ":
                yield from button("MoveButton")
            probe("navchange")
            yield from (right(goal) if method == "ПКМ" else left(goal))
            assert s["nav_pending"] and not s["survivor"]["route"]
            assert s["orders"] == s["extra_orders"] == 1
            if method == "Tab":
                yield from press("Tab")
                assert s["active"] == "santa"
            elif method == "Esc":
                yield from press("Escape")
            elif method == "Стоп":
                probe("button down StopButton")
                yield
                probe("button up StopButton")
                yield
                assert s["orders"] == s["extra_orders"] == 2
            assert s["nav_pending"]
            probe("hurt extra 100")
            yield from wait(.4)
            assert not s["nav_pending"] and s["units"] == 1 and not s["fighters"]
            moved_after_loss = not near(s["survivor"]["pos"], (0,-600), 1)
            note(f"Потеря рабочего до обновления пути, {method}, движение главного {moved_after_loss}")
            if method in ("Esc", "Стоп"):
                assert not moved_after_loss and not s["survivor"]["route"]
            else:
                assert moved_after_loss
                yield from until(lambda: near(s["survivor"]["pos"], goal), "Приказ главного сохранён", 2)
                assert s["orders"] == 1
    assert moved and followed, (moved, followed)
