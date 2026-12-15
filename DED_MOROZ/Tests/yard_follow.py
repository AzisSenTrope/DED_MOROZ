def follow():
    def track(point):
        mouse("hold", point)
        yield from wait(.14)
    def enter():
        yield from press("Tab")
        assert s["active"] == "santa"
    def march():
        mouse("down", (-420,-800))
        yield from wait(.16)
        assert s["santa"]["route"]
    yield from enter()
    yield from march()
    probe(f"screen hold {width//8} {height//12}")
    yield from wait(.14)
    assert not s["santa"]["attack"]
    for p in (s["survivor"]["pos"],(-200,-1000,90),(-350,-1250)):
        yield from track(p)
        assert not s["santa"]["attack"]
    mouse("up",(-350,-1250))
    mouse("move",(280,-400))
    yield from until(lambda: near(s["santa"]["pos"],(-350,-1250)), "Последнее направление", 3)
    note("Ведение через цель, изменение точки и отпускание")

    yield from reset()
    yield from enter()
    yield from march()
    yield from track((-400,400))
    yield from until(lambda: near(s["santa"]["pos"],(-400,400)),"Обход дома")
    mouse("up",(-400,400))
    yield
    note("Обход дома без второго клика")

    yield from reset()
    probe("warp santa -160 -600")
    yield from frames(3)
    yield from enter()
    yield from left(s["survivor"]["pos"])
    yield from until(lambda: s["survivor"]["hp"]==76,"Два удара одним кликом")
    yield from until(lambda: s["santa"]["windup"],"Третий замах")
    mouse("down",(-400,-900))
    yield from wait(.11)
    mouse("hold",(-180,-340))
    yield from wait(.11)
    mouse("up",(-180,-340))
    yield
    assert s["santa"]["deferred"]
    yield from until(lambda: near(s["santa"]["pos"],(-180,-340)), "Ведение до контакта",2)
    assert s["survivor"]["hp"]==64 and not s["santa"]["attack"]
    note("Два удара, третьим завершён замах, последняя точка при удержании")

    yield from reset()
    probe("warp santa 600 700")
    yield from frames(3)
    yield from enter()
    yield from press("SpaceBar")
    yield from frames(3)
    mouse("down",(420,480))
    yield from wait(.15)
    assert s["focused"] and s["left_down"] and s["santa"]["route"]
    yield from track((600,1000))
    yield from wait(.9)
    assert not s["arena"] and near(s["santa"]["pos"],(420,480))
    yield from track((200,850))
    mouse("up",(200,850))
    yield from until(lambda: near(s["santa"]["pos"],(200,850)), "Продолжение после входа")
    note("Ведение не даёт приказ входа")

    for reason in ("Tab","outside","blur","Q","middle"):
        yield from reset()
        yield from enter()
        yield from march()
        if reason == "Tab":
            yield from press("Tab")
            yield from press("Tab")
        elif reason == "Q":
            yield from press("Q")
            assert s["santa"]["dash"]
        elif reason == "middle":
            mouse("middledown",(-420,-800))
            yield
            mouse("middleup",(-420,-800))
            yield
        elif reason == "outside":
            probe("screen outside 0 0")
            yield from frames(3)
        else:
            probe("blur")
            yield from frames(3)
            probe("focus")
        yield from track((300,-600))
        mouse("up",(300,-600))
        yield from wait(1)
        p = s["santa"]["pos"]
        assert near(p, (-420,-800)) if reason != "Q" else p[1]<-850, (reason,p)
        note("Остановка обновлений " + reason)
