def timeout():
    probe("arenahealth")
    probe("warp santa 600 700")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(3)
    yield from left((600,1000))
    yield from until(lambda:s["arena"],"Арена")
    assert s["wave"]==1
    yield from wait(.5)
    yield from press("SpaceBar")
    yield from frames(3)
    yield from left(s["wave0"]["pos"])
    yield from until(lambda:s["kills"]==1,"Награда ожидает конца попытки")
    assert s["purse"]==0 and s["xp"]==1
    # Явное движение останавливает автопереход до конца попытки.
    yield from press("SpaceBar")
    yield from frames(3)
    yield from left((0,4100))
    assert not s["santa"]["attack"]
    yield from press("Tab")
    console("slomo 10")
    while s["arena"]:
        assert s["time"]<65
        yield
    console("slomo 1")
    assert not s["kills"] and s["xp"]==1 and not s["wave"] and not s["purse"] and not s["balls"] and s["time"]>=60
    assert s["santa"]["hp"]>0 and near(s["santa"]["pos"],(600,600))
