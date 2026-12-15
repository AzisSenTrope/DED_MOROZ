"""Проверки TestCourtyard через Slate в отдельном редакторе с RenderOffScreen."""
import json
import math
import os
import time
import traceback
from pathlib import Path

import unreal


project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
out = project.parent / ".local"
out.mkdir(exist_ok=True)
scene = os.environ.get("YARD_SCENE", "controls")
width, height = map(int, os.environ.get("YARD_SIZE", "1280x720").split("x"))
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
game = unreal.GameplayStatics
result = {"verified": False, "scene": scene, "steps": [], "screenshots": []}
s = {}
deadline = time.monotonic() + 1200


def console(command):
    world = editor.get_game_world()
    unreal.SystemLibrary.execute_console_command(world, command, game.get_player_controller(world, 0))


def probe(command):
    console("Yard.Probe " + command)


def note(message):
    text = f'{s["time"]:.3f} {message}'
    unreal.log("YardPIE " + text)
    result["steps"].append(text)


def near(actual, expected, tolerance=45):
    return math.dist(actual[:2], expected[:2]) <= tolerance


def structure(x, y):
    return next((a for a in s["structures"] if near(a["pos"], (x, y), 5)), None)


def frames(count):
    for _ in range(count):
        yield


def wait(seconds):
    end = s["time"] + seconds
    while s["time"] < end:
        yield


def until(condition, description, limit=10):
    start = s["time"]
    while not condition():
        assert s["time"] - start < limit, description
        yield


def mouse(action, point):
    x, y = point[:2]
    z = point[2] if len(point) == 3 else 0
    probe(f"mouse {action} {x} {y} {z}")


def click(point):
    if s["active"] == "santa" or s["tool"] != "None":
        yield from left(point)
    else:
        yield from right(point)


def right(point):
    mouse("rightdown", point)
    yield
    mouse("rightup", point)
    yield


def left(point):
    mouse("down", point)
    yield
    mouse("up", point)
    yield


def press(name):
    probe(f"key {name} down")
    yield
    probe(f"key {name} up")
    yield


def quick(name):
    probe(f"button rightdown {name}")
    yield
    probe(f"button rightup {name}")
    yield from frames(3)


def drag(source, target, stop=True):
    probe(f"button down {source}")
    yield
    probe(f"button hold {target}")
    yield from frames(4)
    assert s["dragging"], (source,target)
    if stop:
        probe(f"button up {target}")
        yield from frames(4)
        assert not s["dragging"]


def button(name):
    probe(f"button down {name}")
    yield
    probe(f"button up {name}")
    if name == "ResetButton" and s["progression"]:
        # Уводим курсор с края после клика до первого кадра нового мира.
        w, h = s["viewport"]
        probe(f"screen move {w//2} {h//2}")
    yield from frames(2)


def plan_button(name):
    yield from button("BuildButton")
    assert name in s["hud"]
    yield from button(name)


def reset(name="ResetButton"):
    previous = s["world"]
    second = s.get("progression",False)
    yield from button(name)
    yield from until(lambda: s["world"] != previous, "Сброс не загрузил новый мир")
    yield from frames(4)
    yield from until(lambda: not s["nav_pending"], "Навигация после сброса")
    assert s["active"] == "survivor" and not s["arena"] and not s["finished"]
    if second:
        assert s["progression"] and not s["menu"] and not s["fighters"] and not s["held"]
        assert s["materials"]==40 and s["gold"]==12 and not s["metal"]
        assert not s["xp"] and not s["purse"] and not s["points"] and not any(s["bag"])
        assert s["bar"]==[0,0,0,0,1,0,0,0,0,0]
        assert s["survivor"]["hp"]==s["santa"]["hp"]==100
        assert not s["respawn_at"] and not s["finish_at"] and not s["balls"] and not s["exit"]
        assert sorted(a["kind"] for a in s["structures"])==sorted(["Speaker","Festival","Store"]+["Scrap"]*12+["Tree"]*32)
        assert s["units"]==1 and near(s["focus"],(0,-600),1)
        assert not s["working"] and "ReviveButton" not in s["hud"]
        probe("focus")
        return
    assert s["materials"] == 24 and not s["reserved"] and s["xp"] == 0 and not s["siege"]
    assert s["survivor"]["hp"] == s["santa"]["hp"] == 100
    assert not s["respawn_at"] and not s["finish_at"] and not s["balls"]
    assert sorted(a["kind"] for a in s["structures"]) == ["Barrier", "Speaker"]
    assert s["units"] == 1 and near(s["focus"], (0, -600), 1)
    assert not s["working"] and "ReviveButton" not in s["hud"]
    probe("focus")


