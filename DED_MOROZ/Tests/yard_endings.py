def endings():
    def reset_world():
        before=s["world"]
        yield from button("ResetButton")
        yield from until(lambda:s["world"]>before,"Сброс")
        yield from wait(.5)
        probe("focus")
        assert not s["result"] and not s["exit"] and not s["finished"] and not s["fighters"]
        assert s["active"]=="survivor" and s["materials"]==40 and s["gold"]==12 and not s["metal"]
        assert not s["respawn_at"] and not s["held"] and not s["menu"]
        assert not s["purse"] and not s["xp"] and not any(s["bag"])
        assert s["bar"]==[0,0,0,0,1,0,0,0,0,0]
    def finish(result):
        yield from until(lambda:s["finished"],"Итог",15)
        assert s["result"]==result
        yield from shot(f"result{result}")
        yield from press("Tab")
        yield from wait(.5)
        assert s["result"]==result and not s["balls"]
        note(s["hud"]["Notice"])
        yield from reset_world()
    def activate():
        probe("budget")
        yield from plan_button("EscapeButton")
        yield from left((0,-200))
        yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Стройка выхода")
        yield from left((0,-200,90))
        yield from frames(5)
        yield from button("Activate")
        deadline=s["exit"]
        assert deadline>s["time"]+9
        yield from button("Activate")
        assert s["exit"]==deadline
    yield from press("Tab")
    yield from press("I")
    yield from frames(3)
    probe("hurt santa 100")
    yield from frames(4)
    assert not s["menu"] and structure(400,-1200)["hp"]==20
    yield from right((400,-1200,110))
    yield from finish(2)
    yield from activate()
    yield from press("Tab")
    yield from left((0,-200,90))
    yield from until(lambda:not structure(0,-200),"Срыв")
    assert not s["exit"] and not s["result"]
    yield from reset_world()
    yield from activate()
    probe("variant 7")
    yield from press("Tab")
    yield from left((0,-200,90))
    yield from until(lambda:structure(0,-200)["hp"]==1,"Одна единица")
    yield from left((-400,-400))
    yield from finish(3)
    probe("worker")
    yield from press("Tab")
    yield from left(s["survivor"]["pos"])
    yield from finish(1)
    probe("hurt santa 100")
    yield from frames(4)
    probe("restrict on")
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    assert s["waiting"] and not structure(400,-1200) and not s["result"]
    probe("restrict off")
    yield from until(lambda:s["santa"]["hp"]==100,"Возврат")
    note("Пропуск срока, занятые площадки, полный возврат")
