def edges():
    center = (width//2, height//2)
    def screen(phase, p=center):
        probe(f"screen {phase} {p[0]} {p[1]}")

    for actor in ("survivor","santa"):
        assert s["active"] == actor
        directions = ((0,1),(1,0),(0,-1),(-1,0),(1,1),(1,-1),(-1,1),(-1,-1))
        points = [(dx,dy,(center[0] if not dx else (width-1 if dx>0 else 0),
                          center[1] if not dy else (height-1 if dy>0 else 0))) for dx,dy in directions]
        if s["progression"]:
            # Помимо самой границы проверяем перекрытие полосы с карточками HUD.
            inset = 19 if height == 720 else 28
            points.extend([(-1,-1,(inset,inset)), (1,-1,(width-inset,inset)),
                           (0,1,(center[0],height-inset)), (1,0,(width-inset,center[1]))])
        for dx,dy,point in points:
            screen("move")
            yield from press("SpaceBar")
            yield from frames(3)
            if s["progression"]:
                screen("inspect", point)
            screen("move", point)
            yield from frames(3)
            eye, mark, start = s["eye"], s["landmark"], s["time"]
            yield from wait(.18)
            velocity = [(v-u)/(s["time"]-start) for u,v in zip(eye,s["eye"])]
            assert near(velocity,(-dy*900/math.hypot(dx,dy),dx*900/math.hypot(dx,dy)),.1), (actor,point,velocity)
            assert math.dist(mark,s["landmark"]) > 20
            if s["progression"]:
                note(f"{actor} {point} скорость {math.hypot(*velocity[:2]):.2f} см/с")
        # У верхней панели с показателями. Перемещаем указатель сразу из центра.
        screen("move")
        yield from press("SpaceBar")
        top = (width//9 if os.getenv("YARD_WINDOW")=="new" else width//5, 19 if height==720 else 28)
        screen("inspect",(width//9,top[1]))
        screen("inspect",top)
        screen("move",top)
        yield from frames(4)
        eye = s["eye"]
        note(f"Полоса {game.get_game_mode(editor.get_game_world()).get_editor_property('edge_pixels')}")
        note(f"Над HUD {eye} {s['focused']}")
        for phase in ("rightdown","rightup","middledown","middleup","down","up"):
            screen(phase,top)
            yield
            note(f"{phase} {s['eye']} {s['focused']}")
        assert s["eye"][0]>eye[0]+50 and s["units"]==1 and not s["orders"]
        assert not s["hero_orders"] and not s["santa"]["route"] and not s["santa"]["attack"]
        screen("outside")
        yield from frames(3)
        eye = s["eye"]
        yield from wait(.2)
        assert s["eye"] == eye
        screen("move",(width-1,center[1]))
        yield from frames(3)
        probe("blur")
        yield from frames(3)
        eye = s["eye"]
        yield from wait(.2)
        assert s["eye"] == eye
        screen("move")
        probe("focus")
        yield from press("SpaceBar")
        screen("move",(width-1,center[1]))
        yield from wait(4.0 if s["progression"] else 2.6)
        assert abs(s["focus"][1]-(2700 if s["progression"] else 1500))<.1
        prev=s["focus"]
        screen("move",(width-1,0))
        yield from wait(.2)
        assert s["focus"][1]==prev[1] and s["focus"][0]>prev[0]+100
        screen("move",(0,center[1]))
        yield from frames(3)
        assert s["focus"][1] < prev[1]
        screen("move")
        yield from press("Tab")
        note(f"{actor} 4 стороны, 4 угла, верх панели, выход, фокус, ограничение и возврат")
