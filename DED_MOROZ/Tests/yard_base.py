def base():
    def choose(pos):
        yield from left(pos)
        yield from frames(5)

    def plan(kind,x,y):
        yield from plan_button(kind+"Button")
        yield from left((x,y))
        yield from until(lambda: structure(x,y) and structure(x,y)["complete"],kind,18)
        yield from until(lambda:not s["nav_pending"],"Сеть")
        note(kind+" готово")
    yield from plan("Headquarters",200,-1000)
    yield from choose((200,-1000,90))
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==1,"Рабочий")
    yield from choose(s["extra"]["pos"])
    yield from right((600,-1400,60))
    yield from until(lambda:s["extra"]["wood"]==4,"Груз")
    assert s["materials"]==30
    yield from until(lambda:s["materials"]==34,"Доставка дерева")
    yield from right((800,-1000,60))
    yield from until(lambda:s["extra"]["metal"]==1,"Металл")
    assert s["metal"]==0
    yield from until(lambda:s["metal"]==1,"Доставка металла")
    # После первой сдачи новый цикл остаётся активным. Для проверки точной цены оставляем одну порцию.
    yield from button("StopButton")
    assert s["metal"]==1 and "source" not in s["extra"]
    note("Доставлены дерево и металл")
    yield from choose(s["survivor"]["pos"])
    yield from plan("Generator",200,-600)
    yield from plan("Wall",0,0)
    yield from plan("Barracks",-400,-600)
    yield from choose((-400,-600,80))
    yield from button("HireButton")
    yield from until(lambda:s["fighters"]==2,"Солдат")
    assert s["gold"]>=10
    # Солдат теперь выходит у фасада казармы, ниже нижней границы поля.
    assert near(s["extra2"]["pos"],(-600,-600))
    yield from pan(-1,0,.24)
    probe("key LeftShift down")
    yield
    yield from choose(s["extra"]["pos"])
    yield from choose(s["extra2"]["pos"])
    probe("key LeftShift up")
    yield
    assert s["units"]==2
    yield from button("HoldButton")
    assert s["extra"]["hold"] and s["extra2"]["hold"]
    yield from choose(s["survivor"]["pos"])
    yield from plan("Workshop",-200,-200)
    yield from choose((-200,-200,90))
    yield from button("Strength")
    assert s["metal"]==0
    yield from button("Cancel0")
    assert s["metal"]==1
    yield from button("Strength")
    yield from button("Strength")
    assert "Уже" in s["notice"]
    yield from until(lambda:structure(0,0)["max"]==12,"Усиление")
    assert structure(0,0)["hp"]==12
    note("Сбор, отмена исследования, защита от дубля, 12/12 у старой стены")
    yield from shot(f"base-{width}")
    yield from choose(s["survivor"]["pos"])
    wood=s["materials"]
    yield from plan("Tower",400,-200)
    assert s["materials"]==wood-5 and not s["held"]
    note("Башня у прохода за 5 дерева")
    yield from shot(f"tower-{width}")
