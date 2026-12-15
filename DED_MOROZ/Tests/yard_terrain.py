def terrain():
    world = editor.get_game_world()
    for x,y,z in [(2800,-3000,200),(-2800,-3000,-200),(2800,-6800,-200),(-2800,-6800,200)]:
        p = unreal.NavigationSystemV1.project_point_to_navigation(world,unreal.Vector(x,y,z),None,None,unreal.Vector(45,45,300))
        assert p and abs(p.z-z)<30,(x,y,z,p)
    for role in ["survivor","santa"]:
        if role=="santa":
            yield from press("Tab")
        for x,y,z in [(2800,-3000,200),(-2800,-3000,-200),(2800,-6800,-200),(-2800,-6800,200),(0,-860 if role=="survivor" else -450,0)]:
            yield from look_at(x,y)
            yield from click((x,y,z))
            start=s["time"]
            transit=False
            while not near(s[role]["pos"],(x,y),35):
                assert s["time"]<start+42,(role,x,y,s[role])
                px,py,pz=s[role]["pos"]
                assert -115<pz<330,pz
                if 1300<abs(px)<1900 and abs(py-y)<300 and 40<abs(pz-98)<160:
                    transit=True
                yield
            assert abs(s[role]["pos"][2]-98-z)<8 and (transit or not z)
            note(f"{role} {x} {y} высота {s[role]['pos'][2]:.1f}")
            if z:
                yield from look_at(x*(.60 if x>0 else .69),y)
                yield from shot(f"{role}{x}x{y}")
                yield from look_at(x,y)
                yield from shot(f"center{role}{x}x{y}")
                if role=="survivor":
                    yield from look_at(x,y)
                    yield from left((x,y+220,z))
                    assert not s["units"]
                    yield from left((x,y,z+110))
                    assert s["units"]==1
                    yield from shot(f"choice{x}x{y}")
                    yield from left((x,y+220,z))
                    assert not s["units"]
                    mouse("down",(x-160,y-200,z))
                    yield
                    mouse("hold",(x+90,y+230,z))
                    yield
                    mouse("up",(x+90,y+230,z))
                    yield from frames(4)
                    assert s["units"]==1
