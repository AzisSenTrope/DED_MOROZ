# Запуск через yard_play.py, YARD_SCENE=defense.
# Стартовые позиции задаём пробой. Все команды после подготовки проходят через Slate.
import os


def defense():
    def setup(role, x, y):
        probe(f"warp {role} {x} {y}")
        yield from frames(4)
        assert near(s[role]["pos"], (x, y)), (role, s[role])

    def build(kind, x, y):
        yield from button(kind + "Button")
        yield from click((x, y, 0))
        yield from until(lambda: structure(x, y) and structure(x, y)["complete"],
                         f"{kind} готова в {x}, {y}", 14)
        yield from until(lambda: not s["nav_pending"], "Навигация готова")

    def row(x, y, end_x, picture=False):
        yield from button("WallButton")
        mouse("down", (x, y, 0))
        yield from frames(3)
        mouse("hold", (end_x, y, 0))
        yield from frames(3)
        if picture:
            yield from shot("defense-preview")
        mouse("up", (end_x, y, 0))
        yield from frames(3)

    def toggle(x, y):
        if s["selected"] != "Gate":
            yield from left((x, y + 67, 70))
            yield from frames(2)
        assert s["selected"] == "Gate", s["selected"]
        yield from button("ToggleButton")

    def breach(x, y, through_y, profile=None):
        target = (x, y, 110)
        if profile:
            yield from shot(f"{profile}-before")
        mouse("down", target)
        yield from until(lambda: not structure(x, y), "Пролом", 8)
        opened = s["time"]
        mouse("up", target)
        yield from frames(1)
        yield from click((x, through_y, 0))
        if profile:
            yield from until(lambda: s["time"] - opened >= 0.3, "Падение секции", 1)
            yield from shot(f"{profile}-fall")
        yield from until(lambda: s["santa"]["pos"][1] >= y + 100, "Первый клик в пролом", 3)
        elapsed = s["time"] - opened
        assert elapsed < 3 and abs(s["santa"]["pos"][0] - x) < 70, s["santa"]
        note(f"Через пролом за {elapsed:.3f} с")
        yield from shot(f"{profile or 'defense'}-breach")

    if os.getenv("YARD_WALL_ONLY") == "1":
        # Один и тот же бюджет и ракурс для двух вариантов обломков.
        yield from setup("santa", 0, -1200)
        yield from setup("survivor", -600, -640)
        console("r.GPUCsvStatsEnabled 1")
        console("csvprofile start")
        yield from wait(3)
        yield from build("Gate", -600, -200)
        yield from build("Tower", -400, -200)
        yield from setup("survivor", 400, -640)
        yield from build("Ice", 400, -200)
        yield from setup("survivor", 0, -640)
        yield from row(-200, -200, 200)
        # Всё движение камеры приходится на возведение первой секции.
        yield from wait(1.5)
        assert s["working"]
        yield from pan(0,1,.6)
        yield from pan(0,-1,.6)
        assert s["working"] and near(s["focus"], (0,-600), 20)
        yield from until(lambda: structure(200, -200) and structure(200, -200)["complete"],
                         "Готовы 3 стены, 2 башни и ворота", 28)
        assert s["materials"] == 1 and not s["reserved"]
        yield from setup("survivor", 600, -640)
        yield from setup("santa", 0, -415)
        yield from press("Tab")
        yield from press("SpaceBar")
        yield from frames(178)
        variant = "chaos" if "-yardchaos" in unreal.SystemLibrary.get_command_line().lower().split() else "simple"
        yield from breach(0, -200, 200, variant)
        yield from wait(4)
        console("csvprofile stop")
        yield from wait(3)
        note("Сопоставимый замер завершён")
        return

    # Оба прохода закрыты. Открытие должно сразу принять первый клик без обхода.
    yield from build("Wall", 0, 0)
    yield from click((0, 340, 0))
    yield from until(lambda: abs(s["survivor"]["pos"][1]) < 45, "Обход стены")
    assert abs(s["survivor"]["pos"][0] + 800) < 70, s["survivor"]
    yield from until(lambda: near(s["survivor"]["pos"], (0, 340)), "Подход в обход")
    yield from pan(-1, 0, .52)
    yield from setup("survivor", -800, -500)
    yield from build("Gate", -800, 0)
    assert not structure(-800, 0)["open"] and s["materials"] == 17
    yield from click((-800, 340, 0))
    yield from wait(0.35)
    assert not s["survivor"]["route"] and s["notice"] and s["survivor"]["pos"][1] < -120
    yield from toggle(-800, 0)
    assert structure(-800, 0)["open"]
    yield from left(s["survivor"]["pos"])
    yield from click((-800, 340, 0))
    yield from until(lambda: near(s["survivor"]["pos"], (-800, 340)), "Проход через открытый створ")
    yield from setup("santa", -800, 0)
    yield from toggle(-800, 0)
    assert structure(-800, 0)["open"] and "занят" in s["notice"].lower(), s["notice"]
    yield from shot("defense-occupied")
    yield from press("Tab")
    yield from click((-800, -280, 0))
    yield from until(lambda: near(s["santa"]["pos"], (-800, -280)), "Клаус вышел из створа")
    yield from press("Tab")
    yield from toggle(-800, 0)
    assert not structure(-800, 0)["open"]
    yield from setup("santa", 0, -350)
    yield from press("Tab")
    yield from breach(0, 0, 300)

    # Смена роли до подхода, удар по строителю, гибель второй секции.
    yield from reset("ResetButton")
    yield from setup("santa", 0, -850)
    yield from row(0, -200, 400, True)
    assert s["materials"] == 15 and s["reserved"] == 9
    yield from press("Tab")
    yield from until(lambda: structure(0, -200), "Начата первая секция")
    start = s["time"]
    assert s["working"] and s["remaining"] == 6 and s["progress"] < .02
    start_hp = s["survivor"]["hp"]
    yield from click(tuple(s["survivor"]["pos"]))
    yield from until(lambda: s["survivor"]["hp"] < start_hp, "Удар по строителю")
    assert s["reserved"] == 9 and not structure(0, -200)["complete"]
    assert s["working"] and abs(s["progress"] * 6 - (s["time"] - start)) < .05
    yield from shot("working-hit")
    yield from left((-200,-540))
    yield from press("Tab")
    assert s["working"] and "1/3" in s["hud"]["Status"]
    yield from shot("section-one")
    yield from press("Tab")
    yield from wait(1)
    yield from shot("working")
    yield from until(lambda: structure(200, -200), "Начата вторая секция")
    assert structure(0, -200)["complete"] and s["reserved"] == 6
    assert s["working"] and s["progress"] < .02 and s["remaining"] == 6
    yield from press("Tab")
    assert "2/3" in s["hud"]["Status"]
    yield from shot("section-two")
    yield from press("Tab")
    mouse("down", (200, -200, 90))
    yield from until(lambda: not structure(200, -200), "Разрушен недострой", 5.95)
    mouse("up", (200, -200, 90))
    yield from frames(3)
    assert s["materials"] == 18 and s["reserved"] == 0 and not s["working"]
    assert not structure(400, -200) and structure(0, -200)["complete"]
    note("Строитель пережил удар, из трёх секций осталась одна, доступно 18")

    # Отказ без потери резерва, сохранение урона и замена ряда ремонтом.
    yield from reset("ResetButton")
    yield from setup("santa", -200, -200)
    probe("variant 3")
    yield from row(0, -200, 400)
    yield from until(lambda: structure(0, -200), "Начат ряд для ремонта")
    yield from press("Tab")
    yield from click((0, -200, 90))
    yield from until(lambda: structure(0, -200)["hp"] == 5, "Повреждён недострой")
    yield from left((-340,-340))
    yield from press("Tab")
    yield from until(lambda: structure(200, -200), "Вторая секция под замену")
    assert structure(0, -200)["hp"] == 5 and structure(0, -200)["complete"]
    yield from button("WallButton")
    yield from click((0, -200, 0))
    assert s["materials"] == 15 and s["reserved"] == 6 and s["notice"] and s["tool"] == "Wall"
    yield from right((0,-200,90))
    assert s["tool"] == "None" and s["reserved"] == 6
    yield from click((0, -200, 90))
    yield from until(lambda: s["materials"] == 20 and s["reserved"] == 1, "Резерв ремонта")
    assert not structure(200, -200)
    yield from until(lambda: structure(0, -200)["hp"] == 7, "Ремонт 5 → 7")
    assert s["materials"] == 20 and not s["reserved"]
    yield from click((0, -200, 90))
    yield from until(lambda: structure(0, -200)["hp"] == 8, "Ремонт до предела")
    yield from click((0, -200, 90))
    assert s["materials"] == 19 and not s["reserved"] and "не нужен" in s["notice"]

    # Вход, выходы, возрождение и его резерв.
    yield from reset("ResetButton")
    yield from setup("santa", -900, -900)
    yield from setup("survivor", 200, 200)
    yield from pan(0,1,.55)
    yield from button("WallButton")
    mouse("down", (0, -800, 0))
    yield from frames(3)
    mouse("hold", (0, 800, 0))
    yield from frames(3)
    mouse("up", (0, 800, 0))
    yield from frames(3)
    assert s["materials"] == 24 and not s["reserved"] and "не хватает" in s["notice"].lower(), s["notice"]
    for x, y in ((-400, -400), (-400, -800), (600, 200), (600, 600), (600, 1000)):
        yield from setup("survivor", x - 200, y)
        yield from press("Escape")
        yield from button("WallButton")
        yield from click((x, y, 0))
        assert not s["reserved"] and s["materials"] == 24 and "защищено" in s["notice"], (x, y)

    # Прямая видимость и дальность. Закрытые ворота пересекают луч обычной башни.
    yield from reset("ResetButton")
    yield from setup("santa", 0, 220)
    yield from build("Gate", 0, 0)
    yield from setup("survivor", 200, -600)
    yield from build("Tower", 0, -400)
    yield from setup("survivor", 600, -600)
    yield from build("Ice", 800, -400)
    yield from setup("survivor", -250, -700)
    hp = s["santa"]["hp"]
    speed = s["santa"]["speed"]
    yield from wait(1.7)
    assert hp == 100 and s["santa"]["hp"] == hp
    yield from toggle(0, 0)
    yield from until(lambda: s["santa"]["hp"] < hp, "Обычная башня через открытые ворота", 2)
    assert s["santa"]["hp"] == hp - 8 and s["santa"]["speed"] == speed
    yield from setup("santa", 0, -1300)
    yield from wait(1.7)
    assert s["santa"]["hp"] == hp - 8
    yield from setup("santa", 800, -760)
    yield from until(lambda: s["santa"]["hp"] == hp - 12, "Ледяная башня", 2)
    assert abs(s["santa"]["speed"] - speed * .6) < 1
    yield from until(lambda: s["santa"]["hp"] == hp - 16, "Повтор ледяного попадания", 2)
    yield from setup("santa", 800, -1300)
    yield from wait(1)
    assert abs(s["santa"]["speed"] - speed * .6) < 1
    yield from until(lambda: s["santa"]["speed"] == speed, "Возврат скорости", 1.6)
    yield from setup("santa", 800, -600)
    yield from press("Tab")
    yield from press("SpaceBar")
    mouse("down", (800, -400, 100))
    yield from until(lambda: not structure(800, -400), "Разрушена ледяная башня")
    mouse("up", (800, -400, 100))
    hp = s["santa"]["hp"]
    yield from wait(2)
    assert s["santa"]["hp"] == hp
    note("Башни 8 и 4, сила льда постоянна, срок обновляется, после разрушения стрельба остановлена")
