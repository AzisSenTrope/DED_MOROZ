def limit():
    probe("budget")
    yield from plan_button("BarracksButton")
    yield from left((200,-1000))
    yield from until(lambda: structure(200,-1000) and structure(200,-1000)["complete"], "Казарма")
    yield from left((200,-1000,90))
    yield from frames(5)
    for i in range(8):
        yield from button("HireButton")
        assert s["population"]==i+1
    yield from button("HireButton")
    assert s["population"]==8 and s["gold"]==68 and "лимит" in s["notice"]
    yield from until(lambda: s["fighters"]==1,"Выпуск")
    yield from button("HireButton")
    assert s["population"]==8 and s["gold"]==68
    probe("remove")
    yield from frames(5)
    assert s["population"]==7
    yield from button("HireButton")
    yield from button("HireButton")
    assert s["population"]==8 and s["gold"]==64
    yield from button("Cancel2")
    assert s["population"]==7 and s["gold"]==68
    probe("damage 200 -1000 8")
    yield from frames(6)
    assert not structure(200,-1000) and s["population"]==0 and s["gold"]==92 and s["held"]==0
    note("Лимит, одна потеря, отмена и снос с шестью ожидающими")
