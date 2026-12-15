def items():
    def open_store():
        yield from left((-800,800,80))
        yield from frames(5)
        assert s["menu"]==2
    def close():
        yield from press("Escape")
        yield from frames(4)
        assert not s["menu"]
    probe("warp santa -800 580")
    probe("shopping")
    yield from press("Tab")
    yield from frames(8)
    yield from open_store()
    for i in [3,4,5,6,1,1]:
        yield from button(f"Buy{i}")
    assert s["purse"]==20 and s["gold"]==12
    yield from shot(f"shop-{width}")
    yield from close()
    yield from press("I")
    yield from frames(4)
    for i,j in [(0,0),(1,1),(3,1),(5,2)]:
        yield from button(f"Cell{i}")
        yield from button(f"Slot{j}")
    assert s["maxhp"]==120 and s["santa"]["hp"]==100 and s["power"]==2 and s["bag"][3]==4
    yield from shot(f"bag-{width}")
    yield from close()
    yield from press("F")
    yield from press("F")
    assert s["santa"]["hp"]==120 and s["doses"]==1
    yield from press("I")
    yield from frames(4)
    yield from quick("Slot1")
    assert s["maxhp"]==100 and s["santa"]["hp"]==100
    yield from close()
    mouse("move",(-800,240))
    yield from press("Q")
    assert 2.9<s["santa"]["dash"]<3.21
    note("Покупка, экипировка и обмен, лечение, ограничение здоровья, оберег")
    world=s["world"]
    yield from button("ResetButton")
    yield from until(lambda:s["world"]>world,"Сброс")
    yield from wait(.5)
    probe("focus")
    probe("warp santa -800 580")
    probe("shopping")
    yield from press("Tab")
    yield from frames(5)
    yield from open_store()
    probe("wallet")
    for _ in range(61):
        yield from button("Buy1")
    assert s["doses"]==60 and s["purse"]==40
    yield from close()
    drop = next(v for v in s["structures"] if v["kind"]=="Loot")
    pos=drop["pos"][:2]+[24]
    yield from left(pos)
    yield from until(lambda:"полна" in s["notice"],"Переполнение")
    probe("hurt santa 30")
    yield from frames(2)
    yield from press("F")
    assert s["doses"]==59 and s["santa"]["hp"]==90
    yield from left(pos)
    yield from until(lambda:s["doses"]==60,"Подбор")
    assert not any(v["kind"]=="Loot" for v in s["structures"])
    note("Полная сумка 60 → 59 → 60 и предмет исчез")
