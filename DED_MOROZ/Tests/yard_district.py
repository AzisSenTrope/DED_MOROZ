def district():
    world = editor.get_game_world()
    nav = unreal.NavigationSystemV1
    vec = unreal.Vector
    for x in (-4400,4400):
        for y in (-9400,2600):
            p = nav.project_point_to_navigation(world,vec(x,y,0),None,None,vec(45,45,150))
            assert p and near([p.x,p.y],(x,y)), (x,y,p)
    note("Recast углы")
    yield from frames(1)

    for point in [(0,-1800),(1400,-1200),(0,1800),(-1400,0)]:
        path=nav.find_path_to_location_synchronously(world,vec(0,-600,0),vec(*point,0))
        assert path and path.is_valid() and not path.is_partial(),point
    path=nav.find_path_to_location_synchronously(world,vec(0,2500,0),vec(0,3400,0))
    assert not path or path.is_partial() or not path.is_valid()
    note("Стыки проходимы, до арены пути нет")
    yield from pan(1,0,3.3)
    yield from pan(0,-1,1.3)
    yield from right((2800,-1800))
    yield from until(lambda:near(s["survivor"]["pos"],(2800,-1800)), "Стык",15)
    yield from plan_button("HeadquartersButton")
    yield from left((2600,-2000))
    yield from until(lambda:structure(2600,-2000) and structure(2600,-2000)["complete"],"Штаб")
    yield from left((2600,-2000,90))
    yield from frames(5)
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==1,"Рабочий")
    # У фасада рабочего закрывает нижняя панель. Переносим обзор к месту выпуска.
    yield from look_at(2600,-1800)
    yield from left(s["extra"]["pos"])
    yield from frames(4)
    assert s["units"]==1
    yield from right((3200,-1800,80))
    yield from until(lambda:s["extra"]["wood"]==4,"Груз")
    yield from until(lambda:s["materials"]==34,"Сдача")
    yield from button("StopButton")
    yield from shot("district")
    yield from pan(1,0,2.4)
    yield from plan_button("WallButton")
    for x in (4540,4400):
        mouse("down",(4200,-1800))
        yield
        mouse("hold",(x,-1800))
        yield from frames(4)
        mouse("up",(x,-1800))
        yield from frames(4)
        if x==4540:
            assert s["materials"]==34 and not s["held"] and not structure(4200,-1800)
        else:
            assert s["materials"]==28
            yield from until(lambda:structure(4400,-1800) and structure(4400,-1800)["complete"],"Дальний ряд",20)
    note("Ряд до границы, за пределами отказ без трат")
    for x,seconds in [(4500,0),(-4500,11)]:
        if seconds: yield from pan(-1,0,seconds)
        for y in (2700,-9500):
            yield from pan(0,y,14)
            assert near(s["focus"],(x,y),1)
    note("Четыре угла камеры")
    yield from reset()
    assert not structure(4200,-1800) and not structure(2600,-2000)
