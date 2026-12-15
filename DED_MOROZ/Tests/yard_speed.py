def speed():
    start = (-500, -1250)
    end = (360, start[1])
    limit = s["santa"]["speed"]
    now = s["time"]
    yield
    fps = round(1 / (s["time"] - now))
    assert fps in (30, 60)

    def prepare():
        probe(f"warp santa {start[0]} {start[1]}")
        yield from frames(3)
        yield from press("Tab")
        assert s["active"] == "santa" and s["focused"]
        assert near(s["santa"]["pos"], start, 1) and s["santa"]["velocity"] == 0

    def sample():
        # На прямой без поворотов путевая точка AI совпадает с принятым назначением.
        actor = s["santa"]
        return dict(time=s["time"], pos=actor["pos"][:2], velocity=actor["velocity"],
                    limit=actor["speed"], goal=actor["waypoint"], route=actor["route"])

    def straight(hold):
        yield from prepare()
        data = []
        name = "ведение" if hold else "клик"
        result.setdefault("motion", []).append(dict(mode=name, fps=fps, samples=data))
        begin = s["time"]
        mouse("down", (-60, start[1]) if hold else end)
        for i in range(fps):
            if hold and i:
                mouse("hold", (-60 + 420*i/fps, start[1]))
            elif i == 1:
                mouse("up", end)
            yield
            data.append(sample())
        assert abs(s["time"] - begin - 1) < .001
        assert all(r["route"] and abs(r["pos"][1] - start[1]) < 3 and
                   r["goal"][0] - r["pos"][0] > 200 and r["limit"] == limit for r in data)
        changes = sum(b["goal"][0] - a["goal"][0] > 20 for a,b in zip(data,data[1:]))
        assert changes >= 3 if hold else changes == 0
        distance = data[-1]["pos"][0] - start[0]
        note(f"{name}, {fps} Гц, 1 с, {distance:.2f} см, поправок {changes}, "
             f"скорости {[round(r['velocity']) for r in data]}")
        if hold:
            mouse("up", end)
            yield
            mouse("move", (0, -600))
        goal = data[-1]["goal"]
        yield from until(lambda: not s["santa"]["route"], "Завершение движения", 4)
        assert near(s["santa"]["pos"], goal, 25), (s["santa"],goal)
        return distance,data

    click,reference = yield from straight(False)
    yield from reset()
    follow,actual = yield from straight(True)
    assert abs(click-follow) <= .02 * click, (click,follow)
    cruise = next(i for i,row in enumerate(reference) if row["velocity"] >= limit-1)
    assert cruise < fps//2
    for data in (reference,actual):
        assert all(abs(r["velocity"] - limit) < 1 for r in data[cruise:])
        assert all(abs((b["pos"][0]-a["pos"][0])*fps-limit) < 1
                   for a,b in zip(data[cruise:],data[cruise+1:]))

    # При ожидании навигации последняя поправка переживает отпускание.
    yield from reset()
    yield from prepare()
    mouse("down", (-60, start[1]))
    yield from wait(.32)
    assert abs(s["santa"]["velocity"] - limit) < 1
    probe("navchange")
    mouse("hold", (100, start[1]))
    yield
    assert s["nav_pending"] and s["santa"]["deferred"]
    mouse("hold", end)
    yield from wait(.105)
    mouse("up", end)
    yield
    yield from until(lambda: not s["santa"]["deferred"], "Путь после обновления", .6)
    assert near(s["santa"]["waypoint"], end, 3) and abs(s["santa"]["velocity"] - limit) < 1, sample()
    yield from until(lambda: not s["santa"]["route"], "Дошёл по отложенному пути", 3)
    assert near(s["santa"]["pos"], end, 25)
    note("Последняя поправка после обновления навигации")

    yield from reset()
    yield from prepare()
    mouse("down", end)
    yield from wait(.3)
    mouse("hold", (-400, 0))
    yield from wait(.18)
    mouse("up", (-400, 0))
    yield
    assert "перекрыт" in s["notice"].lower(), s["notice"]
    assert s["santa"]["route"] and near(s["santa"]["waypoint"], end, 3)
    yield from until(lambda: not s["santa"]["route"], "Сохранён старый путь", 3)
    assert near(s["santa"]["pos"], end, 25)
    note("Недоступная поправка сохранила принятый путь")

    yield from reset()
    probe("warp santa 200 -1100")
    probe("ice")
    yield from until(lambda: s["santa"]["hp"] == 96, "Ледяное попадание", 2)
    hit = s["time"]
    probe("breakice")
    yield from prepare()
    yield from until(lambda: s["time"] - hit > .7, "Старт под замедлением")
    mouse("down", (0, start[1]))
    yield from wait(.35)
    mouse("hold", (160, start[1]))
    yield from wait(.2)
    assert near(s["santa"]["waypoint"], (160, start[1]), 3)
    while s["santa"]["speed"] < limit:
        assert abs(s["santa"]["velocity"] - limit*.6) < 1, sample()
        assert s["time"] - hit < 2.25 + 2/fps
        yield
    duration = s["time"] - hit
    assert abs(duration - 2.25) <= 2/fps, duration
    mouse("hold", end)
    yield from wait(.25)
    assert near(s["santa"]["waypoint"], end, 3)
    assert abs(s["santa"]["velocity"] - limit) < 1 and s["santa"]["hp"] == 96
    mouse("up", end)
    yield from until(lambda: not s["santa"]["route"], "Прибытие после замедления", 3)
    assert near(s["santa"]["pos"], end, 25)
    note(f"Одно попадание, замедление {duration:.3f} с, скорость вернулась без клика")
