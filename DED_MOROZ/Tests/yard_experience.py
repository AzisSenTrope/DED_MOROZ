def experience():
    probe("warp survivor 1600 -600")
    probe("worker")
    probe("hurt extra 99")
    yield from press("Tab")
    yield from frames(5)
    yield from left(s["extra"]["pos"])
    yield from until(lambda:not s["fighters"],"Клаус добил рабочего")
    assert s["xp"]==1 and not s["points"] and not s["purse"],s["xp"]
    yield from shot("worker")
    probe("soldier")
    probe("hurt extra 99")
    yield from frames(4)
    assert s["extra"]["soldier"]
    yield from left(s["extra"]["pos"])
    yield from until(lambda:not s["fighters"],"Клаус добил солдата")
    assert s["xp"]==2 and s["points"]==1 and not s["purse"]
    probe("worker")
    probe("remove")
    yield from frames(3)
    assert s["xp"]==2
    probe("warp survivor 0 -500")
    probe("hurt survivor 99")
    yield from frames(3)
    yield from left(s["survivor"]["pos"])
    yield from until(lambda:s["finished"],"Победа")
    assert s["xp"]==3 and s["result"]==1
    yield from frames(5)
    assert "ПОБЕДИЛ" in s["hud"]["Notice"]
    note("Найм, техническое удаление, главный, итог")

    yield from reset()
    yield from press("Tab")
    probe("award 1")
    yield from frames(3)
    assert s["xp"]==1 and not s["points"]
    probe("award 4")
    yield from frames(5)
    assert s["xp"]==5 and s["points"]==2
    assert s["hud"]["HeroRank"]=="3" and s["hud"]["XPValue"]=="0 / 4"
    yield from shot("level")
    for xp in [9,14,15]:
        probe(f"award {xp-s['xp']}")
        yield from frames(3)
        assert s["xp"]==xp and s["points"]==(3 if xp==9 else 4)
    assert s["hud"]["XPValue"]=="МАКС."
    note("1 → 5 за один раз, 9, 14, 15, максимум")
    yield from reset()
    yield from press("Tab")
    probe("crowd")
    probe("fullbar")
    yield from frames(4)
    yield from press("Two")
    yield from until(lambda:s["fighters"]==0,"Две цели за удар")
    probe("repeat")
    yield from frames(3)
    assert s["xp"]==2 and s["points"]==1 and s["survivor"]["hp"]==88
    assert "+2" in s["hud"]["XPBonus"]
    yield from shot("nova")
    note("Две смерти и одно ранение, повторный контакт без награды")
