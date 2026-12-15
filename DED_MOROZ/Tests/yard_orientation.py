def orientation():
    center=(200,-1000)
    def hq():
        return structure(*center)
    probe("budget")
    yield from button("BuildButton")
    for kind in ("Headquarters","Generator","Barracks","Workshop","Escape","Wall","Gate","Tower","Ice"):
        yield from button(kind+"Button")
        assert not s["rotation"]
        mouse("move",center)
        yield from frames(10)
        assert not s["preview_error"],s["preview_error"]
        yield from shot(kind+"0")
        yield from press("R")
        assert s["rotation"]==1
        yield from shot(kind+"1")
        yield from button("RotateButton")
        assert s["rotation"]==2
        mouse("move",(600,-1400,65))
        yield from frames(10)
        assert s["preview_error"]
        yield from shot(kind+"2")
        for i in (3,0):
            yield from press("R")
            assert s["rotation"]==i
        yield from press("Escape")
        assert not s["held"] and not s["rotation"] and not s["preview_error"]
    yield from button("HeadquartersButton")
    yield from button("RotateButton")
    mouse("move",center)
    yield from frames(10)
    yield from resize(1920 if width==1280 else 1280,1080 if width==1280 else 720)
    mouse("move",center)
    yield from frames(10)
    yield from shot("resized")
    yield from resize(width,height)
    probe("navchange")
    yield from left(center)
    assert s["nav_pending"]
    yield from press("R")
    yield from until(lambda:hq(),"Стройка")
    assert math.isclose(hq()["yaw"],90)
    yield from until(lambda:hq()["complete"],"Готово")
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from shot("ready")
    probe("damage 200 -1000 2")
    yield from frames(5)
    yield from right((*center,100))
    yield from until(lambda:hq()["hp"]==hq()["max"],"Ремонт")
    assert math.isclose(hq()["yaw"],90)
    yield from left((*center,100))
    yield from frames(6)
    for count,point in [(1,(200,-1200)),(2,(400,-1000)),(3,(200,-800))]:
        if count==2:
            probe("warp extra 0 -500")
            probe("block wall 200 -1200")
            yield from frames(5)
        if count==3:
            yield from right((200,-600))
        yield from button("HireButton")
        yield from until(lambda:s["fighters"]==count,"Выпуск")
        pos=s["extra"+(str(count) if count>1 else "")]["pos"]
        assert near(pos,point),pos
    note("Поворот, ремонт, фасад и флаг")
    for kind in ("Wall","Gate","Tower","Ice"):
        yield from reset()
        probe("budget")
        yield from plan_button(kind+"Button")
        for end in [(200,-600),(600,-1000)]:
            mouse("down",center)
            yield
            mouse("hold",end)
            yield from frames(5)
            yield from press("R")
            yield from shot(kind+str(end[0]))
            assert not s["preview_error"],s["preview_error"]
            if end[0]==200:
                yield from press("Escape")
                mouse("up",end)
                yield from frames(4)
                yield from button(kind+"Button")
        mouse("up",end)
        yield from until(lambda:structure(*end) and structure(*end)["complete"],kind,35)
        assert all(math.isclose(structure(x,-1000)["yaw"],90) for x in (200,400,600))
        yield from shot(kind+"Ready")
        if kind=="Gate":
            yield from left((*center,100))
            yield from frames(4)
            for opened in (True,False):
                yield from button("ToggleButton")
                yield from until(lambda:hq()["open"]==opened,"Створка")
                yield from shot("gate"+str(opened))
    note("Ряды и ворота")
