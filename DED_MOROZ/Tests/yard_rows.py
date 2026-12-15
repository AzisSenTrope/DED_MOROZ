def rows():
    def drag(a,b,price,valid):
        mouse("down",a)
        yield
        mouse("hold",b)
        yield from frames(3)
        assert s["preview_cost"]==price and bool(s["preview_error"]) != valid
        mouse("up",b)
        yield from frames(3)
    for i,(kind,price) in enumerate((("Wall",3),("Gate",4),("Tower",5),("Ice",5))):
        if i:
            yield from reset()
        yield from button(kind+"Button")
        yield from drag((200,-800),(200,-400),3*price,True)
        assert s["tool"]=="None" and s["reserved"]==3*price
        yield from until(lambda: s["working"],"Начало работы")
        # Новая полоса пересекает занятую среднюю клетку. Отказ не меняет резерв.
        probe("warp santa 400 -600")
        yield from frames(3)
        yield from button(kind+"Button")
        yield from drag((400,-400),(400,-800),3*price,False)
        assert s["tool"]!="None" and s["working"] and "занята" in s["notice"].lower()
        assert s["reserved"]==3*price and s["materials"]==24-3*price
        assert not any(structure(400,y) for y in (-400,-600,-800))
        if i%2:
            yield from press("Escape")
        else:
            yield from right((400,-800))
        assert s["tool"]=="None" and s["working"]
        yield from until(lambda: structure(200,-600) and s["working"],"Вторая секция",10)
        assert structure(200,-800)["complete"] and s["reserved"]==2*price
        yield from right((0,-1200))
        yield from until(lambda: not s["working"] and not s["reserved"], "Прерывание")
        assert structure(200,-800)["complete"] and not structure(200,-600)
        assert not structure(200,-400) and s["materials"]==24-price
        note(f"{kind}, отказ всего ряда, отмена, остаток {s['materials']}")
