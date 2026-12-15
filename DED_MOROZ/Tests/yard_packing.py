def packing():
    probe("warp santa -800 580")
    probe("shopping")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(5)
    yield from button("Shop")
    for item in [3,1,1,4,12]:
        yield from button(f"Buy{item}")
    yield from press("I")
    yield from frames(4)
    assert s["bag"][:6]==[3,1,1,4,0,12]
    yield from drag("Cell20","Cell30")
    assert s["bag"][10]==3 and s["ids"][30]==s["ids"][10]
    yield from drag("Cell10","Cell1")
    assert s["bag"][1]==3 and s["bag"][10]==1
    def state():
        return tuple(s[k] for k in ("bag","worn","ids","revision","purse","bar","hero_orders"))
    before=state()
    for target in ("Cell1","Cell9","Cell40","Slot2"):
        yield from drag("Cell3",target,False)
        if target=="Slot2":
            yield from shot(f"refusal-{width}")
        probe(f"button up {target}")
        yield from frames(3)
        assert before==state(), target
    note("Нижняя клетка, перекрытие, обмен, два предмета, края и неверный слот")
    probe("hurt santa 40")
    for action in ("outside","Escape","right","I","Tab","blur"):
        yield from drag("Cell2","Cell15",False)
        yield from press("F")
        if action=="right":
            yield from quick("Cell2")
        elif action=="blur":
            probe("blur")
            yield
            assert not s["dragging"]
            assert not s["focused"]
            probe("focus")
        elif action!="outside":
            yield from press(action)
        probe("screen up 150 220")
        yield from frames(4)
        assert not s["dragging"] and before==state() and s["santa"]["hp"]==60, action
        if action=="Tab":
            assert s["active"]=="survivor"
            yield from press("Tab")
        if action in ("I","Tab"):
            assert s["menu"]==0
            yield from press("I")
            yield from frames(6)
        assert s["menu"]==1,action
    note("Отмена, потеря фокуса и отсутствие команд в мир")
    yield from quick("Cell2")
    yield from quick("Cell10")
    assert s["santa"]["hp"]==80 and s["doses"]==1 and s["bag"][10]==1
    yield from press("Escape")
    probe("warp santa -800 100")
    yield from press("SpaceBar")
    yield from frames(6)
    drop=next(v for v in s["structures"] if v["kind"]=="Loot")
    yield from left(drop["pos"][:2]+[24])
    yield from press("I")
    yield from frames(4)
    yield from drag("Cell3","Cell15",False)
    yield from until(lambda:s["doses"]==2,"Подбор в пути")
    assert not s["dragging"]
    probe("button up Cell15")
    yield from frames(4)
    assert s["bag"][3]==4 and not s["bag"][15]
    note("Старая ревизия отменена после смены содержимого")
    yield from drag("Cell3","Cell15",False)
    before=state()
    probe("hurt santa 500")
    yield from frames(5)
    probe("screen up 150 220")
    yield from frames(2)
    assert not s["menu"] and not s["dragging"] and before==state()
    note("Смерть, повторное лечение")
    yield from reset()
    probe("warp santa -800 580")
    probe("wallet")
    yield from press("Tab")
    yield from frames(6)
    yield from button("Shop")
    yield from button("Buy8")
    yield from press("I")
    yield from frames(5)
    yield from drag("Cell0","Slot4",False)
    before=state()
    probe("hurt survivor 500")
    yield from until(lambda:s["finished"],"Итог во время переноса")
    probe("screen up 150 220")
    yield from frames(4)
    assert not s["dragging"] and not s["menu"] and before==state()
    note("Итог прерывает перенос")
