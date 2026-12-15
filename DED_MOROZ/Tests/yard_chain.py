def chain():
    def first(x=800):
        probe("worker")
        probe("warp extra -400 -600")
        probe("hurt extra 99")
        probe(f"warp survivor {x} -400")
        yield from press("Tab")
        yield from frames(5)
        yield from left(s["extra"]["pos"])
        yield from until(lambda:s["santa"]["windup"],"Начало")
    yield from first()
    yield from until(lambda:s["xp"]==1,"Добивание")
    yield from frames(5)
    assert s["santa"]["route"] and s["santa"]["attack"],s["santa"]
    yield from shot("approach")
    yield from press("Tab")
    camera=s["focus"]
    yield from until(lambda:s["survivor"]["hp"]==88,"Автоподход")
    assert s["active"]=="survivor" and s["focus"]==camera
    note("Граница 1200, Tab не прерывает")

    yield from reset()
    yield from first(801)
    yield from until(lambda:s["xp"]==1,"Добивание")
    yield from wait(1)
    assert not s["santa"]["route"] and not s["santa"]["attack"] and s["santa"]["searches"]==1
    note("За границей и без повторов")
    yield from reset()
    yield from first()
    yield from until(lambda:s["santa"]["route"],"Автоподход")
    yield from left((-650,-700))
    yield from until(lambda:near(s["santa"]["pos"],(-650,-700)),"Прерывание")
    assert not s["santa"]["attack"]
    for order in ["move","pickup","attack","dash","nova"]:
        yield from reset()
        if order=="pickup":
            probe("shopping")
        yield from first(200)
        if order=="attack":
            yield from left(s["survivor"]["pos"])
        if order=="move":
            yield from left((-650,-700))
        if order=="pickup":
            loot=next(v for v in s["structures"] if v["kind"]=="Loot")
            yield from left(loot["pos"][:2]+[24])
        if order=="dash":
            mouse("move",(-400,-900))
            yield from press("Q")
        if order=="nova":
            probe("fullbar")
            yield from press("Two")
        assert s["santa"]["deferred"],order
        while not s["xp"]:
            assert s["time"]<5
            probe("navchange")
            yield
        assert s["xp"]==1
        if order=="move":
            yield from until(lambda:near(s["santa"]["pos"],(-650,-700)),"Ручное движение")
        if order=="dash":
            yield from until(lambda:s["santa"]["dash"],"Рывок")
        if order=="nova":
            yield from until(lambda:s["santa"]["windup"],"Удар")
        if order=="attack":
            yield from until(lambda:s["survivor"]["hp"]<100,"Ручной выбор")
        if order=="pickup":
            yield from until(lambda:any(s["bag"]),"Подбор")
        assert not s["santa"]["searches"]
        note(order)
    yield from reset()
    yield from first()
    while not s["xp"]:
        probe("navchange")
        yield
    assert s["nav_pending"]
    yield from left((-650,-700))
    yield from until(lambda:near(s["santa"]["pos"],(-650,-700)),"Отмена в ожидании навигации")
    assert not s["santa"]["searches"]
    yield from reset()
    yield from first()
    while not s["xp"]:
        probe("navchange")
        yield
    probe("hurt santa 100")
    yield from wait(.5)
    assert s["respawn_at"] and not s["santa"]["searches"]
    note("Гибель в ожидании")
    yield from reset()
    for blocked in (False,True):
        probe("crowd")
        probe("crew")
        probe("warp survivor -1200 -400")
        if blocked:
            for x,y in [(-1200,-600),(-1200,-200),(-1000,-400),(-1400,-400)]:
                probe(f"block wall {x} {y}")
        yield from press("Tab")
        probe("fullbar")
        yield from frames(10)
        yield from until(lambda:not s["nav_pending"],"Сеть")
        yield from press("Two")
        yield from until(lambda:s["xp"]==2,"Два убийства")
        yield from until(lambda:s["santa"]["searches"]==1,"Единственный выбор")
        assert near(s["santa"]["target"]["pos"],(400 if blocked else -1200,-400)),s["santa"]
        yield from wait(.5)
        assert s["santa"]["route"] and s["santa"]["searches"]==1
        note(f"Две равноудалённые цели, первая заперта = {blocked}")
        yield from reset()
    probe("warp santa 600 700")
    yield from press("Tab")
    yield from frames(5)
    yield from left((600,1000))
    yield from until(lambda:s["wave"]==1,"Арена")
    yield from press("SpaceBar")
    yield from frames(5)
    yield from left(s["wave0"]["pos"])
    yield from until(lambda:s["wave"]==2,"Первая волна")
    assert s["xp"]==2 and s["santa"]["searches"]==2 and s["wave0"]["hp"]==s["wave1"]["hp"]==24
    yield from shot("wave")
    yield from until(lambda:not s["arena"],"Возврат после двух волн",20)
    assert s["xp"]==7 and s["santa"]["searches"]==3 and not s["santa"]["attack"]
    yield from wait(.7)
    assert not s["santa"]["attack"]
    note("Один клик на обе волны, 3 выбора, 7 опыта, цепочка завершена")
