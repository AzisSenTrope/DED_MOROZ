def ramps():
    for sign,z in [(1,200),(-1,-200)]:
        for x in (sign*1600,sign*4000):
            probe(f"warp survivor {x} -3000")
            yield from look_at(x,-3000)
            yield from wait(.5)
            unit=next(a for a in game.get_all_actors_of_class(editor.get_game_world(),unreal.YardCharacter) if abs(a.get_actor_location().x-x)<20)
            def cylinder(c):
                mesh=c.get_editor_property("static_mesh")
                return mesh and mesh.get_name()=="Cylinder"
            disk=next(c for c in unit.get_components_by_class(unreal.StaticMeshComponent) if cylinder(c))
            normal=disk.get_up_vector()
            center=disk.get_world_location()
            note(f"Опора {x} · высота {center.z:.1f} · наклон {normal.x:.3f}")
            yield from shot(f"grade{x}")
            assert abs(normal.x - (-.316 if abs(x)==1600 else .316))<.01
            assert abs(center.z-z*.5-6)<3
            yield from left((x,-2670,z*.5))
            assert not s["units"]
            rim=(x,-2949,center.z)
            mouse("move",rim)
            yield from frames(5)
            assert s["hover"]!="None"
            yield from left(rim)
            yield from frames(3)
            assert s["units"]==1
            yield from shot(f"hover{x}")
            yield from left((x,-2670,z*.5))
            assert not s["units"]
            mouse("down",(x-100,-2860,z*.5))
            yield
            mouse("hold",rim)
            yield from frames(4)
            assert s["marquee"]
            mouse("up",rim)
            yield from frames(3)
            assert s["units"]==1
