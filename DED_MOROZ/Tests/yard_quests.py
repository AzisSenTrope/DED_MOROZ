def quests():
    def loot():
        return [v for v in s["structures"] if v["kind"]=="Loot"]
    def target(key):
        yield from press("SpaceBar")
        yield from frames(3)
        yield from left(s[key]["pos"])
    def enter():
        yield from press("SpaceBar")
        yield from frames(3)
        yield from left((600,1000))
        yield from until(lambda:s["wave"]==1,"Вход")
        assert not s["kills"] and 59<s["finish_at"]-s["time"]<=60
        yield from wait(.5)
    def wave(number):
        for count in (2,1):
            yield from target("wave0")
            yield from until(lambda:s["wave"]!=number or (count==2 and not s.get("wave1")),"Победа над врагом")
        note(f"Волна {number} пройдена")
    def approach():
        yield from press("SpaceBar")
        yield from frames(3)
        yield from left((0,450))
        yield from until(lambda:s["santa"]["pos"][1]>250,"Переход")
        yield from press("SpaceBar")
        yield from frames(4)
    yield from press("Tab")
    yield from left((-200,-1000,90))
    yield from until(lambda:not s["music"],"Музыка")
    assert s["purse"]==4 and s["xp"]==1 and len(loot())==1
    yield from left((0,-250))
    yield from wait(2)
    yield from approach()
    yield from target("guard")
    yield from until(lambda:s["purse"]==6,"Страж")
    yield from press("SpaceBar")
    yield from frames(4)
    yield from left((200,1200,90))
    yield from until(lambda:s["purse"]==10,"Объект")
    assert s["gold"]==12 and s["xp"]==3 and len(loot())==3
    note("Два задания, страж и 3 предмета")
    yield from enter()
    yield from press("Tab")
    before=s["santa"]["hp"]
    yield from until(lambda:s["santa"]["hp"]<before,"Атака волны при Tab")
    assert s["santa"]["hp"]<before and s["wave"]==1
    yield from press("Tab")
    yield from wave(1)
    assert s["xp"]==5
    probe("hurt santa 100")
    yield from frames(4)
    assert s["xp"]==5 and not s["arena"] and not s["kills"] and s["purse"]==10 and s["active"]=="survivor"
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    yield from frames(6)
    yield from press("Tab")
    yield from approach()
    for gold,xp in ((18,12),(22,16)):
        yield from enter()
        yield from wave(1)
        yield from shot(f"archer{gold}")
        if gold==22:
            probe("restrict on")
        yield from wave(2)
        if gold==18:
            yield from frames(3)
            assert "+4" in s["hud"]["XPBonus"] and "+3" in s["hud"]["XPBonus"]
            yield from shot("arenaXP")
        if gold==22:
            assert s["waiting"] and s["active"]=="survivor" and len(loot())==4
            yield from press("Tab")
            yield from wait(.5)
            assert s["active"]=="survivor" and s["waiting"] and s["purse"]==22 and len(loot())==4
            probe("restrict off")
            yield from until(lambda:not s["waiting"],"Дождались выхода")
            assert len(loot())==5 and s["purse"]==22
            yield from press("Tab")
            assert s["active"]=="santa"
            note("Отложенная награда за повтор, одна выдача после освобождения выхода")
        assert s["purse"]==gold and s["xp"]==xp and not s["arena"] and not s["balls"]
        note(f"Успех · золото {gold}, опыт {xp}")
    assert len(loot())==5
