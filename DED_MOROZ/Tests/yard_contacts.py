def contacts():
    def setup():
        yield from plan_button("WallButton")
        yield from left((0,-200))
        yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Стена")
        yield from until(lambda:not s["nav_pending"],"Сеть")
        probe("warp santa -200 -200")
        yield from press("Tab")
        probe("fullbar")
        yield from frames(5)
        mouse("move",(0,-200,90))
    yield from setup()
    probe("damage 0 -200 6")
    yield from left((0,-200,90))
    yield from until(lambda:s["santa"]["windup"],"Базовый замах")
    yield from press("One")
    yield from until(lambda:not structure(0,-200),"Стена разрушена")
    yield from until(lambda:"здание" in s["notice"],"Отказ без цели")
    assert "Готово" in s["hud"]["Key0"]
    yield from reset()
    yield from setup()
    yield from press("One")
    assert s["santa"]["windup"]
    probe("damage 0 -200 8")
    yield from wait(.9)
    assert "с" in s["hud"]["Key0"] and not s["santa"]["windup"]
    note("Исчезновение до старта и на замахе")
    yield from reset()
    yield from setup()
    probe("worker")
    probe("warp survivor 135 -200")
    probe("warp santa -135 -200")
    yield from frames(4)
    yield from press("Two")
    yield from wait(.7)
    assert s["survivor"]["hp"]==s["extra"]["hp"]==100 and structure(0,-200)["hp"]==8
    mouse("move",(400,-200))
    yield from press("Q")
    assert s["santa"]["pos"][0]<-95 and s["santa"]["speed"]==420
    note("Защита стеной от площади и рывка, дальняя цель цела")
    yield from reset()
    probe("skills")
    yield from press("Tab")
    yield from press("T")
    yield from frames(4)
    for node in [3,5]:
        yield from button(f"Node{node}")
        yield from button("Learn")
    yield from button("Bind8")
    yield from press("Escape")
    assert s["bar"][8]==5
    for hp,expected in [(96,1.125),(92,2.25)]:
        probe("warp santa 200 -1100")
        probe("ice")
        yield from until(lambda:s["santa"]["hp"]==hp,"Попадание",2)
        hit=s["time"]
        probe("breakice")
        assert s["santa"]["speed"]==252
        yield from until(lambda:s["santa"]["speed"]==420,"Скорость",3)
        duration=s["time"]-hit
        assert abs(duration-expected)<.04
        note(f"Замедление до 252 на {duration:.3f} с")
        if hp==96:
            yield from press("T")
            yield from frames(4)
            yield from button("Bind8")
            yield from press("Escape")
            assert not s["bar"][8]
