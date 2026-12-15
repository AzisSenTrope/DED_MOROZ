def equip():
    probe("warp santa -800 580")
    probe("wallet")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(5)
    yield from button("Shop")
    for item in [2,3,4,5,6,7,8,9,10,11,12,12,13,1,1]:
        yield from button(f"Buy{item}")
    yield from press("I")
    yield from frames(10)
    assert s["preview"] and all(item in s["bag"] for item in range(1,14))
    yield from shot(f"filled-{width}")
    yield from button("Sort")
    sorted_ids=s["ids"]
    yield from button("Sort")
    assert s["ids"]==sorted_ids
    def cell(kind):
        return "Cell"+str(s["bag"].index(kind))
    yield from quick(cell(4))
    assert s["worn"][1]==4 and s["maxhp"]==110
    yield from drag(cell(5),"Slot1",False)
    yield from shot(f"replace-{width}")
    assert s["worn"][1]==4
    probe("button up Slot1")
    yield from frames(5)
    assert s["worn"][1]==5 and s["maxhp"]==120 and 4 in s["bag"]
    yield from drag("Slot1","Cell0")
    assert s["bag"][0]==5 and not s["worn"][1]
    yield from quick("Cell0")
    for slot,kind in [(0,3),(2,6),(3,7),(4,8),(5,9),(6,10),(7,11),(8,12),(9,12)]:
        yield from quick(cell(kind))
        assert s["worn"][slot]==kind and s["parts"][slot]>0, (slot,s["parts"])
    assert s["maxhp"]==139
    probe(f"button move {cell(13)}")
    yield from frames(5)
    yield from shot(f"rings-{width}")
    yield from drag(cell(13),"Slot9")
    assert s["worn"]==[3,5,6,7,8,9,10,11,12,13] and s["maxhp"]==136
    assert s["heal"]==27 and s["power"]==2 and s["strike"]==1 and abs(s["walk"]-441)<.1
    assert all(s["parts"])
    yield from frames(6)
    yield from shot(f"worn-{width}")
    before=s["worn"],s["parts"],s["ids"]
    yield from press("Escape")
    assert not s["preview"]
    yield from frames(10)
    yield from shot(f"world-{width}")
    yield from left((-800,200))
    yield from until(lambda:s["santa"]["route"],"Движение с комплектом")
    yield from frames(10)
    yield from shot(f"walk-{width}")
    yield from until(lambda:near(s["santa"]["pos"],(-800,200),20),"Подход с экипировкой")
    probe("warp survivor -800 30")
    yield from frames(4)
    yield from left(s["survivor"]["pos"])
    yield from until(lambda:s["santa"]["windup"],"Начало удара в экипировке")
    yield from shot(f"strike-{width}")
    yield from until(lambda:s["survivor"]["hp"]==87,"Бонус рукавиц")
    probe("warp survivor 0 -600")
    probe("hurt santa 500")
    yield from frames(6)
    assert s["active"]=="survivor"
    console("slomo 10")
    yield from until(lambda:s["santa"]["hp"]==136,"Возрождение",65)
    console("slomo 1")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(8)
    assert before==(s["worn"],s["parts"],s["ids"])
    yield from shot(f"return-{width}")
    yield from press("I")
    yield from frames(10)
    yield from shot(f"preview-{width}")
    assert s["preview"]
    yield from press("Escape")
    probe("skills")
    yield from press("T")
    yield from frames(6)
    yield from button("Node4")
    yield from button("Learn")
    yield from button("Bind8")
    yield from press("Escape")
    mouse("move",(-400,-900))
    yield from press("Q")
    probe("slow")
    yield from frames(4)
    assert abs(s["walk"]-315)<.1,s["walk"]
    yield from wait(2)
    assert abs(s["walk"]-264.6)<.1
    yield from wait(2)
    assert abs(s["walk"]-441)<.1
    yield from press("I")
    yield from frames(4)
    yield from quick("Slot5")
    assert not s["parts"][5] and abs(s["walk"]-420)<.1
    yield from quick("Slot8")
    assert s["maxhp"]==133 and s["worn"][9]==13 and s["parts"][9] and not s["parts"][8]
    for slot in (9,0,1,2,3,4,6,7):
        yield from quick(f"Slot{slot}")
    assert not any(s["worn"]) and not any(s["parts"]) and s["maxhp"]==100
    assert s["heal"]==20 and s["power"]==0 and s["strike"]==0
    yield from shot(f"bare-{width}")
    yield from reset()
    assert not any(s["worn"]) and not any(s["parts"]) and not s["preview"]
    note("Десять мест, парные кольца, замена, восстановление вида, скорость и сброс")
