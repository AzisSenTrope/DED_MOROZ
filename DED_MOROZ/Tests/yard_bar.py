def bar():
    yield from press("Tab")
    starter = [0,0,0,0,1,0,0,0,0,0]
    assert s["bar"]==starter
    probe("fullbar")
    yield from frames(5)
    assert s["bar"][:8]==[2,3,7,8,1,9,10,11]
    yield from shot(f"fullbar-{width}")
    for i,(key,index) in enumerate(zip(("Three","Four","W","E","R"),(2,3,5,6,7)),1):
        yield from press(key)
        assert s["notice"]==f"Проверка {i}" and "2 с" in s["hud"][f"Key{index}"]
    mouse("move",(-400,-900))
    yield from press("Q")
    assert s["santa"]["pos"][1]<-700
    yield from wait(2)
    assert all("Готово" in s["hud"][f"Key{i}"] for i in [2,3,5,6,7])
    old=s["world"]
    yield from button("ResetButton")
    yield from until(lambda:s["world"]>old,"Сброс")
    assert s["bar"]==starter
    note("Проверены пять отдельных индикаторов, рывок и очистка")
