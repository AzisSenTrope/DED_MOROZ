# CA-02, CA-04 и RC-03. Ввод через Slate в TestCourtyard, запуск через yard_play.py.
def attack():
    origin = (-160, -600)
    aim = (-300, -600)
    destination = (-160, -320)

    def prepare():
        probe("warp santa -160 -600")
        yield from frames(3)
        if s["active"] != "santa":
            yield from press("Tab")
        assert near(s["santa"]["pos"], origin, 5)

    def strike():
        yield from left(s["survivor"]["pos"])
        yield from until(lambda: s["santa"]["windup"], "Замах по строителю")
        assert not s["santa"]["route"] and s["survivor"]["hp"] == 100

    def dash():
        mouse("move", aim)
        yield
        yield from press("Q")
        mouse("move", destination)

    # Оба варианта проверяются в одном запуске и дают раздельную диагностику.
    yield from prepare()
    yield from strike()
    yield from dash()
    santa = s["santa"]
    held = santa["windup"] and not santa["dash"] and near(santa["pos"], origin, 5)
    yield from until(lambda: not s["santa"]["windup"], "Контакт перед готовым Q")
    santa = s["santa"]
    ready_ok = (held and s["survivor"]["hp"] == 88 and near(santa["pos"], (-620, -600), 8)
                and 3.95 <= santa["dash"] <= 4 and not santa["route"])
    note(f"Готовый Q после удара {ready_ok}, ожидание {held}, здоровье {s['survivor']['hp']}, "
         f"точка {santa['pos']}, восстановление {santa['dash']:.3f}")

    yield from reset()
    yield from prepare()
    yield from dash()
    assert s["santa"]["dash"] > 3
    yield from prepare()
    yield from until(lambda: s["santa"]["dash"] <= .29, "Остаток восстановления меньше замаха")
    yield from strike()
    yield from left(destination)
    remaining = s["santa"]["dash"]
    assert 0 < remaining < .29
    yield from dash()
    assert s["santa"]["dash"] > 0
    yield from until(lambda: not s["santa"]["windup"] and not s["santa"]["dash"], "Готовность к контакту")
    santa = s["santa"]
    rejected_ok = (s["survivor"]["hp"] == 88 and near(santa["pos"], origin, 15) and santa["route"])
    note(f"Неготовый Q сохранил приказ {rejected_ok}, остаток при нажатии {remaining:.3f}, "
         f"здоровье {s['survivor']['hp']}, точка {santa['pos']}, движение {santa['route']}")
    assert ready_ok and rejected_ok, (ready_ok, rejected_ok)
    yield from until(lambda: near(s["santa"]["pos"], destination), "Выполнено движение после отказа Q")

    def idle():
        santa = s["santa"]
        return not any(santa[key] for key in ("deferred", "windup", "route", "attack", "dash"))

    def check_waiting():
        santa = s["santa"]
        assert santa["windup"] and santa["deferred"] and not santa["route"] and not santa["dash"]
        assert santa["pose"] == "Windup"

    yield from reset()
    yield from press("Tab")
    yield from left(s["survivor"]["pos"])
    yield from until(lambda: s["santa"]["route"], "Подход к цели")
    assert not s["santa"]["windup"]
    yield from left((-420, -800))
    assert not s["santa"]["attack"] and not s["santa"]["deferred"]
    yield from until(lambda: near(s["santa"]["pos"], (-420, -800)), "Отмена подхода")
    assert s["survivor"]["hp"] == 100
    note("Новый приказ во время подхода немедленно заменил атаку")

    yield from reset()
    yield from prepare()
    yield from strike()
    # При 30 Гц до контакта всего 10 кадров. Отпускаем Q в кадре нажатия ЛКМ.
    mouse("move", aim)
    probe("key Q down")
    yield
    check_waiting()
    probe("key Q up")
    yield from left(aim)
    yield from left(destination)
    check_waiting()
    assert any("ожидает" in str(label).lower() for label in s["hud"].values()), s["hud"]
    yield from shot(f"attack-waiting-{width}")
    # Дом внутри двора даёт именно отказ пути, даже если за границей карты нет попадания.
    yield from left((-400, 0))
    check_waiting()
    assert "перекрыт" in s["notice"].lower(), s["notice"]
    assert near(s["santa"]["pos"], origin, 3) and s["survivor"]["hp"] == 100
    yield from until(lambda: not s["santa"]["windup"], "Контакт по строителю")
    assert s["survivor"]["hp"] == 88 and s["santa"]["route"] and not s["santa"]["deferred"]
    assert not any("ожидает" in str(label).lower() for label in s["hud"].values())
    yield from until(lambda: near(s["santa"]["pos"], destination), "Последний допустимый клик")
    assert not s["santa"]["dash"] and s["survivor"]["hp"] == 88
    note("Рывок заменён движением, недоступная точка не затёрла второй клик")

    # Исходная цель уничтожена в середине замаха. Приказ и интервал сохраняются.
    yield from reset()
    probe("group")
    probe("warp santa -100 -760")
    yield from frames(3)
    yield from press("Tab")
    yield from left(s["extra"]["pos"])
    yield from until(lambda: s["santa"]["windup"], "Замах по бойцу")
    start = s["time"]
    yield from left(destination)
    probe("remove")
    yield from frames(2)
    check_waiting()
    yield from until(lambda: not s["santa"]["windup"], "Контакт после потери цели")
    contact = s["time"]
    assert contact - start >= .27 and s["santa"]["route"] and not s["santa"]["deferred"]
    yield from left(s["survivor"]["pos"])
    yield from until(lambda: s["santa"]["windup"], "Повтор после промаха")
    assert s["time"] - contact >= .55 and s["survivor"]["hp"] == 100
    note(f"Потеря бойца, срок до промаха {contact-start:.3f}, новый замах через {s['time']-contact:.3f}")

    for action in ("remove", "tab", "release", "hold"):
        yield from reset()
        yield from prepare()
        probe("group")
        yield from frames(2)
        yield from strike()
        target = s["extra"]["pos"]
        mouse("down", target)
        yield
        check_waiting()
        if action == "remove":
            probe("remove")
        elif action == "tab":
            yield from press("Tab")
            assert s["active"] == "survivor"
        elif action == "release":
            mouse("up", target)
            yield
        yield from until(lambda: s["survivor"]["hp"] == 88, "Контакт по первой цели")
        assert not s["santa"]["deferred"]
        if action == "remove":
            yield from wait(1)
            assert idle()
        else:
            yield from until(lambda: s["extra"]["hp"] == 88, "Удар по второй цели")
            yield from until(lambda: s["extra"]["hp"] == 76, "Повтор по второй цели")
        if action != "release":
            mouse("up", target)
            yield
        if action != "remove":
            if action == "tab":
                yield from press("Tab")
            yield from left(destination)
            yield from until(lambda: not s["santa"]["route"], "Завершение движения после второй цели", 3)
            assert near(s["santa"]["pos"],destination)
        yield from wait(.95)
        assert idle() and s["survivor"]["hp"] == 88
        if action != "remove":
            assert s["extra"]["hp"] == 76
        note(f"Смена цели, сценарий {action}")

    for action in ("death", "reset", "victory"):
        yield from reset()
        yield from prepare()
        yield from strike()
        yield from dash()
        check_waiting()
        if action == "death":
            probe("hurt santa 100")
            yield from until(lambda: s["revive"], "Выбытие на замахе")
            assert idle()
            yield from button("ReviveButton")
        elif action == "victory":
            probe("hurt survivor 90")
            yield from until(lambda: s["finished"], "Итог при разрешении контакта")
        else:
            yield from reset()
        yield from wait(.8)
        assert idle() and s["santa"]["hp"] == 100
        assert near(s["santa"]["pos"], origin if action == "victory" else (-400, -400))
        assert s["survivor"]["hp"] == (0 if action == "victory" else 100)
        note(f"Замах и Q погашены, сценарий {action}")

    yield from reset()
    yield from button("WallButton")
    yield from left((0, 0))
    yield from until(lambda: structure(0, 0) and structure(0, 0)["complete"] and not s["nav_pending"],
                     "Готовая стена в центральном проходе")
    probe("warp survivor 0 -330")
    probe("warp santa 0 300")
    yield from frames(3)
    yield from right(s["santa"]["pos"])
    yield from until(lambda: s["balls"] == 1, "Выпуск в сторону готовой стены")
    launched = s["time"]
    yield from right((0,-730))
    assert s["balls"] == 1 and s["survivor"]["route"]
    yield from until(lambda: not s["balls"], "Столкновение со стеной")
    assert .1 < s["time"] - launched < .22 and s["santa"]["hp"] == 100
    assert structure(0,0)["hp"] == 8
    note("Выпущенный снежок встретил стену после нового приказа")
    probe("warp survivor 400 -600")
    probe("warp santa 0 -190")
    yield from frames(3)
    yield from press("Tab")
    yield from left((0, 0, 110))
    yield from until(lambda: s["santa"]["windup"], "Удар по стене")
    yield from left((0, -420))
    check_waiting()
    yield from until(lambda: structure(0, 0)["hp"] == 6, "Один контакт по стене")
    assert s["santa"]["route"] and not s["santa"]["deferred"]
    yield from until(lambda: near(s["santa"]["pos"], (0, -420)), "Отход от стены")
    probe("variant 6")
    yield from left((0, 0, 110))
    yield from until(lambda: s["santa"]["windup"], "Последний удар по стене")
    yield from left((0, 300))
    check_waiting()
    yield from until(lambda: not structure(0, 0), "Падение стены")
    assert s["nav_pending"] and not s["santa"]["route"]
    yield from until(lambda: s["santa"]["route"], "Маршрут после обновления навигации")
    assert not s["nav_pending"] and not s["santa"]["deferred"]
    yield from until(lambda: s["santa"]["pos"][1] >= 0, "Проход через пролом", 2)
    assert abs(s["santa"]["pos"][0]) < 70
    yield from until(lambda: near(s["santa"]["pos"], (0, 300)), "Движение за стену")
    note("Один удар по стене с отходом, добивание и отложенный приказ через пролом")

    yield from reset()
    probe("warp santa 500 600")
    probe("warp survivor 340 600")
    yield from frames(3)
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from strike()
    yield from left((600, 1000))
    check_waiting()
    yield from until(lambda: s["arena"], "Отложенный вход на арену")
    assert s["survivor"]["hp"] == 88
    probe("warp santa 0 3810")
    console("slomo 10")
    yield from until(lambda: s["finish_at"] - s["time"] < 2, "Окончание попытки", 60)
    console("slomo 1")
    yield from until(lambda: s["finish_at"] - s["time"] <= .26, "Замах у границы времени")
    yield from left((0, 4000, 110))
    yield from until(lambda: s["santa"]["windup"], "Замах по рубежу", .2)
    yield from left((0, 3500))
    check_waiting()
    yield from until(lambda: not s["arena"], "Выход по времени до контакта")
    yield from wait(.6)
    assert idle() and structure(0, 4000)["hp"] == 8 and near(s["santa"]["pos"], (600, 600))
    note("Вход отложен до удара, окончание попытки очистило новый замах и движение")
