def actions():
    common={"MoveButton","AttackButton","StopButton","HoldButton"}
    builders={"BuildButton","RepairButton"}
    worker={"GatherButton","DeliverButton"}
    plans=["Headquarters","Generator","Barracks","Workshop","Escape","Wall","Gate","Tower","Ice"]
    page={x+"Button" for x in plans}|{"BackButton"}

    def check(expected):
        seen=s["hud"].keys() & (common | builders | worker | page)
        assert seen==expected,(seen,expected)

    def back_and_forth(extra):
        start=s["orders"],s["materials"],s["held"]
        check(common|builders|extra)
        console("csvprofile start")
        for i in range(10):
            yield from button("BuildButton")
            check(page)
            if i%2:
                yield from press("Escape")
            else:
                yield from button("BackButton")
            check(common|builders|extra)
        console("csvprofile stop")
        assert (s["orders"],s["materials"],s["held"])==start
        note("Десять открытий с возвратом без приказов и расходов")
        yield from frames(50)

    check(common|builders)
    yield from shot(f"main-{width}")
    for x in (1764,1855):
        for expected in [page, common|builders]:
            for op in ("down","up"):
                probe(f"screen {op} {x*width/1920} {1014*height/1080}")
                yield
            yield from frames(3)
            check(expected)
    note("Клик по значку и подписи перехода в обе стороны")
    yield from back_and_forth(set())
    yield from button("BuildButton")
    yield from shot(f"plans-{width}")
    yield from right((0,-160))
    assert s["orders"]==1 and s["survivor"]["route"]
    for i,plan in enumerate(plans):
        yield from button(plan+"Button")
        assert s["tool"]==("IceTower" if plan=="Ice" else plan)
        if i%2:
            yield from press("Escape")
        else:
            yield from right((0,-600))
        check(page)
        assert s["tool"]=="None" and s["orders"]==1 and s["materials"]==40
    yield from button("WallButton")
    yield from left((-200,-1000,90))
    assert s["tool"]=="Wall" and s["notice"] and not s["held"]
    yield from shot(f"denied-{width}")
    yield from button("BackButton")
    check(common|builders)
    yield from plan_button("WallButton")
    probe("key LeftShift down")
    yield
    yield from left((400,-800))
    probe("key LeftShift up")
    yield
    yield from until(lambda:s["held"]==3,"Заказ")
    check(common|builders)
    assert s["tool"]=="None"
    n=s["orders"]
    for cancel in ("right","escape"):
        yield from button("AttackButton")
        assert "ЛКМ" in s["hud"]["Hint"]
        yield from left((0,-700))
        assert s["notice"] and s["held"]==3 and "ЛКМ" in s["hud"]["Hint"]
        if cancel=="right":
            yield from shot(f"target-{width}")
            yield from right((0,-900))
        else:
            yield from press("Escape")
        assert s["orders"]==n and s["held"]==3
    yield from button("StopButton")
    assert s["held"]==0 and s["materials"]==40 and not s["survivor"]["hold"]
    assert s["orders"]==n+1
    n=s["orders"]
    yield from button("MoveButton")
    yield from left(s["santa"]["pos"])
    assert s["orders"]==n and s["notice"]
    yield from left((0,-350))
    assert s["orders"]==n+1 and s["survivor"]["route"]
    note("Все варианты, отказ, возврат, контур и обычный ПКМ, неверная цель, отмена и Стоп")

    yield from reset()
    probe("worker")
    probe("block hq 200 -1000")
    probe("block wall 200 -600")
    yield from frames(5)
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from left(s["extra"]["pos"])
    yield from frames(4)
    yield from shot(f"worker-{width}")
    yield from button("BuildButton")
    yield from shot(f"worker-plans-{width}")
    yield from button("BackButton")
    yield from back_and_forth(worker)
    yield from button("DeliverButton")
    assert s["extra_orders"]==0 and "груз" in s["notice"]
    yield from button("GatherButton")
    yield from shot(f"gather-{width}")
    yield from left((200,-1000,90))
    assert s["extra_orders"]==0 and s["notice"]
    yield from left((600,-1400,65))
    yield from until(lambda:s["extra"]["wood"]==4,"Добыча дерева")
    yield from button("StopButton")
    yield from wait(.5)
    assert s["extra"]["wood"]==4 and not s["extra"]["route"] and s["materials"]==40
    yield from shot(f"loaded-{width}")
    yield from button("DeliverButton")
    yield from left((200,-600,80))
    assert "ЛКМ" in s["hud"]["Hint"] and s["materials"]==40
    yield from left((200,-1000,90))
    yield from until(lambda:s["materials"]==44,"Доставка через панель")
    yield from wait(1)
    assert s["extra"]["wood"]==0 and s["materials"]==44
    yield from button("DeliverButton")
    assert "груз" in s["notice"]
    for index,key in enumerate(["extra","survivor"]):
        yield from left(s[key]["pos"])
        yield from frames(4)
        yield from button("RepairButton")
        yield from left((200,-600,80))
        assert not s["held"] and "Ремонт" in s["notice"]
        probe("damage 200 -600 2")
        yield from frames(2)
        yield from left((200,-600,80))
        yield from until(lambda:s["held"]==1,"Резерв ремонта")
        yield from until(lambda:not s["held"] and structure(200,-600)["hp"]==8,"Ремонт")
        assert s["materials"]==43-index and s["units"]==1
    yield from left(s["extra"]["pos"])
    yield from frames(4)
    probe("hurt santa 100")
    yield from frames(3)
    yield from button("AttackButton")
    yield from left((400,-1200,110))
    assert s["notice"] and not s["extra"]["attack"] and "ЛКМ" in s["hud"]["Hint"]
    yield from press("Escape")
    note("Добыча, Стоп с грузом, доставка один раз, ремонт обоими, отказ рабочему у тотема")

    yield from reset()
    probe("worker")
    probe("block barracks 200 -1000")
    yield from frames(12)
    yield from left((200,-1000,80))
    yield from frames(3)
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==2,"Солдат")
    yield from left(s["survivor"]["pos"])
    yield from frames(3)
    yield from plan_button("WallButton")
    yield from left((600,-200))
    yield from until(lambda:s["held"]==3,"Резерв главного")
    yield from left(s["extra2"]["pos"])
    check(common)
    assert "Солдат" in s["hud"]["Selection"]
    probe("key LeftShift down")
    yield
    yield from left(s["extra"]["pos"])
    probe("key LeftShift up")
    yield from frames(3)
    assert s["units"]==2
    check(common|worker)
    yield from shot(f"orders-{width}")
    probe("warp santa -150 -500")
    yield from frames(2)
    for count,(op,target) in enumerate([("Move",(0,-300)),("Attack",s["santa"]["pos"]),("Hold",None),("Stop",None)],1):
        yield from button(op+"Button")
        if target: yield from left(target)
        assert s["extra_orders"]==count and s["extra2_orders"]==count
        assert s["held"]==3 and s["orders"]==1
        for key in ["extra","extra2"]:
            if op=="Move": assert s[key]["route"]
            if op=="Attack": assert s[key]["attack"]
            if op=="Hold": assert s[key]["hold"]
            if op=="Stop": assert not s[key]["hold"] and not s[key]["route"]
    note("Отряд рабочего и солдата, четыре приказа по одному на каждого, стройка отдельно")

    yield from reset()
    probe("worker")
    yield from frames(5)
    probe("key LeftControl down")
    yield
    yield from press("One")
    probe("key LeftControl up")
    yield
    for op in ("BuildButton","MoveButton","WallButton"):
        for restart in ("group","tab","focus"):
            yield from left(s["extra"]["pos"])
            yield from frames(3)
            if op=="WallButton":
                yield from plan_button(op)
            else:
                yield from button(op)
            mouse("down",(0,-200))
            yield
            if restart=="group":
                yield from press("One")
            elif restart=="tab":
                yield from press("Tab")
                yield from press("Tab")
            else:
                probe("blur")
                yield from frames(2)
                probe("focus")
                yield from frames(2)
            mouse("up",(0,-200))
            yield from frames(4)
            assert s["extra_orders"]==0 and s["orders"]==0 and not s["held"] and s["tool"]=="None"
            check(common|builders|(set() if restart=="group" else worker))
            assert "Отмена" not in s["hud"]["Hint"]
    yield from button("AttackButton")
    mouse("down",(0,-200))
    yield
    probe("hurt extra 100")
    yield
    mouse("up",(0,-200))
    yield from frames(3)
    check(set())
    assert not s["units"] and s["orders"]==0
    note("Группа, Tab, фокус при зажатой ЛКМ и выбытие рабочего")

    yield from reset()
    yield from button("MoveButton")
    w,h=s["viewport"]
    probe(f"screen down {147*w/1920} {933*h/1080}")
    yield
    probe(f"screen up {147*w/1920} {933*h/1080}")
    yield from frames(3)
    assert s["orders"]==0 and "Идти" in s["hud"]["Hint"] and s["focus"][1]<-3000
    yield from press("SpaceBar")
    yield from frames(3)
    probe("navchange")
    yield from left((200,-700))
    assert s["nav_pending"] and not s["survivor"]["route"]
    yield from button("StopButton")
    yield from wait(.4)
    assert not s["survivor"]["route"] and near(s["survivor"]["pos"],(0,-600),1)
    yield from plan_button("WallButton")
    probe("navchange")
    yield from left((0,-200))
    assert s["nav_pending"] and s["tool"]=="Wall"
    yield from until(lambda:s["held"]==3,"Отложенная установка")
    check(common|builders)
    yield from button("StopButton")
    yield from plan_button("WallButton")
    probe("navchange")
    yield from left((0,-200))
    yield from press("Escape")
    yield from wait(.3)
    check(page)
    assert not s["held"] and s["tool"]=="None"
    note("Мини-карта сохраняет цель, отмена ожидающей команды, отложенная установка и отмена")
    yield from button("WallButton")
    probe("navchange")
    yield from left((0,-200))
    yield from button("GateButton")
    yield from wait(.4)
    assert s["held"]==3 and s["tool"]=="Gate"
    yield from press("Tab")
    yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Работа при смене роли")
    yield from press("Tab")
    check(common|builders)
    yield from button("BuildButton")
    other=(1920,1080) if width==1280 else (1280,720)
    yield from resize(*other)
    check(page)
    yield from button("BackButton")
    yield from resize(width,height)
    yield from button("AttackButton")
    yield from reset()
    check(common|builders)
    yield from plan_button("WallButton")
    mouse("down",(0,-200))
    yield
    probe("hurt survivor 100")
    yield
    mouse("up",(0,-200))
    yield from frames(3)
    check(set())
    assert s["finished"] and not s["held"] and not s["orders"]
    note("Новый контур сохранился после старой установки, Tab, размер окна, сброс и итог")