def resize(w, h):
    for _ in range(16):
        if s["viewport"] == [w, h]:
            return
        note(f"Окно {s['viewport']} → {w} × {h}")
        probe(f"resize {w} {h}")
        yield from frames(5)
    assert s["viewport"] == [w, h], s["viewport"]


def shot(name):
    # Снимок именно игрового viewport, включая слой UMG.
    path = out / (name + ".png")
    previous = path.stat().st_mtime_ns if path.exists() else None
    probe("capture " + name)
    yield
    assert path.is_file() and path.stat().st_mtime_ns != previous, name
    result["screenshots"].append(path.name)


def missing_nav():
    world = editor.get_game_world()
    nav = unreal.NavigationSystemV1
    vec = unreal.Vector
    return [(x, y) for x in (-900, -400, 400, 900) for y in (-1300, -600, 600, 1300)
            if not nav.project_point_to_navigation(world, vec(x, y, 0), None, None, vec(45, 45, 150))]


def pan(dx, dy, seconds):
    x = width - 5 if dy > 0 else 5 if dy < 0 else width // 2
    y = 5 if dx > 0 else height - 5 if dx < 0 else height // 2
    probe(f"screen move {x} {y}")
    yield from wait(seconds)
    probe(f"screen move {width // 2} {height // 2}")
    yield from frames(3)


def look_at(x,y):
    w,h=s["viewport"]
    hero=s["active"]=="santa"
    span=214/math.hypot(12200,9000) if hero else 226/12200
    cx,cy=(1753,145) if hero else (147,933)
    point=(cx+(y+3400)*span)*w/1920,(cy-x*span)*h/1080
    for action in ["down","up"]:
        probe(f"screen {action} {point[0]} {point[1]}")
        yield
    probe(f"screen move {w//2} {h//2}")
    yield from frames(4)
    assert near(s["focus"],(x,y),90),(x,y,s["focus"])

