# RC-01. Сравнение реального PlayerCameraManager и проекции громкоговорителя.
def camera():
    center = (width//2, height//2)
    edge = (width-4, height//2)
    lens = [-65, 0, 0, 90]

    def screen(phase, p=center):
        probe(f"screen {phase} {p[0]} {p[1]}")

    def check_still(eye, point):
        assert s["view"] == "free" and math.dist(s["camera"], lens) < .1
        assert math.dist(s["eye"], eye) < .01, (eye, s["eye"])
        assert math.dist(s["landmark"], point) < .01, (point, s["landmark"])

    yield from press("Tab")
    assert s["active"] == "santa" and s["view"] == "free", s["view"]
    yield from press("Tab")
    for actor, goal in (("survivor", (0,-850)), ("santa", (-420,-800))):
        assert s["active"] == actor
        hero = s[actor]["pos"]
        screen("move", edge)
        yield from frames(3)
        f, start = s["focus"], s["time"]
        yield from wait(.25)
        speed = (s["focus"][1]-f[1])/(s["time"]-start)
        assert abs(speed-900) < .1, speed
        screen("move")
        yield from frames(3)
        eye, point = s["eye"], s["landmark"]
        if actor == "survivor":
            yield from left(hero)
        yield from click(goal)
        screen("move")
        yield from shot(f"{actor}-moving-{width}")
        while not near(s[actor]["pos"], goal, 12):
            assert s["time"]-start < 3
            check_still(eye,point)
            yield
        yield from wait(.2)
        screen("wheel")
        yield from frames(2)
        check_still(eye,point)
        note(f"{actor} край {speed:.2f} см/с, камера {eye}, ориентир {point}")
        yield from shot(f"{actor}-arrived-{width}")
        saved = s["focus"]
        yield from press("Tab")
        yield from press("Tab")
        assert near(s["focus"],saved,1)
        yield from press("SpaceBar")
        assert near(s["focus"],s[actor]["pos"],1)
        eye, point = s["eye"], s["landmark"]
        yield from click((goal[0],goal[1]-160))
        screen("move")
        yield from until(lambda: near(s[actor]["pos"], (goal[0],goal[1]-160),10), "Разовое центрирование")
        yield from wait(.1)
        check_still(eye, point)
        # На перспективной камере за указателем в точности идёт взятая точка земли.
        mark = center
        screen("middledown", center)
        yield from frames(2)
        drag = (round(mark[0])+90,round(mark[1])+35)
        screen("middlehold",drag)
        yield from frames(4)
        assert near(s["grab"], drag, 2), (drag,s["grab"])
        screen("middlehold", edge)
        yield from frames(4)
        eye,point = s["eye"],s["landmark"]
        yield from wait(.15)
        check_still(eye,point)
        screen("middlehold")
        yield from frames(3)
        screen("middleup")
        yield from frames(2)
        assert not s[actor]["route"] and s["units"] == 1
        yield from press("SpaceBar")
        yield from frames(2)
        # Отмена жеста, при восстановлении фокуса СКМ заново не нажимается.
        for event in ("blur", "outside", "Tab"):
            screen("middledown")
            yield from frames(2)
            if event == "Tab":
                yield from press("Tab")
                yield from press("Tab")
            elif event == "blur":
                probe("blur")
                yield from frames(2)
                probe("focus")
            else:
                screen("outside")
            yield from frames(3)
            eye,point = s["eye"],s["landmark"]
            screen("middlehold",drag)
            yield from frames(3)
            screen("middleup",drag)
            yield
            check_still(eye, point)
        yield from press("Tab")
        note(f"{actor} СКМ, граница, выход, фокус, Tab и Пробел")
    yield from reset()
    # Нажатия над нижней панелью на линии прокрутки, затем жест в обратном порядке.
    over = (center[0], height-(19 if height == 720 else 28))
    screen("move", over)
    yield from frames(3)
    eye = s["eye"]
    screen("middledown", over)
    yield
    screen("middlehold")
    yield from frames(2)
    screen("middleup")
    yield
    # Над панелью действует только прокрутка, без смещения на половину окна.
    assert 0 < eye[0]-s["eye"][0] <= 32 and abs(eye[1]-s["eye"][1]) < .01
    screen("middledown")
    yield from frames(2)
    mouse("down", (0,-1050))
    yield
    mouse("up", (0,-1050))
    yield
    screen("rightdown")
    yield
    screen("rightup")
    yield
    screen("middleup")
    yield from frames(2)
    assert s["units"] == 1 and not s["orders"]
    for placing in (False,True):
        yield from pan(0,1,.1)
        if placing:
            if s["progression"]:
                yield from plan_button("WallButton")
            else:
                yield from button("WallButton")
        screen("down")
        yield
        screen("hold",(center[0]+50,center[1]))
        yield
        eye,point = s["eye"],s["landmark"]
        yield from press("SpaceBar")
        screen("middledown")
        yield
        screen("middlehold",edge)
        yield from frames(4)
        check_still(eye,point)
        screen("middleup",edge)
        yield
        assert s["marquee"] != placing
        yield from press("Tab")
        screen("up")
        yield
        yield from press("Tab")
        assert not s["reserved"]
    yield from reset()
    probe("warp santa -160 -600")
    yield from frames(2)
    yield from press("Tab")
    mouse("down",s["survivor"]["pos"])
    yield from until(lambda:s["santa"]["windup"],"Удержание")
    screen("hold",edge)
    yield from wait(1.3)
    screen("up")
    yield from frames(2)
    assert s["survivor"]["hp"] <= 76 and s["focus"][1] > 600
    yield from reset()
    if s["progression"]:
        # Во втором дворе даём Клаусу запас здоровья на минуту боя до возврата с арены.
        probe("arenahealth")
    probe("warp santa 600 700")
    yield from frames(3)
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from left((600,1000))
    yield from until(lambda:s["arena"],"Начало арены")
    assert near(s["focus"],(0,3400),1)
    yield from pan(0,-1,.6)
    assert near(s["focus"],(0,3100),1)
    yield from press("Tab")
    assert near(s["focus"],(0,-600),1)
    yield from press("Tab")
    assert near(s["focus"],(0,3100),1)
    yield from press("Tab")
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    yield from frames(3)
    assert near(s["focus"],(0,-600),1) and not s["arena"]
    yield from press("Tab")
    assert near(s["focus"],(600,600),1)
    probe("hurt santa 1000" if s["progression"] else "hurt santa 100")
    yield from frames(2)
    assert s["active"]=="survivor" and not s["santa"]["hp"] and near(s["focus"],(0,-600),1)
    if s["progression"]:
        assert not s["revive"] and "ReviveButton" not in s["hud"]
        console("slomo 10")
        yield from wait(61)
        console("slomo 1")
        yield from frames(3)
        assert s["santa"]["hp"] > 0 and s["active"]=="survivor" and near(s["focus"],(0,-600),1)
    else:
        yield from button("ReviveButton")
    yield from press("Tab")
    assert near(s["focus"],(-400,-400),1)
    yield from reset()
    note("Удержание, протяжка, раздельные зоны, фоновый выход, выбытие, возврат, сброс")
