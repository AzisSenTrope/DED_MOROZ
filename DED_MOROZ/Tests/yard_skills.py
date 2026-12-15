def skills():
    yield from plan_button("WallButton")
    yield from left((0,-200))
    yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Стена")
    probe("warp santa -200 -200")
    probe("skills")
    yield from press("Tab")
    yield from press("T")
    yield from frames(5)
    assert s["menu"]==3
    for node,key in [(2,0),(6,8),(3,1),(4,9)]:
        yield from button(f"Node{node}")
        yield from button("Learn")
        yield from button(f"Bind{key}")
        assert s["bar"][key]==node
    assert not s["points"]
    yield from shot(f"tree-{width}")
    yield from press("Escape")
    mouse("move",(0,-200,90))
    yield from press("One")
    assert s["santa"]["windup"]
    yield from press("One")
    assert "восстанавливается" in s["notice"]
    yield from until(lambda:structure(0,-200)["hp"]==3,"Тяжёлый")
    yield from left((0,-200,90))
    yield from until(lambda:not structure(0,-200),"Обычный с осадой")
    yield from wait(.5)
    mouse("move",(-200,-800))
    yield from press("Q")
    assert s["santa"]["speed"]==504
    yield from press("T")
    yield from frames(3)
    yield from button("Node1")
    yield from button("Bind0")
    yield from press("Escape")
    assert s["bar"][0]==1 and not s["bar"][4]
    before=s["santa"]["pos"]
    mouse("move",(-200,-300))
    yield from press("One")
    assert near(before,s["santa"]["pos"],5) and s["santa"]["dash"]>0
    yield from wait(2)
    assert s["santa"]["speed"]==420
    probe("warp survivor -200 -500")
    yield from frames(5)
    yield from press("Two")
    yield from frames(5)
    yield from shot("nova")
    yield from until(lambda:s["survivor"]["hp"]==88,"Удар по площади")
    note("Осадная пассивка +1, тяжёлый 5, обычный 3, перенос рывка, ускорение и площадь")
