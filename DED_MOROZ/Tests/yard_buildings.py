def buildings():
    def center(x,y):
        return (x,y,90)
    def shift(p):
        probe("key LeftShift down")
        yield
        yield from left(p)
        probe("key LeftShift up")
        yield
    def box(a,b):
        mouse("down",a)
        yield
        mouse("hold",b)
        yield
        mouse("up",b)
        yield from frames(3)
    def selected(*kinds):
        assert sorted(s["buildings"]) == sorted(kinds), (s["buildings"],kinds)
        assert not s["units"] and "WallButton" not in s["hud"]
        if len(kinds)>1:
            assert str(len(kinds)) in s["hud"]["Selection"] and "ToggleButton" not in s["hud"]
    probe("forts")
    yield from frames(5)
    tower, gate, ice = center(200,-800),center(200,-600),center(200,-400)
    yield from left(gate)
    selected("Gate")
    assert s["hud"]["ToggleButton"]
    yield from shift(ice)
    selected("Gate","IceTower")
    yield from shift(ice)
    selected("Gate")
    assert s["hud"]["ToggleButton"]
    yield from box((320,-940,0),(90,-250,0))
    selected("Gate","IceTower","Tower")
    yield from shot(f"forts-{width}")
    for p in (tower,s["santa"]["pos"],(-250,-750)):
        yield from right(p)
    assert not s["orders"]
    yield from left((0,-1200))
    selected()
    yield from left(tower)
    selected("Tower")
    probe(f"mouse double {tower[0]} {tower[1]} 90")
    yield
    mouse("up",tower)
    yield from frames(2)
    selected("Tower","Tower")
    yield from shot(f"double-{width}")
    yield from pan(0,1,1.3)
    selected("Tower","Tower")
    yield from press("SpaceBar")
    yield from frames(3)
    yield from left(ice)
    yield from left(ice)
    selected("IceTower","IceTower")
    probe("breakice")
    yield from frames(3)
    selected("IceTower")
    yield from left(tower)
    yield from press("Tab")
    yield from press("Tab")
    yield from left(tower)
    selected("Tower")
    probe("blur")
    yield from frames(2)
    probe("focus")
    yield from left(tower)
    selected("Tower")
    yield from shift(s["survivor"]["pos"])
    assert s["units"] == 1 and not s["buildings"]
    yield from shift(tower)
    selected("Tower")
    yield from button("FighterButton")
    yield from left(tower)
    selected("Tower")
    yield from box((360,-1130,0),(-300,-250,0))
    assert s["units"] == 2 and not s["buildings"]
    yield from press("Tab")
    yield from press("Tab")
    assert s["units"] == 2 and not s["buildings"]
    note("Рамка, Shift, обе башни, исключение за краем, снятие, потеря и смена роли")
