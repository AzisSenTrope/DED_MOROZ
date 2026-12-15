def rescue():
    yield from plan_button("BarracksButton")
    # Фасад к свободной линии до тотема. При начальном повороте сама казарма закрывает бросок.
    yield from press("R")
    yield from left((200,-1000))
    yield from until(lambda:structure(200,-1000) and structure(200,-1000)["complete"],"Казарма")
    yield from left((200,-1000,90))
    yield from frames(5)
    yield from button("HireButton")
    probe("warp santa 600 700")
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from frames(4)
    yield from left((600,1000))
    yield from until(lambda:s["wave"]==1,"Вход")
    deadline=s["finish_at"]
    yield from press("Tab")
    yield from until(lambda:s["fighters"]==1,"Найм")
    assert near(s["extra"]["pos"],(200,-1200))
    assert s["wave"]==1 and s["santa"]["hp"]<100 and 53<deadline-s["time"]<59
    yield from left(s["extra"]["pos"])
    yield from press("Tab")
    yield from press("T")
    yield from frames(4)
    assert s["menu"]==3
    mouse("down",s["santa"]["pos"])
    yield
    probe("hurt santa 100")
    yield from frames(3)
    assert s["active"]=="survivor" and not s["menu"] and not s["arena"] and not s["balls"]
    mouse("up",s["extra"]["pos"])
    yield from frames(3)
    assert s["units"]==1 and s["extra"]["soldier"] and structure(400,-1200)["hp"]==20
    yield from right((400,-1200,110))
    yield from until(lambda:s["finished"],"Солдат бьёт тотем")
    assert s["result"]==2 and s["extra_orders"]==1
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    assert not s["santa"]["hp"] and s["result"]==2 and not s["balls"]
    note("Найм и арена, потеря роли в дереве, один приказ солдату, итог через 61 с")
    yield from reset()
    probe("budget")
    yield from plan_button("EscapeButton")
    yield from left((0,-200))
    yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Выход")
    yield from left((0,-200,90))
    yield from frames(4)
    yield from button("Activate")
    probe("worker")
    yield from frames(4)
    assert s["exit"] and s["fighters"]==1
    probe("tie")
    yield from frames(4)
    assert s["finished"] and s["result"]==1 and s["fighters"]==1
    probe("hurt santa 10")
    yield from wait(1)
    assert s["santa"]["hp"]==100 and s["result"]==1
    note("Один шаг с гибелью главного и активацией Выхода")