def controls():
    assert s["active"] == "survivor" and near(s["survivor"]["pos"], (0, -600))
    assert s["view"] == "free" and near(s["santa"]["pos"], (-400, -400))
    assert s["viewport"] == [width, height]
    assert not (missing := missing_nav()), missing
    note("NavMesh на старте проверена в 16 точках")
    reference = s["camera"]
    assert math.dist(reference, [-65, 0, 0, 90]) < 0.1
    mouse("wheel", (0, -200))
    mouse("move", (0, 930))
    yield from frames(4)
    assert math.dist(s["camera"], reference) < 0.1 and near(s["survivor"]["pos"], (0, -600))
    yield from shot(f"start-{width}")

    yield from click((400, -500))
    yield from until(lambda: near(s["survivor"]["pos"], (400, -500)), "Клик по земле")
    yield from click((400, 390))
    yield from until(lambda: abs(s["survivor"]["pos"][1]) < 45, "Подход к проходу")
    x = s["survivor"]["pos"][0]
    assert abs(x) < 100 or abs(x + 800) < 100, x
    yield from until(lambda: near(s["survivor"]["pos"], (400, 390)), "Обход дома")
    before_tab = s["focus"]
    yield from press("Tab")
    assert s["active"] == "santa" and s["view"] == "free" and math.dist(s["camera"], reference) < 0.1
    assert near(s["focus"], s["santa"]["pos"], 1)
    yield from click((-420, -800))
    yield from until(lambda: near(s["santa"]["pos"], (-420, -800)), "Первый клик после Tab")
    yield from press("Tab")
    assert near(s["focus"], before_tab, 1)
    note(f"Проход x={x:.1f}, камера {reference}, первый приказ после Tab")

    yield from reset()
    yield from button("WallButton")
    mouse("down", (200, -600))
    yield
    mouse("hold", (200, -1000))
    yield from frames(3)
    yield from press("Tab")
    mouse("up", (200, -1000))
    yield from wait(0.5)
    assert s["active"] == "santa" and near(s["santa"]["pos"], (-400, -400))
    assert s["materials"] == 24 and s["reserved"] == 0 and not s["survivor"]["route"]
    note("Tab отменил протяжку без передачи ЛКМ")

    target = s["survivor"]["pos"]
    mouse("down", target)
    yield from until(lambda: s["santa"]["windup"], "Подход для удара")
    yield from press("Tab")
    yield from wait(1.45)
    assert s["active"] == "survivor" and s["survivor"]["hp"] == 76
    assert s["santa"]["hp"] == 100 and s["santa"]["attack"]
    mouse("up", target)
    yield
    note("Tab на замахе, два контакта по прежней цели")

    yield from reset()
    yield from click(s["santa"]["pos"])
    yield from until(lambda: s["balls"] == 1, "Выпуск снежка")
    yield from click((0, -950))
    yield from until(lambda: s["santa"]["hp"] < 100, "Прямое попадание")
    assert s["santa"]["hp"] == 90 and s["santa"]["speed"] == 420
    yield from until(lambda: near(s["survivor"]["pos"], (0, -950)), "Движение после выпуска")
    note("Снежок продолжил полёт, одно попадание, скорость сохранена")

    yield from reset()
    probe("warp survivor 400 -320")
    probe("warp santa 400 320")
    yield from frames(4)
    yield from click(s["santa"]["pos"])
    yield from until(lambda: s["balls"] == 1, "Бросок в сторону дома")
    yield from click((400, -690))
    yield from until(lambda: not s["balls"], "Столкновение снежка с домом")
    yield from until(lambda: near(s["survivor"]["pos"], (400, -690)), "Движение после броска в дом")
    assert s["santa"]["hp"] == 100
    note("Дом закрыл прострел снежку")

    yield from reset()
    yield from press("Tab")
    yield from click(s["survivor"]["pos"])
    yield from until(lambda: s["santa"]["windup"], "Первый замах")
    yield from click((-500, -480))
    assert s["santa"]["windup"] and not s["santa"]["route"] and s["survivor"]["hp"] == 100
    yield from until(lambda: s["survivor"]["hp"] == 88, "Контакт")
    contact = s["time"]
    assert s["santa"]["route"] and not s["santa"]["attack"]
    yield from click((-550, -550))
    assert s["santa"]["route"]
    yield from click(s["survivor"]["pos"])
    yield from until(lambda: s["santa"]["windup"], "Новый замах")
    assert s["time"] >= contact + 0.55
    note(f"Движение с момента контакта, новый замах через {s['time']-contact:.3f} с")

    yield from reset()
    yield from press("Tab")
    yield from click((-400, -1100))
    mouse("move", (-400, 300))
    yield from press("Q")
    assert s["santa"]["dash"] > 0 and -155 < s["santa"]["pos"][1] < -125
    stopped = s["santa"]["pos"]
    mouse("move", (-400, -1000))
    yield from press("Q")
    yield from wait(0.5)
    assert near(s["santa"]["pos"], stopped, 5) and not s["santa"]["route"]
    note(f"Рывок остановлен у преграды {stopped}, повтор заблокирован")

    yield from reset()
    probe("warp survivor 400 -850")
    probe("warp santa 400 -1300")
    yield from frames(4)
    yield from click((400, 450))
    yield from press("Tab")
    yield from frames(5)
    start = s["time"]
    note(f"Начало погони {s['santa']['pos']} → {s['survivor']['pos']}")
    assert not (missing := missing_nav()), missing
    note("NavMesh после сброса проверена в 16 точках")
    mouse("down", s["survivor"]["pos"])
    yield from until(lambda: s["santa"]["attack"], "Принята погоня", 0.4)
    probe(f"screen hold {width//2} {height//2}")
    eye, reference_point = s["eye"], s["landmark"]
    while s["survivor"]["hp"] != 88:
        assert s["time"] - start < 12, "Погоня за домом"
        assert s["view"] == "free" and math.dist(eye, s["eye"]) < .01
        assert math.dist(reference_point, s["landmark"]) < .01
        yield
    assert s["santa"]["pos"][1] > 100
    note(f"Погоня с обходом дома {s['time']-start:.3f} с")
    yield from until(lambda: s["survivor"]["hp"] == 76, "Повтор при удержании")
    mouse("up", s["survivor"]["pos"])
    yield from wait(1.2)
    assert s["survivor"]["hp"] == 64
    note("Удержание и повтор после отпускания")

    yield from reset()
    probe("warp survivor -130 -700")
    probe("warp santa 0 -800")
    yield from frames(4)
    yield from click((550, -700))
    yield from press("Tab")
    yield from frames(2)
    mouse("down", s["survivor"]["pos"])
    yield from until(lambda: s["survivor"]["hp"] == 88, "Первое попадание по проходящей цели")
    yield from until(lambda: s["santa"]["route"], "Повтор с подходом")
    yield from until(lambda: s["survivor"]["hp"] == 76, "Второе попадание после сближения")
    mouse("up", s["survivor"]["pos"])
    assert s["santa"]["pos"][0] > 300
    note("Повтор с подходом к отходящей цели")

    yield from reset()
    yield from press("Tab")
    mouse("down", (-200, -1000, 100))
    yield from until(lambda: s["xp"] == 1, "Два попадания по громкоговорителю")
    yield from wait(1.2)
    assert not s["santa"]["attack"] and not s["santa"]["route"]
    mouse("up", s["survivor"]["pos"])
    yield
    assert s["survivor"]["hp"] == 100
    note("Потеря цели при удержании, повтор остановлен")


