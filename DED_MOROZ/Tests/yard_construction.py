def construction():
    probe("warp santa -800 -1200")
    yield from frames(5)
    yield from shot(f"yard-{width}")
    for worker,x in [(False,0),(True,400)]:
        if worker:
            if not s["fighters"]:
                probe("worker")
                yield from frames(5)
            yield from left(s["extra"]["pos"])
            yield from frames(5)
            assert "Рабочий" in s["hud"]["Selection"], s["hud"]
        wood = s["materials"]
        yield from plan_button("WallButton")
        mouse("down",(x,-400))
        yield
        mouse("hold",(x,-800))
        yield from frames(5)
        mouse("up",(x,-800))
        yield from until(lambda: s["held"] == 9, "Резерв")
        assert s["materials"] == wood-9
        yield from until(lambda: structure(x,-600), "Вторая секция", 14)
        yield from button("StopButton")
        yield from button("StopButton")
        assert s["held"] == 0 and s["materials"] == wood-3 and not structure(x,-600)
        probe(f"damage {x} -400 2")
        yield from frames(4)
        assert structure(x,-400)["hp"] == 6
        yield from right((x,-400,80))
        yield from until(lambda:structure(x,-400)["hp"]==8, "Ремонт")
        assert s["materials"] == wood-4 and not s["held"]
        note("Ряд, двойная отмена и ремонт " + s["hud"]["Selection"])
