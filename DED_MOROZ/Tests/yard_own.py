# SD-02–05 и SD-10. Запуск через yard_play.py, YARD_SCENE=own.
def own():
    home = (0, -600)

    def clear_of(cells):
        x, y = s["survivor"]["pos"][:2]
        # TestCourtyard: полуширина укрепления 98 см, радиус капсулы 35 см.
        return all(math.hypot(max(abs(x - a) - 98, 0), max(abs(y - b) - 98, 0)) > 35
                   for a, b in cells)

    def confirm(kind, cells, price, picture=False):
        first = s["survivor"]["pos"] if cells[0] == home else cells[0]
        last = first if len(cells) == 1 else cells[-1]
        yield from button(kind + "Button")
        mouse("move", first)
        yield from frames(3)
        mouse("down", first)
        yield
        mouse("hold", last)
        yield from frames(3)
        preview = s.copy()
        if picture:
            yield from shot("own-preview-" + kind)
        mouse("up", last)
        yield
        assert s["tool"] == "None" and s["reserved"] == price, (s["tool"], s["notice"], s["reserved"])
        assert preview["preview_cost"] == price and not preview["preview_error"]
        assert s["materials"] == 24 - price and s["units"] == 1
        assert "подход" in s["build"] and not s["working"] and not clear_of(cells)
        assert not any(structure(*p) for p in cells)

    def complete(kind, cells, price):
        yield from confirm(kind, cells, price, len(cells) == 3 and cells[1] == home)
        start = s["time"]
        walked = False
        observed = set()
        while s["reserved"]:
            assert s["time"] - start < 10 * len(cells), (cells, s["build"], s["notice"])
            assert s["materials"] == 24 - price
            parts = [structure(*p) for p in cells]
            ready = sum(bool(p and p["complete"]) for p in parts)
            assert all(p and p["complete"] for p in parts[:ready])
            assert not any(parts[ready + 1:])
            if not parts[0] and not near(s["survivor"]["pos"], home, 20) and not clear_of(cells):
                walked = True
            assert s["working"] == bool(ready < len(parts) and parts[ready])
            if s["working"]:
                assert walked and clear_of(cells), (s["survivor"], cells)
                assert s["reserved"] == price - (price // len(cells)) * ready
                if ready not in observed:
                    observed.add(ready)
                    assert s["progress"] < .05 and s["remaining"] > 0
                    note(f"{kind}, секция {ready+1} на {cells[ready]}, строитель {s['survivor']['pos']}")
                    if len(cells) == 3 and cells[1] == home and ready == 0:
                        yield from shot("own-outside-" + kind)
            yield
        assert len(observed) == len(cells) and clear_of(cells)
        assert not s["working"] and s["materials"] == 24 - price
        for cell in cells:
            part = structure(*cell)
            assert part and part["complete"] and part["kind"] == ("IceTower" if kind == "Ice" else kind)
            if kind == "Gate":
                assert not part["open"]

    def rejected(point, reason):
        before = (s["materials"], s["reserved"], s["working"])
        yield from button("WallButton")
        mouse("move", point)
        yield from frames(3)
        assert reason in s["preview_error"].lower() and s["preview_cost"] == 3
        yield from left(point)
        assert reason in s["notice"].lower() and s["tool"] == "Wall"
        assert before == (s["materials"], s["reserved"], s["working"])
        assert not structure(*point[:2])
        note(f"Отказ «{s['notice']}», сохранены запас и резерв {before[:2]}")

    for kind, price in (("Wall", 3), ("Gate", 4), ("Tower", 5), ("Ice", 5)):
        if kind != "Wall":
            yield from reset()
        yield from complete(kind, [home], price)
    for row in ([home, (0, -400), (0, -200)], [(-200, -600), home, (200, -600)]):
        yield from reset()
        if row[1] == home:
            yield from pan(-1,0,.24)
        yield from complete("Wall", row, 9)

    for kind,price in (("Gate",12),("Tower",15),("Ice",15)):
        yield from reset()
        yield from pan(-1,0,.24)
        yield from complete(kind, [(200,-600), home, (-200,-600)], price)
        yield from reset()
        yield from complete(kind, [home, (0,-400), (0,-200)], price)

    for event in ("move", "occupied", "lost"):
        yield from reset()
        yield from confirm("Wall", [home], 3)
        if event == "move":
            yield from right((0, -880))
            yield from until(lambda: near(s["survivor"]["pos"], (0, -880)), "Выполнен новый приказ")
        elif event == "occupied":
            probe("warp santa -90 -600")
        else:
            probe("stoproute")
        yield from until(lambda: not s["reserved"], "Возврат при прерывании", 2)
        yield from wait(.8)
        assert s["materials"] == 24 and not s["reserved"] and not s["build"]
        assert not s["working"] and not structure(*home)
        note(f"Прерывание {event}, секции нет, возвращено ровно 3")

    yield from reset()
    yield from pan(-1,0,.42)
    probe("warp survivor -400 -800")
    yield from frames(3)
    yield from rejected(s["survivor"]["pos"], "защищено")

    yield from reset()
    yield from button("GateButton")
    yield from left((200, -600))
    yield from until(lambda: s["working"], "Предыдущая стройка")
    probe("warp santa -90 -600")
    yield from frames(3)
    yield from rejected(s["survivor"]["pos"], "занята")
    yield from until(lambda: structure(200, -600)["complete"], "Предыдущая стройка продолжилась")
    assert s["materials"] == 20 and not s["reserved"]

    yield from reset()
    yield from pan(-1,0,.24)
    for cell in ((0, -400), (0, -800), (-200, -600), (200, -600)):
        yield from button("WallButton")
        yield from left(cell)
        yield from until(lambda: structure(*cell) and structure(*cell)["complete"] and not s["nav_pending"],
                         f"Закрыта сторона {cell}")
    assert near(s["survivor"]["pos"], home, 5) and s["materials"] == 12
    yield from rejected(s["survivor"]["pos"], "нет подхода")
    yield from shot("own-blocked")
