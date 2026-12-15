def map():
    # ЛКМ на схеме не должен оставлять курсор в полосе прокрутки у края.
    def point(dx, dy):
        w, h = s["viewport"]
        cx, cy = (1753,145) if s["active"] == "santa" else (147,933)
        x, y = (cx+dx)*w/1920, (cy+dy)*h/1080
        probe(f"screen down {x} {y}")
        probe(f"screen up {x} {y}")
        probe(f"screen move {w//2} {h//2}")
        yield from frames(3)

    def verify_zone():
        hero = s["active"] == "santa"
        arena = hero and s["arena"]
        cx, cy = (0,4000) if arena else (0,-3400)
        w, h = (1800,1000) if arena else (12200,9000)
        span = 214 / math.hypot(w,h) if hero else 226 / w
        previous = [s[key] for key in ("orders","hero_orders","units","selected")]
        for x,y in [(0,0),(.49,0),(0,-.49),(-.49,.49)]:
            yield from point(x*w*span,y*h*span)
            expected = (cx-y*h,cy+x*w)
            # В Slate при дробном DPI один пиксель большого двора занимает до 106 см.
            # Проверяем проекцию фокуса в тот же пиксель. Точная инверсия проверена в Automation.
            pixel_offset = [(v-u)*span*s["viewport"][0]/1920 for u,v in zip(expected,s["focus"])]
            assert all(abs(offset)<.5 for offset in pixel_offset), (s["focus"],expected,s["viewport"],pixel_offset)
            assert previous == [s[key] for key in ("orders","hero_orders","units","selected")]
        before = s["focus"]
        yield from point(0,-100)
        assert near(s["focus"],before,1), (s["focus"],before)
        note(f"Карта {s['active']}, арена {arena}, центр, границы и отступ")

    yield from plan_button("WallButton")
    yield from left((0,-200))
    yield from until(lambda:s["held"]==3, "Начало стройки")
    yield from verify_zone()
    yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"], "После переноса обзора стройка продолжается")
    yield from shot(f"map-wall-{width}")
    probe("damage 0 -200 8")
    yield from until(lambda:not structure(0,-200), "Удаление стены")
    yield from shot(f"map-cleared-{width}")
    yield from press("Tab")
    yield from left((-420,-800))
    yield from verify_zone()
    yield from until(lambda:near(s["santa"]["pos"],(-420,-800)), "После клика на карте Клаус продолжает движение")
    yield from shot(f"map-hero-{width}")
    yield from press("I")
    previous = s["focus"]
    yield from point(0,0)
    assert near(s["focus"],previous,1) and s["menu"]
    yield from press("Escape")
    target = (1920,1080) if width==1280 else (1280,720)
    yield from resize(*target)
    yield from verify_zone()
    yield from resize(width,height)
    probe("arenahealth")
    probe("warp santa 600 700")
    yield from frames(3)
    yield from press("SpaceBar")
    yield from left((600,1000))
    yield from until(lambda:s["arena"],"Вход на арену")
    yield from verify_zone()
    yield from shot(f"map-arena-{width}")
    yield from press("Tab")
    yield from verify_zone()
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    yield from frames(3)
    yield from press("Tab")
    assert s["active"]=="santa" and not s["arena"]
    yield from verify_zone()
    yield from reset()
