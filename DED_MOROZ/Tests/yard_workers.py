def workers():
    keys=["extra"]+[f"extra{j}" for j in range(2,9)]
    def hire():
        probe("budget")
        yield from plan_button("HeadquartersButton")
        yield from left((200,-1000))
        yield from until(lambda:structure(200,-1000) and structure(200,-1000)["complete"],"Штаб")
        yield from left((200,-1000,90))
        yield from frames(6)
        yield from right((300,-600))
        for _ in keys:
            yield from button("HireButton")
        yield from until(lambda:s["fighters"]==8,"Выпуск восьми рабочих",30)
        yield from frames(100)
        mouse("down",(600,-1400,50))
        yield
        mouse("hold",(-240,-180,50))
        yield
        mouse("up",(-240,-180,50))
        yield from frames(4)
        assert s["units"]==9

    yield from hire()
    yield from right((600,-1400,65))
    assert all(s[k+"_orders"]==1 for k in keys)
    start=s["materials"]
    for j in range(20):
        yield from until(lambda:s["materials"]>=start+4*(j+1),"Доставка дерева",12)
        if j in (0,5,9,14,19):
            yield from shot(f"woodCrew{j}")
    assert s["materials"]==start+80
    yield from wait(5)
    assert all(not s[k]['wood'] and 'source' not in s[k] for k in keys)
    note("Восемь рабочих одним приказом собрали четыре дерева, сдали все 20 порций и остановились")

    yield from reset()
    yield from hire()
    for _ in range(10):
        yield from right((800,-1000,60))
        yield from frames(10)
    assert all(s[k+"_orders"]==10 for k in keys)
    for j in range(8):
        yield from until(lambda:s["metal"]>=11+j,"Доставка каждой порции",16)
        yield from until(lambda:all(s[k]["waiting"] and not s[k]["route"] for k in keys),"Все ждут",9)
        assert s["metal"]==11+j
        note(f"Сдача металла {j+1}, все восемь ждут")
        if j in (0,3,7):
            yield from shot(f"metalCrew{j}")
