# Запуск через yard_play.py, YARD_SCENE=rts. Мировой ввод и кнопки идут через Slate.
def rts():
    def screen(phase, x, y):
        probe(f"screen {phase} {x} {y}")

    def shift(point):
        probe("key LeftShift down")
        yield
        yield from left(point)
        probe("key LeftShift up")
        yield

    def box(start, end, capture=None):
        mouse("down", start)
        yield
        mouse("hold", end)
        yield from frames(2)
        assert s["marquee"]
        if capture:
            yield from shot(capture)
        mouse("up", end)
        yield from frames(2)
        assert not s["marquee"]

    def ignored(targets):
        before = s["orders"]
        for target in targets:
            yield from right(target)
        assert s["orders"] == before and not s["survivor"]["attack"]
        assert not s["survivor"]["route"] and not s["reserved"]

    def tools():
        return {key for key in ("WallButton", "TowerButton", "IceButton", "GateButton") if key in s["hud"]}

    yield from frames(3)
    assert s["units"] == 1 and len(tools()) == 4 and s["selected"] == "None", s["hud"]
    assert s["view"] == "free" and s["active"] == "survivor"
    initial = [0, -600]
    lens = [-65, 0, 0, 90]
    assert near(s["focus"], initial, 1) and math.dist(s["camera"], lens) < 0.1
    assert s["focused"], (s["focused"], s["app"])
    unit = s["survivor"]["pos"]
    enemy = s["santa"]["pos"]
    empty = (0, -350)
    mouse("move", unit)
    yield from frames(3)
    assert s["hover"] != "None" and "Строитель" in s["hud"]["Selection"]
    yield from shot(f"rts-unit-{width}")

    # На кнопке ЛКМ открывает только контур, ПКМ поверх неё даже не отменяет контур.
    yield from button("WallButton")
    assert s["tool"] == "Wall" and s["units"] == 1 and s["orders"] == 0
    probe("button rightdown WallButton")
    yield
    probe("button rightup WallButton")
    yield
    assert s["tool"] == "Wall" and s["units"] == 1 and s["orders"] == 0
    yield from press("Escape")
    assert s["tool"] == "None"
    for phase in ("down", "up", "rightdown", "rightup"):
        screen(phase, int(width * .06), int(height * .08))
        yield
    assert s["units"] == 1 and s["orders"] == 0
    note("ЛКМ и ПКМ над HUD не изменили приказ и выделение")

    yield from left(empty)
    assert not s["units"] and not tools() and "Нет выделения" in s["hud"]["Selection"]
    yield from ignored([empty, enemy])
    # Начало чуть правее центра юнита, поэтому рамка от этой точки оставляет центр снаружи.
    x, y = width // 2 + 4, height // 2
    for distance, count in ((7, 1), (8, 0)):
        screen("down", x, y)
        yield
        screen("hold", x + distance, y)
        yield from frames(2)
        assert s["marquee"] == (distance == 8), (distance, s["marquee"])
        screen("up", x + distance, y)
        yield from frames(2)
        assert s["units"] == count and s["orders"] == 0
    yield from left(unit)
    yield from shift(empty)
    yield from shift(enemy)
    assert s["units"] == 1
    yield from box((300, -300), (400, -450))
    assert not s["units"]
    yield from left(unit)
    yield from left(enemy)
    assert not s["units"] and not s["survivor"]["attack"]
    yield from left(unit)
    note("Проверены порог 7/8 px, пустая рамка, чужая цель и Shift")

    edge = (width - 5, height // 2)
    center = (width // 2, height // 2)
    for placing in (False, True):
        if placing:
            yield from button("WallButton")
        mouse("down", (200, -600))
        yield
        screen("hold", *edge)
        yield from wait(.25)
        assert near(s["focus"], initial, 1) and s["marquee"] != placing
        yield from press("Tab")
        assert s["view"] == "free" and s["active"] == "santa" and not s["marquee"] and s["tool"] == "None"
        screen("up", *center)
        yield
        yield from press("Tab")
        assert s["units"] == 1 and s["orders"] == 0 and not s["reserved"]
    probe("blur")
    yield
    screen("move", *edge)
    yield from wait(.25)
    assert not s["focused"] and near(s["focus"], initial, 1)
    screen("move", *center)
    probe("focus")
    yield from frames(2)
    assert s["focused"]
    note("Камера неподвижна при рамке, протяжке и потере фокуса. Tab погасил отпускание")

    screen("move", *edge)
    yield from until(lambda: s["focus"][1] > initial[1], "Начало прокрутки", 1)
    first, t0 = s["focus"], s["time"]
    yield from wait(.4)
    speed = (s["focus"][1] - first[1]) / (s["time"] - t0)
    assert abs(speed - 900) < 1, speed
    screen("move", *center)
    yield from frames(2)
    shifted = s["focus"]
    screen("wheel", *center)
    yield from left(unit)
    yield from right((0, -850))
    assert s["marker"] and s["orders"] == 1
    yield from shot(f"rts-move-{width}")
    yield from until(lambda: near(s["survivor"]["pos"], (0, -850)), "Юнит идёт независимо от камеры")
    yield from wait(.9)
    assert not s["marker"] and near(s["focus"], shifted, 1)
    yield from press("Tab")
    assert s["view"] == "free" and s["active"] == "santa" and "Selection" not in s["hud"]
    yield from left((-400, -700))
    screen("move", *edge)
    yield from until(lambda: near(s["santa"]["pos"], (-400, -700)), "Движение Клауса")
    screen("move", *center)
    yield from press("Tab")
    assert near(s["focus"], shifted, 1) and s["units"] == 1
    assert math.dist(s["camera"], lens) < 0.1
    screen("move", *edge)
    yield from until(lambda: s["focus"][1] >= 1500, "Правая граница двора", 3)
    yield from wait(.3)
    assert near(s["focus"], (0, 1500), 1)
    screen("move", *center)
    yield from reset()
    assert near(s["focus"], initial, 1) and s["units"] == 1
    note(f"Скорость {speed:.2f} см/с, граница Y=1500, камера сохранена при Tab и восстановлена сбросом")

    tower = (200, -600, 90)
    yield from button("TowerButton")
    yield from left((200, -600))
    yield from until(lambda: structure(*tower[:2]) and structure(*tower[:2])["complete"], "Постройка башни", 12)
    yield from until(lambda: not s["nav_pending"], "Навигация после стройки")
    probe("warp santa 200 -355")
    yield from frames(3)
    yield from press("Tab")
    yield from left(tower)
    yield from until(lambda: structure(*tower[:2])["hp"] == 6, "Один удар по башне")
    yield from press("Tab")
    probe("warp santa -280 -390")
    yield from frames(3)
    enemy = s["santa"]["pos"]
    mouse("move", tower)
    yield from frames(3)
    assert s["hover"] != "None"
    yield from left(tower)
    assert s["selected"] == "Tower" and not s["units"] and not tools()
    assert "Башня" in s["hud"]["Selection"] and "6 / 8" in s["hud"]["Selection"]
    yield from shot(f"rts-tower-{width}")
    yield from ignored([empty, enemy, tower])
    yield from box((320, -780, 96), (100, -430, 96))
    assert not s["units"] and s["selected"] == "Tower"
    yield from ignored([tower])
    note("Наведение и осмотр башни, рамка только вокруг неё. Без исполнителя нет движения, атаки и ремонта")

    probe("group")
    yield from frames(3)
    extra = s["extra"]["pos"]
    yield from box((380, -1100, 96), (-430, -200, 96), f"rts-box-{width}")
    assert s["units"] == 2 and s["selected"] == "None" and not tools()
    assert "2" in s["hud"]["Selection"]
    yield from shot(f"rts-group-{width}")
    yield from shift(extra)
    assert s["units"] == 1 and len(tools()) == 4
    yield from shift(extra)
    assert s["units"] == 2
    yield from shift(tower)
    assert not s["units"] and s["selected"] == "Tower"
    yield from shift(extra)
    assert s["units"] == 1 and s["selected"] == "None" and not tools()
    yield from right(tower)
    assert "одного строителя" in s["notice"] and not s["reserved"] and not s["extra_orders"]
    yield from shift(s["survivor"]["pos"])
    assert s["units"] == 2 and not tools()
    before = s["orders"], s["extra_orders"]
    yield from right(tower)
    assert "одного строителя" in s["notice"] and not s["reserved"] and s["materials"] == 19
    assert (s["orders"], s["extra_orders"]) == before
    note("Shift меняет группу, башня выбирается отдельно. Группе недоступны размещение и ремонт")

    # Сдвиг камеры и ровно один приказ каждому в новом обзоре.
    screen("move", *edge)
    yield from wait(.25)
    screen("move", *center)
    yield from frames(2)
    assert s["focus"][1] > initial[1] + 100 and s["units"] == 2
    # Поднять обе цели над местом уведомлений редактора в закадровом PIE.
    yield from pan(-1, 0, .28)
    yield from right((-220, -730))
    assert (s["orders"], s["extra_orders"]) == (before[0]+1, before[1]+1)
    assert s["survivor"]["route"] and s["extra"]["route"]
    yield from wait(.16)
    assert not near(s["survivor"]["pos"], unit, 10) and not near(s["extra"]["pos"], extra, 10)
    yield from right(enemy)
    assert s["marker"] and s["survivor"]["attack"] and s["extra"]["attack"]
    yield from shot(f"rts-attack-{width}")
    yield from until(lambda: min(s["survivor"]["throws"], s["extra"]["throws"]) >= 2,
                     "Повтор броска обоих участников без второго ПКМ", 4)
    assert (s["orders"], s["extra_orders"]) == (before[0]+2, before[1]+2)
    note(f'Приказы {before} → {(s["orders"], s["extra_orders"])}, броски {(s["survivor"]["throws"], s["extra"]["throws"])}')
    probe("remove")
    yield from until(lambda: s["units"] == 1, "Удаление потерянного юнита", 1)
    assert len(tools()) == 4 and "Строитель" in s["hud"]["Selection"]
    yield from reset()
    note("Удаление временного участника вернуло кнопки строительства")
