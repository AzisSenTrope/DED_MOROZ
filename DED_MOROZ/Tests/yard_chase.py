# Искусственно замедленный преследователь оставляет место для длинной погони на маленькой карте.
# Проверка с обычной скоростью и выходом на удар находится в controls.
def chase():
    probe("warp survivor 0 -310")
    probe("warp santa 0 -1340")
    yield from frames(5)
    heroes=game.get_all_actors_of_class(editor.get_game_world(),unreal.YardCharacter)
    santa=next(a for a in heroes if a.get_actor_location().y < -1200)
    movement=santa.get_component_by_class(unreal.CharacterMovementComponent)
    previous=movement.max_walk_speed
    movement.set_editor_property("max_walk_speed",80)
    yield from pan(0,1,.55)
    yield from click((0,1000))
    yield from press("Tab")
    yield from frames(2)
    start=s["time"]
    yield from click(s["survivor"]["pos"])
    yield from until(lambda:s["santa"]["attack"],"Принят единичный приказ")
    yield from press("Tab")
    yield from until(lambda:near(s["survivor"]["pos"],(0,1000),60),"Выход через проход",5)
    for x in (480,0,-480,0)*5:
        yield from click((x,1000))
        yield from until(lambda:near(s["survivor"]["pos"],(x,1000),60),"Достигнута точка обхода",5)
        note(f'Цель вблизи ({x}, 1000), Клаус {s["santa"]["pos"]}, в погоне {s["santa"]["attack"]}')
        assert s["santa"]["attack"] and s["survivor"]["hp"]==100
        if s["time"]-start>20:
            break
    assert s["time"]-start>=20 and s["santa"]["pos"][1]>-200
    yield from press("Tab")
    yield from frames(3)
    movement.set_editor_property("max_walk_speed",previous)
    yield from click((0,-540))
    elapsed=s["time"]-start
    yield from until(lambda:near(s["santa"]["pos"],(0,-540)),"Выполнение нового приказа")
    assert not s["santa"]["attack"] and s["survivor"]["hp"]==100
    note(f'Новый приказ прекратил погоню через {elapsed:.2f} с')
    # При обычной скорости на повороте преследователь догоняет цель и успевает замахнуться.
    yield from reset()
    probe("warp survivor 0 -310")
    probe("warp santa 0 -1340")
    yield from frames(5)
    yield from pan(0,1,.45)
    yield from click((0,820))
    yield from press("Tab")
    yield from frames(2)
    yield from click(s["survivor"]["pos"])
    yield from until(lambda:s["santa"]["attack"],"Единичный приказ до поворота")
    yield from press("Tab")
    yield from pan(-1,0,.4)
    for x,y in [(0,820),(-400,820),(-800,820)]:
        yield from click((x,y))
        yield from until(lambda:near(s["survivor"]["pos"],(x,y),60),"Достигнута точка обхода",5)
        assert s["santa"]["attack"]
    yield from click((-800,-360))
    yield from until(lambda:s["santa"]["windup"],"Старт замаха на повороте",3)
    distance=lambda:math.dist(s["santa"]["pos"][:2],s["survivor"]["pos"][:2])
    note(f"Начало замаха на повороте при дистанции {distance():.1f} см")
    assert distance()<=215
    yield from until(lambda:not s["santa"]["windup"],"Конец замаха",1)
    note(f"Окончание замаха на повороте при дистанции {distance():.1f} см")
    # CA-01 исключает урон вне дальности. По RC-03 достижимая цель остаётся целью повтора.
    missed = s["time"]
    assert distance()>215 and s["santa"]["attack"] and s["survivor"]["hp"]==100
    yield from until(lambda:s["santa"]["route"],"Повторный подход после промаха",2)
    assert s["santa"]["attack"] and not s["santa"]["windup"] and s["survivor"]["hp"]==100
    yield from until(lambda:near(s["survivor"]["pos"],(-800,-360),60),"Поворот завершён")
    assert s["santa"]["attack"] and s["survivor"]["hp"]==100
    yield from until(lambda:s["santa"]["windup"],"Повторный замах",4)
    assert s["time"]-missed>=.55 and distance()<=215 and not s["santa"]["route"]
    note(f"Новый замах через {s['time']-missed:.3f} с при дистанции {distance():.1f} см")
    yield from until(lambda:not s["santa"]["windup"],"Контакт после сближения",1)
    assert distance()<=215 and s["survivor"]["hp"]==88
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from click((-800,-820))
    yield from until(lambda:near(s["santa"]["pos"],(-800,-820),35),"Отход после удара")
    yield from wait(1)
    assert not s["santa"]["attack"] and not s["santa"]["route"] and s["survivor"]["hp"]==88
    note("После промаха один удар, приказ движения прекратил повтор")
