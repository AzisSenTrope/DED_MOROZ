def hiring():
    def build(kind,x,y):
        yield from plan_button(kind+"Button")
        yield from left((x,y))
        yield from until(lambda: structure(x,y) and structure(x,y)["complete"],kind,14)
        yield from until(lambda:not s["nav_pending"],"Сеть")
        yield from left((x,y,90))
        yield from frames(5)
        assert s["selected"]==kind, s["selected"]

    def select(pos):
        yield from left(pos)
        yield from frames(4)

    yield from build("Headquarters",200,-1000)
    yield from right((-300,-1300))
    for x,y in [(200,-800),(0,-1000),(400,-1000)]:
        probe(f"block wall {x} {y}")
    probe("warp santa 200 -1200")
    yield from button("HireButton")
    yield from wait(3.5)
    assert not s["fighters"] and "занят" in s["hud"]["Status"],s["hud"]
    probe("warp santa -800 -1200")
    yield from until(lambda:s["fighters"]==1 and near(s["extra"]["pos"],(-300,-1300)), "Сбор")
    assert s["materials"]==30 and s["gold"]==10
    note("Выход занят, рабочий дождался освобождения и дошёл до точки сбора")
    for x,y in [(200,-800),(0,-1000),(400,-1000)]:
        probe(f"damage {x} {y} 8")
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from select(s["survivor"]["pos"])
    yield from right((0,-500))
    yield from until(lambda:near(s["survivor"]["pos"],(0,-500)),"Возврат")
    exec(compile((project/"Tests/yard_construction.py").read_text(encoding="utf-8"),"construction","exec"),globals())
    yield from construction()
    yield from select(s["survivor"]["pos"])
    yield from build("Barracks",-400,-600)
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==2,"Солдат")
    # Выпуск со стороны −X может попасть под нижнюю панель.
    yield from pan(-1,0,.33)
    yield from select(s["extra"]["pos"])
    probe("key LeftShift down")
    yield
    yield from select(s["extra2"]["pos"])
    probe("key LeftShift up")
    yield
    assert s["units"]==2
    yield from shot(f"group-{width}")
    probe("key LeftControl down")
    yield
    yield from press("One")
    probe("key LeftControl up")
    yield
    yield from button("HoldButton")
    assert s["extra"]["hold"] and s["extra2"]["hold"]
    pos=s["extra2"]["pos"]
    yield from button("Portrait0")
    assert "Рабочий" in s["hud"]["Selection"]
    yield from press("One")
    assert s["units"]==2
    probe("warp santa -400 -1200")
    yield from until(lambda:s["santa"]["hp"]<100,"Автоатака")
    probe("warp santa 600 1200")
    yield from wait(1)
    n=s["extra2"]["throws"]
    yield from wait(2)
    assert s["extra2"]["throws"]==n and near(pos,s["extra2"]["pos"],4)
    probe("remove")
    yield from frames(4)
    yield from press("One")
    assert s["units"]==1 and "Солдат" in s["hud"]["Selection"]
    note("Ctrl+1, плитка, вызов, автоатака без погони, вызов после потери рабочего")
