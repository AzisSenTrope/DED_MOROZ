def screens():
    def view(screen):
        start=s["time"]
        for w,h in [(1920,1080),(1280,720)]:
            yield from resize(w,h)
            yield from frames(5)
            yield from shot(f"{screen}-{w}")
            if screen in ("shop", "bag", "tree"):
                assert s["menu"] == {"shop": 2, "bag": 1, "tree": 3}[screen]
                eye, focus = s["eye"], s["focus"]
                probe(f"screen move {w-2} {h//2}")
                yield from wait(.2)
                assert s["eye"] == eye and s["focus"] == focus
                probe(f"screen move {w//2} {h//2}")
                note(f"{screen} {w} × {h}, прокрутка заблокирована")
        assert s["time"]>start
    yield from view("yard")
    probe("warp santa -800 580")
    probe("shopping")
    probe("skills")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(4)
    yield from view("hero")
    yield from button("Shop")
    yield from frames(4)
    assert s["menu"]==2
    yield from view("shop")
    for i in [3,4,5,6,1,1]:
        yield from button(f"Buy{i}")
    assert s["purse"]==20
    yield from button("Close")
    yield from press("I")
    yield from frames(5)
    yield from button("Cell0")
    yield from button("Slot0")
    yield from view("bag")
    yield from press("Tab")
    assert s["active"]=="survivor" and not s["menu"]
    yield from press("Tab")
    for _ in range(10):
        yield from press("I")
        yield from frames(4)
        assert s["menu"]==1 and s["power"]==2
        yield from press("Escape")
        assert not s["menu"]
    note("Десять открытий и закрытий с экипировкой")
    probe("screen move 640 360")
    yield from press("SpaceBar")
    yield from frames(4)
    assert near(s["santa"]["pos"],s["focus"],1)
    yield from press("T")
    yield from frames(4)
    yield from button("Node2")
    points=s["points"]
    yield from button("Learn")
    yield from button("Learn")
    assert s["points"]==points-1
    yield from view("tree")
    orders=s["hero_orders"]
    start=s["santa"]["pos"]
    focus=s["focus"]
    probe("screen move 1277 360")
    yield from wait(.3)
    probe("screen middledown 420 300")
    yield from frames(4)
    probe("screen middlehold 720 380")
    yield from press("SpaceBar")
    note("До потери фокуса")
    probe("blur")
    yield
    note("После потери фокуса")
    assert not s["focused"]
    probe("focus")
    probe("screen middleup 720 380")
    yield from frames(3)
    assert s["focused"]
    note("Возврат фокуса")
    yield from press("Q")
    yield from left((-800,260))
    assert not s["santa"]["dash"] and s["menu"]==3 and near(s["focus"],focus,1)
    note("Проверка экрана")
    assert s["focused"]
    assert near(s["santa"]["pos"],start,1) and not s["santa"]["route"]
    yield from press("Escape")
    assert s["focused"] and not s["menu"]
    yield from left((-800,240))
    yield from until(lambda:near(s["santa"]["pos"],(-800,240),16),"Команда после Esc")
    assert s["hero_orders"]==orders+1
    note("Край, СКМ, Пробел, потеря фокуса, Esc и движение")
    yield from press("I")
    yield from frames(4)
    before=s["world"]
    yield from button("ResetButton")
    yield from until(lambda:s["world"]>before,"Сброс при открытой сумке")
    yield from frames(8)
    assert not s["menu"] and not s["power"] and not s["purse"] and s["active"]=="survivor"
