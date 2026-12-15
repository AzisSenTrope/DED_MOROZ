def hero():
    def center():
        yield from press("SpaceBar")
        yield from frames(5)
    def walk(point):
        yield from center()
        yield from left(point)
        yield from until(lambda:near(s["santa"]["pos"],point),f"Путь к {point}")
        yield from wait(.3)
    exec(compile((project/"Tests/yard_quests.py").read_text(encoding="utf-8"),"quests","exec"),globals())
    yield from quests()
    assert s["points"]==4 and not s["power"]
    yield from center()
    item=next(v for v in s["structures"] if v["kind"]=="Loot" and v["pos"][0]==600)
    yield from left(item["pos"][:2]+[24])
    yield from until(lambda:s["bag"][0]==2,"Добыча арены")
    yield from walk((300,600))
    yield from walk((0,600))
    yield from walk((-300,720))
    yield from walk((-600,800))
    yield from button("Shop")
    yield from button("Buy3")
    yield from press("I")
    yield from frames(3)
    yield from button("Cell1")
    yield from button("Slot0")
    assert s["power"]==2 and s["purse"]==16
    yield from press("T")
    yield from frames(4)
    for node,key in [(2,0),(6,8)]:
        yield from button(f"Node{node}")
        yield from button("Learn")
        yield from button(f"Bind{key}")
        assert s["bar"][key]==node
    yield from press("Tab")
    yield from frames(4)
    yield from plan_button("WallButton")
    yield from left((0,0))
    yield from until(lambda:structure(0,0) and structure(0,0)["complete"],"Стена")
    yield from press("Tab")
    yield from walk((0,180))
    yield from center()
    mouse("move",(0,0,90))
    yield from press("One")
    yield from until(lambda:structure(0,0)["hp"]<8,"Тяжёлый контакт")
    assert structure(0,0)["hp"]==1
    yield from left((0,0,90))
    yield from until(lambda:not structure(0,0),"Пролом")
    yield from walk((0,-300))
    assert s["xp"]==16
    before=[s[k] for k in ("bag","power","purse","xp","points","bar")]
    probe("hurt santa 100")
    yield from frames(4)
    console("slomo 10")
    yield from wait(61)
    console("slomo 1")
    yield from frames(4)
    assert s["active"]=="survivor" and s["santa"]["hp"]==100
    assert [s[k] for k in ("bag","power","purse","xp","points","bar")]==before
    note("Награда, покупка, экипировка, узлы, удар 7, пролом, развитие после выбытия")
