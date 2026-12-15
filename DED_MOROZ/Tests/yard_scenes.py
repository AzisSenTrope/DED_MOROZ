# Прогоны арены, наград, выбытия и результата для yard_play.py.
def scenes():
    def place(role,x,y):
        probe(f"warp {role} {x} {y}")
        yield from frames(5)
        assert near(s[role]["pos"],(x,y))

    def advance(seconds):
        console("slomo 10")
        yield from wait(seconds)
        console("slomo 1")
        yield from frames(3)

    def enter():
        assert not s["arena"]
        yield from press("SpaceBar")
        yield from click((600,1000,0))
        yield from until(lambda:s["arena"],"Приказ входа")
        assert structure(0,4000)["hp"]==8 and 59 < s["finish_at"]-s["time"] <= 60
        yield from frames(6)

    def break_target(x,y,expected):
        seen=[]
        mouse("down",(x,y,100))
        deadline=s["time"]+9
        while structure(x,y):
            assert s["time"]<deadline,(x,y,seen)
            hp=structure(x,y)["hp"]
            if not seen or seen[-1]!=hp:
                seen.append(hp)
            yield
        mouse("up",(x,y,100))
        assert seen==expected,(seen,expected)
        yield from frames(3)

    def finish_arena():
        yield from click((0,4600,0))
        yield from until(lambda:not s["arena"],"Финиш")
        yield from frames(5)

    def wall(expected):
        if s["active"]=="santa":
            yield from press("Tab")
        yield from place("survivor",0,-600)
        yield from place("santa",-200,-200)
        yield from button("WallButton")
        yield from click((0,-200))
        yield from until(lambda:structure(0,-200) and structure(0,-200)["complete"],"Стена готова")
        yield from press("Tab")
        yield from break_target(0,-200,expected)
        note(f"Пролом стены, прочность перед ударами {expected}")

    assert s["music"]
    assert "ВЫЖИВАЮЩИЙ" in s["hud"]["Header"] and "24" in s["hud"]["Stats"]
    yield from button("WallButton")
    assert not s["survivor"]["route"] and s["materials"]==24
    yield from press("Escape")
    yield from press("Tab")
    assert "КЛАУС" in s["hud"]["Header"]
    yield from wall([8,6,4,2])
    yield from place("santa",600,220)
    yield from press("SpaceBar")
    yield from click((600,1000,0))
    yield from wait(.4)
    assert s["santa"]["route"] and not s["arena"]
    yield from click((400,340,0))
    yield from wait(2)
    assert not s["arena"] and near(s["santa"]["pos"],(400,340))
    yield from enter()
    yield from shot("arena")
    deadline=s["finish_at"]
    yield from press("Tab")
    yield from wait(1)
    assert s["active"]=="survivor" and s["arena"]
    yield from press("Tab")
    assert s["finish_at"]==deadline
    yield from break_target(0,4000,[8,6,4,2])
    yield from advance(61)
    assert s["xp"]==0 and not s["arena"] and near(s["santa"]["pos"],(600,600))
    note("Отмена входа, смена роли, рубеж без финиша и провал без награды")
    yield from enter()
    yield from break_target(0,4000,[8,6,4,2])
    yield from place("survivor",600,600)
    yield from finish_arena()
    assert s["xp"]==3 and not s["siege"] and near(s["santa"]["pos"],(600,200))
    yield from shot("choice")
    yield from place("survivor",-400,-400)
    probe("hurt santa 100")
    yield from frames(3)
    assert not s["arena"] and s["respawn_at"]>s["time"]+59 and s["active"]=="survivor"
    yield from press("Tab")
    assert s["active"]=="survivor" and "Клаус" in s["hud"]["Status"]
    yield from shot("respawn")
    assert s["revive"] and "ReviveButton" in s["hud"]
    yield from advance(58)
    assert s["santa"]["hp"]==0
    yield from until(lambda:s["santa"]["hp"]==100,"Возрождение")
    assert near(s["santa"]["pos"],(-400,-800)) and s["xp"]==3 and not s["siege"]
    assert not s["revive"] and "ReviveButton" not in s["hud"]

    def early(expected_upgrade):
        yield from place("survivor",-400,-400)
        probe("hurt santa 100")
        yield from wait(.8)
        assert s["santa"]["pose"]=="Falling" and s["revive"] and "ReviveButton" in s["hud"]
        yield from shot("fall")
        yield from button("ReviveButton")
        assert s["active"]=="survivor" and not s["respawn_at"] and not s["revive"]
        assert s["santa"]["hp"]==100 and s["xp"]==3 and s["siege"]==expected_upgrade
        assert s["santa"]["pose"]=="Returning" and near(s["santa"]["pos"],(-400,-800))
        yield from wait(.23)
        yield from shot("return")
        assert "ReviveButton" not in s["hud"]
        yield from place("santa",-600,-780)
        yield from advance(61)
        assert near(s["santa"]["pos"],(-600,-780)) and not s["respawn_at"]
        note(f"Досрочный возврат на резерв, осада {expected_upgrade}, старый срок погашен")

    yield from early(False)
    yield from press("Tab")
    yield from button("SiegeButton")
    assert s["siege"] and not s["santa"]["route"]
    yield from early(True)
    yield from wall([8,5,2])
    yield from place("santa",600,400)
    yield from place("survivor",0,-600)
    yield from enter()
    yield from break_target(0,4000,[8,5,2])
    yield from finish_arena()
    assert s["xp"]==3 and s["siege"]
    note("Первый успех, занятый выход и старт, выбор после возрождения, повторный успех без опыта")
    yield from enter()
    yield from break_target(0,4000,[8,5,2])
    yield from reset()
    yield from advance(61)
    assert s["music"] and not s["arena"] and not s["xp"] and near(s["santa"]["pos"],(-400,-400))
    note("Полный сброс внутри попытки, прежний срок прошёл")
    probe("hurt santa 100")
    yield from frames(3)
    assert s["respawn_at"]
    yield from reset()
    yield from place("santa",-600,-600)
    yield from advance(61)
    assert near(s["santa"]["pos"],(-600,-600)) and not s["respawn_at"]
    if os.getenv("YARD_AUDIO")=="1":
        unreal.AudioMixerLibrary.start_recording_output(editor.get_game_world(),12.)
        yield from wait(4)
    yield from place("survivor",-200,-650)
    yield from place("santa",-200,-1350)
    yield from click(s["santa"]["pos"])
    yield from until(lambda:s["balls"]==1,"Выпуск в сторону громкоговорителя")
    yield from until(lambda:not s["balls"],"Столкновение")
    yield from pan(-1,0,.24)
    yield from right((-200,-610))
    assert not s["survivor"]["attack"] and s["focused"]
    assert s["santa"]["hp"]==100 and structure(-200,-1000)["hp"]==4 and not s["xp"] and s["music"]
    yield from press("Tab")
    yield from press("SpaceBar")
    yield from break_target(-200,-1000,[4,2])
    assert not s["music"] and s["xp"]==1
    if os.getenv("YARD_AUDIO")=="1":
        yield from wait(5)
        unreal.AudioMixerLibrary.stop_recording_output(editor.get_game_world(),unreal.AudioRecordingExportType.WAV_FILE,"YardMix","")
        yield from wait(1)
    note("Снежок остановился, музыка прекратилась после поломки Клаусом")
    yield from reset()
    yield from place("santa",400,-400)
    yield from button("WallButton")
    mouse("down",(0,-200))
    yield from frames(3)
    mouse("hold",(400,-200))
    yield from frames(4)
    mouse("up",(400,-200))
    yield from until(lambda:structure(200,-200),"Стройка второй секции")
    probe("hurt survivor 90")
    yield from frames(3)
    yield from press("Tab")
    yield from click(s["survivor"]["pos"])
    yield from until(lambda:s["finished"],"Победа Клауса",5)
    assert s["materials"]==21 and not s["reserved"] and structure(0,-200)["complete"] and not structure(200,-200)
    assert not s["working"] and not s["revive"] and "ReviveButton" not in s["hud"]
    yield from shot("victory")
    yield from reset()
    yield from click(s["santa"]["pos"])
    yield from until(lambda:s["survivor"]["windup"],"Замах до сброса")
    yield from reset()
    yield from wait(2)
    assert s["santa"]["hp"]==100 and s["music"]
    note("Победа во время стройки, сброс после итога и при замахе")
    probe("variant 4")
    yield from wall([8,4])
    yield from place("survivor",0,-600)
    yield from click(s["survivor"]["pos"])
    yield from until(lambda:s["survivor"]["hp"]==88,"Урон вариантом по персонажу")
    assert s["survivor"]["hp"]==88
