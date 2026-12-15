def flags():
    wood,metal,hq=(600,-1400,65),(800,-1000,48),(200,-1000,95)
    def base():
        return structure(200,-1000)
    def setup():
        probe("block hq 200 -1000")
        yield from frames(10)
        yield from until(lambda:not s["nav_pending"],"Сеть")
        yield from left(hq)
        yield from frames(6)
    yield from setup()
    for _ in range(3):
        yield from button("HireButton")
    yield from right(wood)
    assert base()["flag"]=="Tree" and "Дерево" in s["hud"]["Hint"]
    yield from shot("wood")
    yield from until(lambda:s["fighters"]==1,"Первый выпуск")
    # Угол (400, −1200) защищён как место тотема. Из равноудалённых сторон первой идёт −Y.
    assert near(s["extra"]["pos"],(200,-1200))
    yield from button("Rally")
    yield from left(metal)
    assert base()["flag"]=="Scrap" and "Металл" in s["hud"]["Hint"]
    yield from shot("metal")
    yield from until(lambda:s["fighters"]==2,"Второй выпуск")
    assert near(s["extra"]["source"]["pos"],wood) and near(s["extra2"]["source"]["pos"],metal)
    yield from right((400,-400))
    assert base()["flag"]=="None" and "Земля" in s["hud"]["Hint"]
    yield from shot("land")
    yield from button("ClearRally")
    assert "rally" not in base()
    yield from until(lambda:s["fighters"]==3,"Третий выпуск")
    assert near(s["extra3"]["pos"],(0,-1000)) and "source" not in s["extra3"]
    yield from until(lambda:s["materials"]>=38 and s["metal"]==1,"Сдача обоих")
    assert all(s[k+"_orders"]==0 for k in ("extra","extra2","extra3"))
    yield from shot("delivered")
    note("Две доставки без приказов, смена флага и очистка")
    for nearby in (True,False):
        yield from reset()
        yield from setup()
        yield from right(wood)
        yield from button("HireButton")
        probe("stock 600 -1400 0")
        if not nearby:
            for x in (-800,-600,800):
                probe(f"stock {x} -1400 0")
        yield from until(lambda:s["fighters"]==1,"Истощение")
        if nearby:
            assert near(base()["rally"],(800,-1400))
            yield from until(lambda:s["materials"]==42,"Заменяющее дерево")
        else:
            assert "истощено" in s["notice"] and not s["extra"]["route"]
            assert s["materials"]==38 and s["gold"]==10
    yield from reset()
    yield from setup()
    probe("stock 800 -1000 0")
    yield from right(metal)
    yield from button("HireButton")
    yield from until(lambda:s.get("extra",{}).get("waiting"),"Ожидание с выпуска")
    yield from until(lambda:s["metal"]==1,"Пополнение и сдача",16)
    note("Пустые источники к выпуску")
    yield from reset()
    yield from setup()
    probe("block barracks 200 -600")
    yield from wait(.5)
    def barracks():
        return structure(200,-600)
    yield from left((200,-600,95))
    yield from frames(5)
    yield from right((0,-200))
    old=barracks()["rally"]
    yield from right(wood)
    assert barracks()["rally"]==old and "Казарм" in s["notice"]
    probe("key LeftShift down")
    yield
    yield from left(hq)
    probe("key LeftShift up")
    yield from frames(4)
    yield from button("Rally")
    yield from left(wood)
    assert barracks()["rally"]==old and base()["flag"]=="Tree" and "Казарм" in s["notice"]
    yield from shot("both")
    yield from button("ClearRally")
    assert "rally" not in base() and "rally" not in barracks()
    yield from left(hq)
    yield from frames(6)
    yield from right(metal)
    yield from button("HireButton")
    for x in (600,800,1000):
        for y in (-1200,-1000,-800):
            if (x,y)!=(800,-1000):
                probe(f"block wall {x} {y}")
    yield from until(lambda:s["fighters"]==1,"Выпуск без пути")
    assert "Нет пути к точке сбора" in s["notice"] and not s["extra"]["route"] and "source" not in s["extra"]
    yield from wait(4)
    assert s["fighters"]==1 and s["materials"]==38 and s["gold"]==10 and base()["flag"]=="Scrap"
    note("Казарма, смешанный выбор, потеря пути, одна выдача")
