def woodland():
    world = editor.get_game_world()
    nav, vec = unreal.NavigationSystemV1, unreal.Vector
    def route(a,b):
        path = nav.find_path_to_location_synchronously(world,vec(*a),vec(*b))
        assert path and path.is_valid() and not path.is_partial(),(a,b)
        assert math.dist((path.path_points[-1].x,path.path_points[-1].y),b[:2])<45,(a,b,list(path.path_points))
        return path.path_points

    starts = [(0,-600,0),(-400,-400,0)]
    sites = [(2800,-3000,200),(-2800,-3000,-200),(2800,-6800,-200),(-2800,-6800,200),
             (2800,1000,0),(-2600,1000,0),(2600,-5000,0),(-2600,-5000,0),(0,-8200,0),(0,-2800,0)]
    blocked=[]
    for item in s["structures"]:
        if item["kind"] not in ("Tree","Scrap"):
            continue
        x,y,z = item["pos"]
        for i in range(8):
            angle = i*math.pi/4
            at = vec(x+150*math.cos(angle),y+150*math.sin(angle),z)
            near_edge = nav.project_point_to_navigation(world,at,None,None,vec(20,20,90))
            if near_edge:
                path = nav.find_path_to_location_synchronously(world,vec(*starts[0]),near_edge)
                if path and path.is_valid() and not path.is_partial():
                    break
        else:
            blocked.append((x,y))
    assert not blocked, ("Нет подхода",blocked)
    note("Все 32 дерева и 12 точек металла доступны с дороги")
    for x,y,z in sites:
        for sign in (-1,1):
            port = (x+sign*(1600 if z else 600),y,0)
            for a in starts:
                route(a,port)
                route(port,a)
            for a,b in [(port,(x,y,z)),((x,y,z),port)]:
                points = route(a,b)
                # Отдельные вершины пути смещены от оси пандуса. Путь должен целиком остаться внутри проезда.
                assert all(abs(p.y-y)<(300 if z else 100) for p in points),(a,b,list(points))
        note(f"Два сквозных подхода {x} {y}")
    for point in [(600,1000,0),(-400,-800,0),(600,600,0),(600,200,0),(400,-1200,0),(-200,-800,0),
                  (-800,600,0),(0,1000,0),(200,1000,0),(-2800,-7100,200),(2800,-7100,-200),(0,-4600,0)]:
        for a in starts:
            route(a,point)
            route(point,a)
    note("Арена, резервные точки, тотем, музыка, лавка, страж, башня и поселения")
    for x,y,z in sites:
        low = y if z else y-400
        probe(f"warp survivor {x+600} {y}")
        yield from look_at(x-190,low+400)
        for off in (-400,-200,0,200,400):
            yield from plan_button("WallButton")
            mouse("down",(x+off,low,z))
            yield
            mouse("hold",(x+off,low+800,z))
            yield from frames(5)
            assert not s["preview_error"] and s["preview_cost"]==15,(x,y,off,s["preview_error"],s["preview_cost"])
            yield from press("Escape")
            mouse("up",(x+off,low+800,z))
            yield from frames(5)
            yield from press("Escape")
        note(f"Свободны все 25 клеток {x} {y}")
    yield from reset()
    probe("warp survivor 1400 1000")
    yield from look_at(1650,1000)
    for y in (600,1400):
        before = s["materials"]
        yield from plan_button("WallButton")
        mouse("down",(1400,y))
        yield
        mouse("hold",(1800,y))
        yield from frames(5)
        assert "занята" in s["preview_error"] and s["preview_cost"]==9,s["preview_error"]
        yield from shot(f"refusal{y}")
        mouse("up",(1800,y))
        yield from frames(4)
        assert not s["held"] and s["materials"]==before and not structure(1400,y)
        yield from press("Escape")
        yield from press("Escape")
    note("Ряд в лес и камень, отказ без трат")

    world = editor.get_game_world()
    for x,y in [(9,3),(9,7)]:
        assert not nav.project_point_to_navigation(world,vec(x*200,y*200,0),None,None,vec(20,20,90)), (x,y,"Тропа сквозь чащу или скалу")
    def check_pass(blocked):
        path=nav.find_path_to_location_synchronously(world,vec(1200,1000,0),vec(2600,1000,0))
        assert path and path.is_valid() and not path.is_partial()
        points=path.path_points
        assert (max(abs(p.y-1000) for p in points)>300)==blocked,points
        note(f"Обход стены {blocked}")
    check_pass(False)
    for y in (800,1000,1200):
        probe(f"block wall 1800 {y}")
    yield from frames(10)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    check_pass(True)
    for y in (800,1000,1200):
        probe(f"damage 1800 {y} 8")
    yield from frames(10)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    check_pass(False)

    for y,dy in [(600,160),(1400,-160)]:
        yield from reset()
        probe(f"warp santa 1640 {y}")
        probe(f"warp survivor 1840 {y+dy}")
        yield from press("Tab")
        yield from look_at(1840,1000)
        probe("fullbar")
        yield from press("Two")
        yield from wait(.65)
        assert s["survivor"]["hp"]==100
        mouse("move",(2150,y))
        yield from press("Q")
        yield from frames(5)
        assert s["santa"]["dash"] and s["santa"]["pos"][0]<1700
        yield from press("Tab")
        yield from look_at(1840,1000)
        yield from right(s["santa"]["pos"])
        yield from wait(.35)
        assert s["santa"]["hp"]==100 and not s["balls"]
        note(f"Кромка {y}, рывок и контакт не прошли")
