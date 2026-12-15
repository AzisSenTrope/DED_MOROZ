def bindings():
    yield from press("Tab")
    starter=s["bar"]
    yield from press("T")
    yield from frames(5)
    probe("button move Node6")
    yield from frames(3)
    yield from shot(f"locked-{width}")
    probe("button down Node6")
    yield
    probe("button hold Bind8")
    yield from frames(3)
    assert not s["dragging"]
    probe("button up Bind8")
    yield from frames(2)
    assert s["bar"]==starter
    yield from button("Close")
    assert not s["menu"]
    probe("skills")
    yield from press("T")
    yield from frames(4)
    for node in [2,4,6]:
        yield from button(f"Node{node}")
        yield from button("Learn")
        if node==2:
            yield from button("Bind0")
    assert s["points"]==1 and s["bar"][0]==2
    yield from drag("Node6","Bind8")
    assert s["bar"][8]==6
    yield from drag("Node4","Bind9")
    assert s["bar"][9]==4
    yield from press("Escape")
    mouse("move",(-400,-900))
    yield from press("Q")
    until_dash=s["time"]+s["santa"]["dash"]
    assert s["santa"]["dash"]>3
    yield from press("T")
    yield from frames(4)
    yield from drag("Bind4","Bind0",False)
    yield from shot(f"active-{width}")
    probe("button up Bind0")
    yield from frames(5)
    assert s["bar"][:8]==[1]+[0]*7
    assert abs(until_dash-s["time"]-s["santa"]["dash"])<.05
    yield from drag("Bind9","Bind8",False)
    yield from shot(f"passive-{width}")
    probe("button up Bind8")
    yield from frames(4)
    assert s["bar"][8:]==[4,0]
    yield from press("Escape")
    pos=s["santa"]["pos"]
    mouse("move",(-300,-400))
    yield from press("One")
    assert near(s["santa"]["pos"],pos,2) and s["santa"]["dash"]>0
    note("Своя готовность, два способа назначения и вытеснение")
    yield from press("T")
    yield from frames(5)
    before=s["bar"],s["points"],s["hero_orders"],s["purse"]
    for source,target in (("Bind8","Bind1"),("Node1","Bind8")):
        yield from drag(source,target)
        assert before==(s["bar"],s["points"],s["hero_orders"],s["purse"])
        for action in ("Escape","right","outside","blur","T","Tab"):
            yield from drag(source,"Bind9" if source=="Bind8" else "Bind2",False)
            yield from press("One")
            if action=="right":
                yield from quick("Bind2")
            elif action=="blur":
                probe("blur")
                yield
                assert not s["focused"] and not s["dragging"]
                probe("focus")
            elif action!="outside":
                yield from press(action)
            probe("screen up 150 220")
            yield from frames(3)
            assert not s["dragging"] and before==(s["bar"],s["points"],s["hero_orders"],s["purse"]),action
            if action=="Tab":
                assert s["active"]=="survivor"
                yield from press("Tab")
            if action in ("T","Tab"):
                assert not s["menu"]
                yield from press("T")
                yield from frames(5)
            assert s["menu"]==3 and s["focused"]
    for w,h in [(1920,1080),(1280,720)]:
        yield from resize(w,h)
        yield from frames(5)
        yield from drag("Node6","Bind9",False)
        yield from shot(f"holding-{w}")
        probe("button up Bind9")
        yield from frames(4)
        assert s["bar"][9]==6
        yield from button("Bind9")
        assert not s["bar"][9]
    note("Неверный тип, отмена двух типов, смена размеров и снятие")
    yield from drag("Node2","Bind2",False)
    probe("hurt santa 500")
    yield from frames(4)
    probe("screen up 150 220")
    yield from frames(3)
    assert not s["dragging"] and not s["menu"] and before==(s["bar"],s["points"],s["hero_orders"],s["purse"])
    yield from reset()
    yield from press("Tab")
    yield from press("T")
    yield from frames(5)
    yield from drag("Bind4","Bind1",False)
    probe("hurt survivor 500")
    yield from until(lambda:s["finished"],"Итог во время переноса")
    probe("screen up 150 220")
    yield from frames(4)
    assert not s["menu"] and not s["dragging"] and s["bar"]==starter
    yield from reset()
    note("Выбытие, итог и сброс")
