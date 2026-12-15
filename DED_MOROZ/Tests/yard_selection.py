def selection():
    def at(op, x, y):
        probe(f"screen {op} {round(x*width/1280)} {round(y*height/720)}")

    def box(a, b, count, label=None):
        at("down", *a)
        yield
        at("hold", *b)
        yield from frames(3)
        assert s["marquee"]
        if label:
            yield from shot(f"{label}-{width}")
        at("up", *b)
        yield from frames(3)
        assert s["units"] == count, (a, b, count, s["units"])

    yield from box((610,300),(643,340),1,"head")
    yield from box((690,397),(660,373),1,"rim")
    yield from box((600,377),(620,375),1)
    yield from box((661,356),(701,315),0)
    yield from box((670,375),(700,375),0)
    note("Голова, круг с двух сторон, пустой угол и зазор")

    probe("worker")
    probe("warp survivor 0 -620")
    probe("warp extra 0 -540")
    probe("block wall 0 -400")
    yield from frames(5)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    # Два диска шириной ~43 пикселя при расстоянии центров 30.
    yield from box((646,385),(649,362),2,"two")
    yield from left((0,-540,95))
    yield from right((0,-400,80))
    assert "Ремонт" in s["hud"]["Notice"]
    probe("damage 0 -400 2")
    yield from frames(3)
    yield from right((0,-400,80))
    yield from until(lambda:s["extra"]["pose"]=="Working" and s["held"]==1, "Ремонт")
    for x,label in [(612,"Главный"),(645,"Главный"),(650,"Рабочий")]:
        at("move",x,375)
        yield from frames(2)
        hovered=s["hover"]
        assert hovered!="None"
        if x==612:
            first=hovered
        assert (first==hovered)==(label=="Главный")
        if x==650:
            yield from shot(f"tight-{width}")
        at("down",x,375)
        yield
        at("up",x,375)
        yield from frames(2)
        assert s["units"]==1 and label in s["hud"]["Selection"], s["hud"]
    probe("key LeftShift down")
    yield
    for count in (2,1):
        at("down",645,375)
        yield
        at("up",645,375)
        yield from frames(2)
        assert s["units"]==count
    probe("key LeftShift up")
    yield
    yield from left((0,-365,80))
    assert s["selected"]=="Wall" and s["held"]==1
    yield from until(lambda:structure(0,-400)["hp"]==8, "Ремонт не прерван",12)
    note("Выбор у здания, наведение, перекрытие, Shift, сохранённый ремонт")

    yield from reset()
    probe("warp survivor -400 -600")
    yield from frames(4)
    yield from box((602,498),(642,518),1,"partial")
    yield from left((200,-870))
    assert not s["units"]
    yield from box((600,500),(675,572),1)
    yield from left((200,-870))
    assert not s["units"]
    at("down",640,556)
    yield
    at("up",640,556)
    yield from frames(3)
    assert not s["units"]
    yield from reset()
    yield from right((0,-170))
    yield from frames(4)
    start=s["survivor"]["pos"]
    mouse("down",start)
    yield from wait(.35)
    assert s["survivor"]["route"]
    mouse("up",start)
    yield from frames(2)
    assert s["units"]==1 and s["orders"]==1
    note("Край над HUD, клик в HUD, выбор движущегося при отпускании")
