def route():
    yield from plan_button("WallButton")
    yield from left((0,0))
    yield from until(lambda: structure(0,0) and structure(0,0)["complete"],"Стена")
    yield from until(lambda:not s["nav_pending"],"Сеть")
    yield from press("Tab")
    yield from left((-400,550))
    yield from until(lambda:s["santa"]["pos"][1]>0,"Обход")
    assert abs(s["santa"]["pos"][0]+800)<110
    yield from until(lambda:near(s["santa"]["pos"],(-400,550)),"Металл")
    yield from press("SpaceBar")
    yield from left((0,0,90))
    yield from until(lambda:not structure(0,0),"Снос")
    start=s["time"]
    yield from left((0,-500))
    yield from until(lambda:not s["nav_pending"] and s["santa"]["route"],"Перестроение")
    note(f"Новый путь после пролома за {s['time']-start:.3f} с")
    yield from until(lambda:s["santa"]["pos"][1]<-80,"Прямо")
    assert abs(s["santa"]["pos"][0])<100
    note("Обход через −800 к металлу, снос и возвращение напрямую")
