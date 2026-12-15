def harvest():
    wood,metal,hq=(600,-1400,65),(800,-1000,48),(200,-1000,95)
    def setup():
        probe("warp santa -800 1200")
        probe("block hq 200 -1000")
        probe("crew")
        yield from frames(10)
        yield from until(lambda:not s["nav_pending"],"Сеть")
    def select(*ids):
        yield from left(s[ids[0]]["pos"])
        yield from frames(4)
        probe("key LeftShift down")
        yield
        for key in ids[1:]:
            yield from left(s[key]["pos"])
            yield from frames(3)
        probe("key LeftShift up")
        yield from frames(5)
        assert s["units"]==len(ids),(ids,s["units"])
    def source(key,at):
        return "source" in s[key] and near(s[key]["source"]["pos"],at,1)
    for panel in [False,True]:
        if panel:
            yield from reset()
        yield from setup()
        yield from select("extra3")
        yield from button("HoldButton")
        yield from select("survivor")
        yield from plan_button("WallButton")
        yield from left((0,-200))
        yield from select("extra","extra2","extra3","survivor")
        assert "GatherButton" in s["hud"] and "DeliverButton" in s["hud"]
        if panel:
            yield from button("GatherButton")
        probe("navchange")
        yield from (left(wood) if panel else right(wood))
        assert s["nav_pending"] and s["extra_orders"]==s["extra2_orders"]==1
        yield from until(lambda:source("extra",wood) and source("extra2",wood),"Оба рабочих на дереве")
        assert s["held"]==3 and s["extra3"]["hold"] and s["extra3_orders"]==s["orders"]==1
        yield from shot("crew"+str(panel))
        yield from until(lambda:s["extra"]["wood"]==4,"Первая рубка")
        assert not s["extra2"]["wood"]
        probe("damage 200 -1000 2")
        if panel:
            yield from button("DeliverButton")
        yield from (left(hq) if panel else right(hq))
        assert s["units"]==4 and s["extra_orders"]==2 and s["extra2_orders"]==1
        assert s["held"]==3 and s["extra3"]["hold"] and s["extra3_orders"]==s["orders"]==1
        yield from until(lambda:s["materials"]>=45,"Сдачи")
        assert s["materials"]==45 and "source" not in s["extra"] and source("extra2",wood)
        assert structure(200,-1000)["hp"]==6
        note(f"Смешанный выбор, панель {panel}, сдал только загруженный")
    yield from reset()
    yield from setup()
    yield from select("extra","extra2")
    probe("stock 600 -1400 4")
    yield from right(wood)
    yield from until(lambda:s["extra"]["wood"] and source("extra2",(800,-1400)),"Последняя порция")
    assert s["materials"]==40 and not s["extra2"]["wood"]
    yield from right(metal)
    yield from until(lambda:s["materials"]==44 and s["metal"]==1,"Переключение с грузом")
    yield from until(lambda:s["extra"]["waiting"] and s["extra2"]["waiting"],"Двое ждут")
    yield from select("extra")
    assert "Ждёт металл" in s["hud"]["Status"]
    yield from shot("wait")
    yield from button("StopButton")
    yield from until(lambda:s["metal"]==2,"Пополнение и сдача",17)
    assert "source" not in s["extra"] and not s["extra"]["waiting"] and s["materials"]==44
    assert source("extra2",metal)
    note("Последняя порция, смена с грузом, ожидание металла, Стоп")
    yield from reset()
    yield from setup()
    yield from select("extra")
    probe("stock -600 -1400 0")
    probe("stock 600 -1400 0")
    probe("stock 800 -1400 4")
    yield from right((800,-1400,65))
    yield from until(lambda:source("extra",(-800,-1400)),"Граница восемь клеток")
    assert s["materials"]==44
    yield from until(lambda:s["extra"]["wood"]==4,"Дальняя рубка")
    probe("damage 200 -1000 8")
    yield from wait(2)
    assert s["extra"]["wood"]==4 and not s["extra"]["route"] and s["materials"]==44
    note("Доставка, ровно восемь клеток, сохранность после потери штаба")
    yield from reset()
    yield from setup()
    yield from select("extra","extra2")
    yield from button("GatherButton")
    probe("navchange")
    yield from left(wood)
    assert s["nav_pending"]
    probe("hurt extra 100")
    yield from until(lambda:s["materials"]==44,"Рубка после потери рабочего")
    assert s["units"]==1 and s["extra_orders"]==1
    note("Расчёт после гибели исполнителя")
    yield from reset()
    yield from setup()
    yield from select("extra")
    yield from right(wood)
    yield from until(lambda:s["extra"]["wood"],"Древесина")
    yield from button("StopButton")
    yield from select("extra2")
    yield from right(metal)
    yield from until(lambda:s["extra2"]["metal"],"Металл")
    yield from button("StopButton")
    yield from select("extra","extra2")
    yield from button("GatherButton")
    yield from left((800,-1400,65))
    yield from until(lambda:s["materials"]==44 and s["metal"]==1,"Разные грузы")
    assert all(source(k,(800,-1400)) for k in ("extra","extra2"))
    yield from until(lambda:s["materials"]>=52,"Общий новый источник")
    note("Разные грузы перед сменой, затем новая добыча")

    yield from reset()
    yield from setup()
    yield from select("extra","extra2")
    probe("warp extra -400 -600")
    for x,y in [(-600,-600),(-200,-600),(-400,-800),(-400,-400)]:
        probe(f"block wall {x} {y}")
    yield from frames(10)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from right(wood)
    assert "Нет пути" in s["notice"] and not s["extra"]["route"]
    yield from until(lambda:s["materials"]==44,"Доставка второго")
    note("Только один рабочий заперт")

    yield from reset()
    yield from setup()
    yield from select("extra")
    # Ближайшее дерево (600, −1400) недоступно, следующее на расстоянии 8 клеток.
    probe("stock 800 -1400 0")
    probe("stock -600 -1400 0")
    probe("warp extra 0 -800")
    for x,y in [(400,-1200),(400,-1600),(400,-1400),(600,-1200),(600,-1600),(800,-1200),(800,-1600),(1000,-1400)]:
        probe(f"block wall {x} {y}")
    yield from frames(10)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from right((800,-1400,65))
    assert source("extra",(-800,-1400)),s["extra"]
    yield from button("StopButton")
    probe("stock -800 -1400 0")
    yield from right((800,-1400,65))
    assert "истощено" in s["notice"] and "source" not in s["extra"]
    note("Закрыто ближайшее, затем без доступных в радиусе")
