def thicket():
    workers = ["extra"]+[f"extra{i}" for i in range(2,9)]
    probe("budget")
    probe("warp survivor 1200 800")
    yield from look_at(1450,900)
    yield from plan_button("HeadquartersButton")
    for _ in range(2):
        yield from press("R")
    yield from left((1600,600))
    def base():
        return structure(1600,600)
    yield from until(lambda:base() and base()["complete"],"Штаб фасадом к гряде")
    yield from left((1600,600,90))
    yield from frames(5)
    yield from look_at(2700,1700)
    yield from right((3200,1800,70))
    assert base()["flag"]=="Tree"
    yield from shot("edge")
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==1,"Свободный выход")
    assert s["extra"]["pos"][0]<1700 and "source" in s["extra"]
    yield from look_at(1600,850)
    yield from until(lambda:s["extra"]["pos"][0]>1900,"Вход рабочего")
    yield from until(lambda:s["extra"]["wood"]==4,"Срублено")
    yield from until(lambda:s["materials"]==144,"Первая доставка",16)
    yield from left(s["extra"]["pos"])
    yield from frames(3)
    yield from button("StopButton")
    yield from left((1600,600,90))
    yield from frames(5)
    yield from button("ClearRally")
    yield from look_at(1150,1100)
    yield from right((1200,1100))
    assert base()["flag"]=="None" and near(base()["rally"],(1200,1100))
    for _ in range(7):
        yield from button("HireButton")
    yield from until(lambda:s["fighters"]==8,"Выпуск восьми",28)
    yield from look_at(1300,950)
    mouse("down",(1900,260,50))
    yield
    mouse("hold",(950,1600,50))
    yield
    mouse("up",(950,1600,50))
    yield from frames(5)
    assert s["units"]==9,s["units"]
    yield from look_at(2750,1500)
    probe("warp santa 2850 1000")
    yield from right((3200,1800,70))
    yield from press("Tab")
    yield from look_at(1300,1000)
    yield from left((900,1200))
    assert s["hero_orders"]==1
    yield from press("Tab")
    yield from look_at(1900,1100)
    yield from shot("passing")
    yield from until(lambda:near(s["santa"]["pos"],(900,1200)),"Встречный проход Клауса",20)
    yield from until(lambda:s["materials"]==186,"Все 60 дерева с опушки",90)
    yield from wait(6)
    assert all(not s[k]["wood"] and "source" not in s[k] for k in workers)
    yield from look_at(1600,700)
    yield from left((1600,600,90))
    yield from frames(5)
    yield from look_at(3000,1700)
    yield from shot("exhausted")
    old = base()["rally"]
    yield from right((3000,2000))
    assert base()["rally"]==old
    nav, vec = unreal.NavigationSystemV1, unreal.Vector
    assert not nav.project_point_to_navigation(editor.get_game_world(),vec(3000,2000,0),None,None,vec(20,20,90))
    note("Выход при закрытом фасаде, встречное движение и 15 ходок, после рубки чаща на месте")
