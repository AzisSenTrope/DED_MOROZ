def race():
    probe("warp santa -800 1200")
    probe("economy")
    yield from wait(.5)
    for k in ("extra","extra2"):
        yield from left(s[k]["pos"])
        yield from frames(3)
        assert "Рабочий" in s["hud"]["Selection"]
        yield from right((800,-1000,60))
    yield from until(lambda:any(s[k]["metal"] for k in ("extra","extra2")),"Подбор")
    winner = "extra" if s["extra"]["metal"] else "extra2"
    assert s["extra"]["metal"]+s["extra2"]["metal"]==1 and s["metal"]==0
    yield from left(s[winner]["pos"])
    yield from frames(3)
    yield from button("HoldButton")
    yield from wait(1)
    assert s[winner]["metal"]==1 and s["metal"]==0
    yield from right((200,-1000,90))
    yield from until(lambda:s["metal"]==1,"Доставка")
    assert s["extra"]["metal"]+s["extra2"]["metal"]==0 and not structure(800,-1000)["left"]
    note("Один груз, удержание, ПКМ в штаб, одна сдача")
    # Остановить ожидающего, чтобы проверить пополнение без немедленного подбора.
    other="extra" if winner=="extra2" else "extra2"
    yield from until(lambda:s[other]["waiting"],"Ожидание у пустой точки")
    yield from left(s[other]["pos"])
    yield from frames(5)
    yield from button("StopButton")
    assert not s[other]["waiting"] and "source" not in s[other]
    probe("budget")
    yield from left((0,-200,90))
    yield from frames(4)
    assert structure(200,-400)["hp"]==6 and abs(structure(400,-600)["factor"]-.6)<.01
    yield from button("Strength")
    yield from button("Frost")
    yield from until(lambda:structure(200,-400)["max"]==12,"Усиление")
    assert structure(200,-400)["hp"]==10
    yield from until(lambda:abs(structure(400,-600)["factor"]-.5)<.01,"Лёд")
    assert structure(800,-1000)["left"]==1
    probe("damage 0 -200 8")
    yield from wait(.5)
    yield from left(s["survivor"]["pos"])
    yield from frames(4)
    for kind,x in [("Wall",0),("Ice",-400)]:
        yield from plan_button(kind+"Button")
        yield from left((x,-200))
        yield from until(lambda:structure(x,-200) and structure(x,-200)["complete"],kind,14)
    assert structure(0,-200)["hp"]==12 and abs(structure(-400,-200)["factor"]-.5)<.01
    note("Старые ворота 6/8 → 10/12, новая стена 12, скорость 60% → 50% до и после сноса")