def run():
    yield from frames(10)
    yield from resize(width, height)
    probe("focus")
    yield from until(lambda: not s["nav_pending"], "Ожидание NavMesh")
    note(f"PIE {scene} {s['viewport']}")
    for index, name in enumerate(scene.split("+")):
        assert name in {"smooth","panmap","woodland","thicket","ramps","towns","cliffs","terraces","terrain","chain","experience","workers","flags","harvest","orientation","gestures", "actions", "selection", "bindings", "equip", "packing", "panels", "map", "release", "district", "controls", "modes", "construction", "hiring", "limit", "base", "race", "route", "quests", "timeout", "items", "loot", "bar", "skills", "contacts", "hero", "endings", "screens", "rescue", "defense", "scenes", "chase", "rts", "orders", "team", "camera", "own", "attack", "returns", "squadload", "pointerload", "edges", "follow", "speed", "buildings", "rows"}
        if index:
            yield from reset()
        if name != "controls":
            path = project / "Tests" / f"yard_{name}.py"
            exec(compile(path.read_text(encoding="utf-8-sig"), str(path), "exec"), globals())
        yield from globals()[name]()
        note(f"Успешно {name}")


def finish():
    unreal.unregister_slate_post_tick_callback(callback)
    result["state"] = s
    (out / "yard-result.json").write_text(json.dumps(result, indent=2, ensure_ascii=False), encoding="utf-8")
    level.editor_request_end_play()
    unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")


def tick(delta):
    try:
        assert time.monotonic() < deadline, "Истёк срок проверки PIE"
        world = editor.get_game_world()
        if scene == "simulate":
            if not world or game.get_time_seconds(world) <= .5:
                return
            check = out / "simulate.txt"
            check.write_text("PENDING", encoding="utf-8")
            unreal.SystemLibrary.execute_console_command(world, "Yard.Probe simulate")
            assert check.read_text(encoding="utf-8") == "PASS"
            result["verified"] = True
            finish()
            return
        if not world or not game.get_player_controller(world, 0):
            return
        now = game.get_time_seconds(world)
        if now < 0.05 or s.get("time") == now:
            return
        probe("state")
        current = json.loads((out / "state.json").read_text(encoding="utf-8"))
        # Slate временно пересоздаёт окно при смене размера или сбросе уровня.
        if abs(current["time"] - now) >= 0.001:
            # Между OpenLevel и появлением нового окна файл может всё ещё принадлежать
            # предыдущему миру. Его нельзя считать ответом пробы в новом сеансе.
            if now < s.get("time", 0) and current["world"] == s["world"] and current["time"] == s["time"]:
                assert now < 1, "Новый мир не публикует состояние"
                return
            assert abs(current["time"] - now) < 1, (current["time"], now)
            return
        s.clear()
        s.update(current)
        next(steps)
    except StopIteration:
        result["verified"] = True
        finish()
    except Exception:
        result["error"] = traceback.format_exc()
        unreal.log_error(result["error"])
        finish()


assert editor.get_editor_world().get_path_name() == "/Game/Maps/TestCourtyard.TestCourtyard"
if scene == "modes" and os.environ.get("YARD_MODE") == "switch":
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(), "Yard.Foundation 1")
steps = run()
callback = unreal.register_slate_post_tick_callback(tick)
if scene == "simulate":
    level.editor_play_simulate()
elif os.getenv("YARD_WINDOW") == "new":
    unreal.SystemLibrary.execute_console_command(None, "Yard.TestWindow")
else:
    level.editor_request_begin_play()
