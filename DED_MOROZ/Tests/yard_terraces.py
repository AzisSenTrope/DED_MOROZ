def terraces():
    def ready(x,y):
        return structure(x,y) and structure(x,y)["complete"]
    for i,(x,y,z) in enumerate([(2800,-3000,200),(-2800,-3000,-200),(2800,-6800,-200),(-2800,-6800,200),
                                (2800,1000,0),(-2600,1000,0),(2600,-5000,0),(-2600,-5000,0),(0,-8200,0),(0,-2800,0)]):
        if i:
            yield from reset()
        probe("budget")
        probe(f"warp survivor {x} {y}")
        yield from look_at(x-140,y)
        for kind,bx in [("Headquarters",x-400),("Barracks",x+400)]:
            yield from plan_button(kind+"Button")
            mouse("move",(bx,y+200,z))
            yield from press("R")
            yield from frames(5)
            assert not s["preview_error"],s["preview_error"]
            yield from shot(f"{kind}{i}")
            yield from left((bx,y+200,z))
            yield from until(lambda:ready(bx,y+200),kind)
            assert structure(bx,y+200)["pos"][2]==z
            yield from until(lambda:not s["nav_pending"],"Сеть")
        row=[x-200,x,x+200]
        yield from plan_button("WallButton")
        mouse("down",(x-200,y+600,z))
        yield
        mouse("hold",(x+200,y+600,z))
        yield from frames(5)
        assert not s["preview_error"] and s["preview_cost"]==9,s["preview_error"]
        mouse("up",(x+200,y+600,z))
        yield from until(lambda:all(ready(j,y+600) for j in row),"Ряд",30)
        assert all(structure(j,y+600)["pos"][2]==z for j in row)
        probe(f"damage {x} {y+600} 2")
        yield from frames(4)
        assert structure(x,y+600)["hp"]==6
        yield from right((x,y+600,z+75))
        yield from until(lambda:structure(x,y+600)["hp"]==8,"Ремонт")
        yield from shot(f"base{i}")
        note(f"Штаб, казарма, ряд и ремонт {x} {y} {z}")
    for sign in [1,-1]:
        yield from reset()
        x,y,z=sign*2800,-3000,sign*200
        probe("budget")
        probe(f"warp survivor {x} {y}")
        yield from look_at(sign*1700,y)
        yield from plan_button("WallButton")
        before=s["materials"]
        for dy in (0,600):
            mouse("down",(sign*2000,y+dy,z))
            yield
            mouse("hold",(sign*1600,y+dy,z/2 if not dy else 0))
            yield from frames(8)
            assert "ровная" in s["preview_error"],s["preview_error"]
            yield from shot(f"slope{sign}x{dy}")
            mouse("up",(sign*1600,y+dy,z/2 if not dy else 0))
            yield from frames(4)
            assert not s["held"] and s["materials"]==before and not structure(sign*2000,y+dy)
        note("Ряд поперёк склона и обрыва отклонён")
        yield from reset()
        hx=sign*2400
        probe(f"block hq {hx} {y}")
        yield from look_at(sign*2600,y)
        yield from left((hx,y,z+80))
        yield from frames(6)
        assert s["selected"]=="Headquarters"
        yield from right((sign*2800,y+400,z))
        assert near(structure(hx,y)["rally"],(sign*2800,y+400))
        yield from look_at(sign*1600,-2200)
        yield from right((sign*1600,-1800,70))
        assert structure(hx,y)["flag"]=="Scrap"
        yield from button("HireButton")
        yield from until(lambda:s["fighters"]==1,"Рабочий")
        assert abs(s["extra"]["pos"][2]-z-100)<5
        yield from look_at(sign*1600,y)
        for loaded in [0,1]:
            def on_ramp():
                px,py,pz=s["extra"]["pos"]
                return (1480<px*sign<1720 and abs(py-y)<300 and 40<(pz-98)*sign<160
                        and s["extra"]["metal"]==loaded)
            yield from until(on_ramp,"Пандус",18)
            yield from shot(f"ramp{sign}x{loaded}")
        yield from until(lambda:s["metal"]==1,"Доставка",12)
        note("Сбор на другом уровне, оба направления")
        yield from reset()
        hx=sign*2000
        probe(f"block hq {hx} -2400")
        for a,b in [(hx,-2200),(hx,-2600),(hx+sign*200,-2400)]:
            probe(f"block wall {a} {b}")
        yield from look_at(hx,-2400)
        yield from left((hx,-2400,z+88))
        yield from frames(6)
        yield from button("HireButton")
        yield from wait(3.5)
        assert not s["fighters"] and "Заблокирован" in structure(hx,-2400)["exit"]
        probe(f"damage {hx} -2600 8")
        yield from until(lambda:s["fighters"]==1,"Открыт выход")
        assert abs(s["extra"]["pos"][2]-100-z)<8
        note("Обрыв не считается выходом, выпуск после открытия прохода")
