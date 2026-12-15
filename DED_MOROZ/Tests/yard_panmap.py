def panmap():
    def send(action,x,y):
        w,h=s["viewport"]
        probe(f"screen {action} {x*w/1920} {y*h/1080}")
    def drag():
        hero=s["active"]=="santa"
        arena=hero and s["arena"]
        cx,cy=(1753,145) if hero else (147,933)
        cxg,cyg=(0,4000) if arena else (0,-3400)
        w,h=(1800,1000) if arena else (12200,9000)
        scale=214/math.hypot(w,h) if hero else 226/w
        old=[s[k] for k in ("orders","hero_orders","units","selected")]
        for i,(dx,dy) in enumerate([(0,0),(-32,13),(72,-32),(150,5),(100,-140),(142,-140),(-142,142),(-142,-140),(142,142),(0,0)]):
            send("down" if not i else "hold",cx+dx,cy+dy)
            yield from frames(3)
            expected=(cxg-min(h*.5,max(-h*.5,dy/scale)),cyg+min(w*.5,max(-w*.5,dx/scale)))
            for a,b in zip(s["focus"],expected):
                assert abs(a-b)*scale*s["viewport"][0]/1920<.55,(i,s["focus"],expected)
            assert s["map_drag"] and s["captured"] and not s["marquee"]
            assert old==[s[k] for k in ("orders","hero_orders","units","selected")]
            if i in (2,4):yield from shot(f"pan{hero}{arena}{i}")
        send("up",cx,cy)
        send("move",960,500)
        yield from frames(5)
        assert near(s["focus"],(cxg,cyg),90) and not s["map_drag"] and not s["captured"]
        note(f"Ведение и четыре угла {hero} {arena}")
    yield from drag()
    yield from press("Tab")
    yield from drag()
    probe("arenahealth")
    probe("warp santa 600 700")
    yield from frames(3)
    yield from press("SpaceBar")
    yield from left((600,1000))
    yield from until(lambda:s["arena"],"Вход на арену")
    yield from drag()
    yield from reset()
    yield from plan_button("HeadquartersButton")
    yield from press("R")
    send("down",147,933)
    yield from frames(3)
    send("hold",960,500)
    yield from frames(3)
    assert near(s["focus"],(4500,2700),1) and s["map_drag"]
    for phase in ["rightdown","rightup","middledown","middlehold","middleup"]:
        send(phase,850,530)
        yield from frames(2)
        assert s["map_drag"] and s["captured"]
    for key in ["SpaceBar","R","One","F"]:
        yield from press(key)
        assert near(s["focus"],(4500,2700),1) and s["map_drag"] and s["rotation"]==1 and s["units"]==1
    yield from press("Escape")
    assert not s["map_drag"] and not s["captured"] and s["rotation"]==1 and s["tool"]=="Headquarters"
    send("hold",147,933)
    send("up",147,933)
    yield from frames(3)
    assert s["tool"]=="Headquarters" and s["rotation"]==1 and near(s["focus"],(4500,2700),1)
    yield from press("Escape")
    assert s["tool"]=="None"
    yield from press("Escape")
    note("Esc, СКМ, ПКМ и клавиши при установке")
    def begin():
        hero=s["active"]=="santa"
        cx,cy=(1753,145) if hero else (147,933)
        send("down",cx,cy)
        yield from frames(3)
        assert s["map_drag"] and s["captured"],(s["active"],s["focus"])
    def released():
        assert not s["map_drag"] and not s["captured"]
    def stayed():
        released()
        old=s["focus"]
        send("hold",190,945)
        send("up",960,500)
        yield from frames(3)
        assert near(s["focus"],old,1) and not s["map_drag"]
    def over_target(count):
        yield from begin()
        send("hold",960,500)
        yield from frames(3)
        mouse("up",(4200,2400))
        yield from frames(3)
        released()
        assert near(s["focus"],(4500,2700),1) and s["units"]==1 and s["orders"]==count
    yield from reset()
    old=s["focus"]
    send("down",147,833)
    send("hold",147,933)
    send("up",147,933)
    yield from frames(5)
    assert near(s["focus"],old,1)
    yield from plan_button("WallButton")
    yield from press("R")
    yield from over_target(0)
    assert s["rotation"]==1 and s["tool"]=="Wall" and not s["held"]
    yield from shot(f"pan-plan-{width}")
    yield from left((4200,2400))
    yield from until(lambda:s["held"]==3,"Одна стена")
    assert s["tool"]=="None" and s["orders"]==1
    yield from button("StopButton")
    assert s["orders"]==2
    yield from button("MoveButton")
    yield from begin()
    yield from press("Escape")
    assert s["targeting"]
    yield from stayed()
    yield from over_target(2)
    assert s["targeting"]
    yield from left((4200,2400))
    yield from until(lambda:s["orders"]==3,"Одно движение")
    assert not s["targeting"]
    note("Клик на оправе, установка, угол, движение и повторный ЛКМ")
    yield from reset()
    probe("block hq 200 -1000")
    yield from frames(10)
    yield from left((200,-1000,90))
    yield from frames(5)
    yield from button("Rally")
    yield from begin()
    yield from press("Escape")
    yield from stayed()
    assert s["rally_mode"]
    yield from begin()
    send("hold",960,500)
    yield from frames(3)
    mouse("up",(4200,2400))
    yield from frames(3)
    released()
    assert s["rally_mode"] and "rally" not in structure(200,-1000)
    yield from left((4200,2400))
    yield from frames(3)
    assert not s["rally_mode"] and near(structure(200,-1000)["rally"],(4200,2400))
    note("Постановка флага только вторым нажатием")
    yield from reset()
    yield from begin()
    yield from press("Tab")
    yield from stayed()
    assert s["active"]=="santa"
    yield from begin()
    yield from press("I")
    yield from stayed()
    assert s["menu"]
    yield from press("Escape")
    for action in ["blur","uncapture","remounthud"]:
        yield from begin()
        note("Начало "+action)
        probe(action)
        yield
        if action=="blur":assert not s["focused"] and not s["map_drag"]
        # После ClearKeyboardFocus PIE приостанавливает игровое время.
        # Возвращаем фокус по тикам Slate, даже если следующий игровой кадр не наступил.
        if action=="blur":
            ticks=[]
            def restore(delta):
                ticks.append(delta)
                if len(ticks)==6:
                    probe("focus")
                    unreal.unregister_slate_post_tick_callback(token)
            token=unreal.register_slate_post_tick_callback(restore)
            yield from frames(8)
            assert len(ticks)>=6 and s["focused"]
        else:
            probe("focus")
            yield from frames(5)
        yield from stayed()
        note("Прерывание "+action)
    yield from begin()
    target = (1920,1080) if width==1280 else (1280,720)
    yield from resize(*target)
    yield from stayed()
    yield from drag()
    yield from resize(width,height)
    yield from begin()
    probe("hurt santa 100")
    yield from frames(3)
    yield from stayed()
    assert s["active"]=="survivor"
    yield from begin()
    probe("hurt survivor 100")
    yield from frames(3)
    yield from stayed()
    assert s["finished"]
    yield from reset()
    yield from begin()
    previous=s["world"]
    probe("resetworld")
    yield from until(lambda:s["world"]!=previous,"Новый мир")
    yield from frames(10)
    probe("focus")
    yield from stayed()
    yield from begin()
    probe("button up ResetButton")
    yield from frames(3)
    released()
    assert s["world"]==previous+1
    note("Роль, меню, размер, гибель, итог, снятие HUD, сброс и отпускание над кнопкой")
    # Приказ на вход уже выдан. Карта не должна отменить путь и подменить масштаб в том же жесте.
    yield from press("Tab")
    probe("arenahealth")
    probe("warp santa 600 400")
    yield from frames(3)
    yield from press("SpaceBar")
    yield from left((600,1000))
    yield from begin()
    yield from until(lambda:s["arena"],"Смена зоны без отмены движения")
    yield from frames(4)
    yield from stayed()
    yield from begin()
    console("slomo 10")
    yield from until(lambda:not s["arena"],"Возврат с арены",70)
    console("slomo 1")
    yield from frames(5)
    yield from stayed()
    yield from reset()
    probe("warp santa -800 580")
    probe("shopping")
    yield from press("Tab")
    yield from frames(8)
    yield from left((-800,800,80))
    yield from frames(5)
    yield from button("Buy1")
    yield from press("Escape")
    probe("hurt santa 40")
    probe("fullbar")
    yield from begin()
    send("hold",960,500)
    yield from frames(5)
    before=s["hero_orders"],s["santa"]["hp"],s["doses"],s["focus"]
    assert before[1:3]==(60,1)
    for key in ["One","Two","Q","W","E","R","F","SpaceBar"]:
        yield from press(key)
        assert s["map_drag"] and not s["santa"]["dash"]
    yield from press("Escape")
    yield from stayed()
    yield from wait(.5)
    assert before==(s["hero_orders"],s["santa"]["hp"],s["doses"],s["focus"])
    yield from press("F")
    assert s["doses"]==0 and s["santa"]["hp"]>60
    note("Арена в обе стороны, лечение и умения")
