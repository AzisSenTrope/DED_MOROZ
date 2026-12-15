def towns():
    def fresh():
        assert s["places"]==[0,0,0] and len(s["citizens"])==9 and s["fighters"]==0
    def visit(i):
        x,y,z=[(-2800,-7270,200),(2800,-7270,-200),(0,-4800,0)][i]
        probe(f"warp santa {x} {y+550}")
        yield from look_at(x,y)
        yield from frames(10)
        assert s["place"]==i and ["Ярмарка","Лесопилка","Пристань"][i] in s["hud"]["Objective"],s["hud"]
    def hit(i):
        target=next(p for p in s["citizens"] if p["place"]==i)
        yield from left(target["pos"])
        yield from frames(6)
        assert target["name"] in s["hud"]["TargetInfo"]
    fresh()
    people=game.get_all_actors_of_class(editor.get_game_world(),unreal.YardCharacter)
    assert len(people)==12,len(people)
    yield from press("Tab")
    for number,i in enumerate((2,0,1)):
        yield from visit(i)
        yield from wait(2.6)
        yield from shot(f"location{i}")
        yield from hit(i)
        yield from until(lambda:s["places"][i]==1,"Первый горожанин")
        yield from frames(4)
        assert s["xp"]==number*4+1 and s["purse"]==number*4
        assert "1/3" in s["hud"][f"Settlement{i}"]
        assert any(p["name"] in s["hud"]["TargetInfo"] for p in s["citizens"] if p["place"]==i)
        yield from shot(f"next{i}")
        yield from until(lambda:s["places"][i]==3,"Остальные горожане",15)
        yield from frames(6)
        assert s["xp"]==s["purse"]==(number+1)*4
        assert not s["finished"] and not s["santa"]["attack"]
        assert s["place"]==-1 and "3/3" in s["hud"][f"Settlement{i}"]
        assert "Бой +1" in s["hud"]["XPBonus"] and "Бонус +1" in s["hud"]["XPBonus"] and "+2" in s["hud"]["XPBonus"]
        assert "Горожанин" not in s["hud"].get("TargetInfo","")
        yield from shot(f"done{i}")
        probe("repeat")
        yield from wait(.5)
        note(f"{i} · одна команда, опыт {s['xp']}, золото {s['purse']}")
    yield from press("Tab")
    yield from shot("cleared")
    assert s["xp"]==s["purse"]==12 and not s["citizens"]
    yield from reset()
    fresh()
    yield from press("Tab")
    yield from visit(0)
    yield from hit(0)
    yield from until(lambda:s["places"][0]==2,"Два на ярмарке")
    yield from visit(2)
    yield from hit(2)
    yield from until(lambda:s["places"][2]==1,"Один у пристани")
    probe("hurt santa 100")
    yield from frames(4)
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    yield from frames(4)
    assert s["santa"]["hp"]==100 and s["places"]==[2,0,1] and s["xp"]==3 and not s["purse"] and len(s["citizens"])==6
    note("Независимый прогресс при возрождении")
    yield from press("Tab")
    probe("award 11")
    yield from visit(0)
    yield from hit(0)
    yield from until(lambda:s["places"][0]==3,"Завершение на максимуме")
    yield from frames(4)
    assert s["xp"]==16 and s["purse"]==4 and s["points"]==4 and s["hud"]["XPValue"]=="МАКС."
    yield from shot("maximum")
    yield from reset()
    fresh()
    probe("soldier")
    probe("warp survivor 0 -4500")
    probe("warp extra 180 -4500")
    yield from look_at(0,-4800)
    before=s["citizens"]
    probe("block tower 400 -4400")
    mouse("down",(-310,-5160))
    yield
    mouse("hold",(590,-4270))
    yield
    mouse("up",(590,-4270))
    yield from frames(5)
    assert s["units"]==2
    yield from right((30,-4170))
    yield from wait(2)
    assert s["citizens"]==before and not s["balls"]
    probe("damage 400 -4400 8")
    probe("warp survivor 0 -4500")
    probe("warp extra 750 -4100")
    probe("hurt survivor 99")
    yield from press("Tab")
    yield from visit(2)
    yield from left(s["survivor"]["pos"])
    yield from until(lambda:s["finished"],"Победа",16)
    assert s["result"]==1 and s["places"]==[0,0,0] and s["xp"]==1
    note("Горожане остались вне группы, победа без заданий")
