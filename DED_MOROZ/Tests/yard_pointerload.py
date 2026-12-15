# Одинаковые жесты до и после изменения. Наблюдаем CSV отдельно от проверок результата.
def pointerload():
    console("r.GPUCsvStatsEnabled 1")
    console("csvprofile start")
    yield from frames(60)
    yield from button("WallButton")
    mouse("down", (200, -800))
    yield
    mouse("hold", (200, -400))
    yield from frames(25)
    mouse("up", (200, -400))
    yield from frames(100)
    assert s["working"], s["build"]
    for _ in range(10):
        mouse("down", (310,-950,90))
        yield
        mouse("hold", (80,-260,90))
        yield
        mouse("up", (80,-260,90))
        yield from frames(3)
    yield from pan(0, 1, .28)
    yield from pan(0, -1, .28)
    yield from press("Tab")
    mouse("down", (-420,-800))
    for i in range(180):
        mouse("hold", (-470 + 130*math.sin(i/15), -800+180*math.cos(i/25)))
        yield
    mouse("up", (-420,-800))
    yield from frames(20)
    # Одинаковая дистанция контакта даже при разных конечных точках ведения.
    x,y,_ = s["survivor"]["pos"]
    probe(f"warp santa {x-160} {y}")
    yield from frames(3)
    yield from left(s["survivor"]["pos"])
    yield from until(lambda: s["survivor"]["hp"] < 100, "Контакт", 6)
    yield from frames(12)
    console("csvprofile stop")
    yield from wait(1)
    note("Ряд стен, 10 рамок, прокрутка, 180 положений мыши и удар")
