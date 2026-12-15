# Проверки RC-02, RC-03, SD-02–06 и SD-10 через события Slate в PIE.
def orders():
    yield from right((-200,-1000,90))
    assert "недоступна" in s["notice"] and not s["survivor"]["attack"]
    assert s["orders"] == 0 and not s["survivor"]["route"]
    yield from pan(0,1,.65)
    yield from right((600,1000))
    yield from until(lambda: near(s["survivor"]["pos"], (600,1000)), "Движение на отметку входа")
    assert not s["arena"]
    note("Громкоговоритель недоступен, отметка входа задаёт только движение")

    yield from reset()
    yield from right(s["santa"]["pos"])
    yield from until(lambda:s["survivor"]["windup"], "Замах до отмены")
    yield from right((0,-770))
    yield from wait(.4)
    assert not s["survivor"]["attack"] and s["survivor"]["throws"]==0 and s["santa"]["hp"]==100
    yield from shot("cancel")
    yield from reset()
    yield from button("TowerButton")
    yield from left((200,-600))
    assert s["tool"]=="None"
    yield from until(lambda:structure(200,-600) and structure(200,-600)["complete"], "Башня")
    yield from until(lambda:not s["nav_pending"], "Ожидание навигации")
    yield from right(s["santa"]["pos"])
    yield from until(lambda:s["survivor"]["windup"], "Первый замах")
    yield from wait(.13)
    yield from shot("throw-windup")
    yield from until(lambda:s["survivor"]["throws"]==1, "Первый бросок")
    assert s["survivor"]["pose"]=="Contact"
    yield from frames(5)
    yield from shot("throw")
    yield from left((200,-600,80))
    assert s["selected"]=="Tower"
    yield from press("Tab")
    yield from left((-400,-1350))
    yield from until(lambda: s["survivor"]["throws"] >= 2, "Повтор при смене сторон")
    assert s["survivor"]["attack"]
    yield from press("Tab")
    assert s["selected"]=="Tower" and s["survivor"]["attack"]
    yield from left(s["survivor"]["pos"])
    yield from right((0,-890))
    shots=s["survivor"]["throws"]
    yield from wait(1.3)
    assert not s["survivor"]["attack"] and shots==s["survivor"]["throws"]
    note("Приказ пережил осмотр и Tab, движение отменило повтор")

    yield from reset()
    probe("warp survivor 0 -330")
    probe("warp santa 0 -1050")
    yield from frames(3)
    yield from right(s["santa"]["pos"])
    yield from until(lambda:s["survivor"]["throws"]==1, "Бросок перед отходом")
    yield from press("Tab")
    yield from left((0,-1370))
    yield from until(lambda:s["survivor"]["route"], "Повторный подход")
    yield from until(lambda:s["survivor"]["throws"]==2, "Бросок после подхода")
    probe("hurt santa 100")
    yield from wait(.8)
    assert s["active"]=="survivor" and not s["survivor"]["attack"]
    assert not s["survivor"]["route"] and s["santa"]["pose"]=="Falling"
    yield from shot("fallen")
    yield from button("ReviveButton")
    yield from wait(1.5)
    assert not s["survivor"]["attack"] and s["survivor"]["throws"]==2
    note("Новый подход, второй бросок, остановка при выбытии и после возврата")

    yield from reset()
    probe("warp santa 200 -200")
    yield from frames(3)
    yield from button("GateButton")
    yield from left((0,-200))
    assert s["tool"]=="None" and "подход" in s["hud"]["Status"]
    yield from until(lambda:s["working"],"Строительство ворот")
    yield from right((0,-200,90))
    assert "строится" in s["notice"] and s["reserved"]==4 and s["working"]
    for key in ("right","Escape"):
        yield from button("WallButton")
        mouse("down", (200,-600))
        yield
        mouse("hold", (400,-600))
        yield from frames(2)
        if key=="right":
            yield from right((400,-600))
        else:
            yield from press(key)
        mouse("up", (400,-600))
        yield from frames(3)
        assert s["tool"]=="None" and s["reserved"]==4 and s["working"] and s["orders"]==1
    yield from press("Tab")
    yield from left((0,-200,90))
    yield from until(lambda: s["santa"]["windup"], "Замах Клауса")
    yield from wait(.18)
    yield from shot("strike-windup")
    yield from until(lambda: structure(0,-200)["hp"]==6, "Удар по воротам")
    assert s["santa"]["pose"]=="Contact"
    yield from shot("strike")
    yield from left((360,-360))
    yield from press("Tab")
    yield from until(lambda: structure(0,-200)["complete"] and not s["nav_pending"], "Готовые повреждённые ворота")
    assert not s["working"] and not structure(0,-200)["open"]
    yield from right((0,-200,80))
    yield from until(lambda:s["working"] and s["repair"], "Ремонт ворот")
    assert s["remaining"]==2 and s["reserved"]==1
    yield from wait(.64)
    yield from shot("repair")
    assert .35<s["progress"]<.55 and structure(0,-200)["hp"]==6
    yield from until(lambda:not s["working"], "Завершение ремонта")
    assert structure(0,-200)["hp"]==8 and not structure(0,-200)["open"] and s["materials"]==19
    yield from button("WallButton")
    yield from left((0,-600))
    yield from until(lambda:s["working"], "Стройка перед открытием")
    yield from right((0,-200,80))
    assert "не нужен" in s["notice"] and s["working"] and s["reserved"]==3
    yield from left((0,-200,80))
    yield from frames(2)
    assert s["selected"]=="Gate" and "ToggleButton" in s["hud"]
    yield from button("ToggleButton")
    assert structure(0,-200)["open"] and s["working"] and s["reserved"]==3
    probe("warp santa 0 -200")
    yield from frames(3)
    yield from button("ToggleButton")
    assert "занят" in s["notice"] and s["working"] and s["reserved"]==3
    yield from shot("occupied")
    probe("warp santa 200 -200")
    yield from frames(3)
    yield from button("ToggleButton")
    assert not structure(0,-200)["open"] and s["working"] and s["reserved"]==3
    yield from left(s["survivor"]["pos"])
    yield from right((180,-780))
    yield from until(lambda:not s["working"],"Отмена стройки")
    assert s["materials"]==19 and not s["reserved"] and not structure(0,-600)
    yield from shot("interrupted")
    yield from reset()
    yield from button("WallButton")
    yield from left((0,-200))
    yield from until(lambda:s["working"], "Стройка перед сбросом")
    yield from reset()
    yield from wait(6.5)
    assert not structure(0,-200) and not s["working"] and not s["reserved"]
    note("Сброс во время работы погасил таймер и шкалу")
    note("Недострой, обе отмены размещения, ремонт ворот, сохранение работы при переключении и отказе")
