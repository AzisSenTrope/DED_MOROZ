# Сравнение двух и пяти персонажей в одинаковом окне PIE.
def squadload():
    count = int(os.getenv("YARD_FIGHTERS", "0"))
    for _ in range(count):
        yield from button("FighterButton")
    assert s["fighters"] == count
    mouse("down", (340,-1010,98))
    yield
    mouse("hold", (-300,-225,98))
    yield
    mouse("up", (-300,-225,98))
    yield from frames(3)
    assert s["units"] == count + 1
    console("r.GPUCsvStatsEnabled 1")
    console("csvprofile start")
    yield from frames(100)
    yield from pan(0, 1, .32)
    yield from pan(0, -1, .32)
    yield from right((-130,-770))
    yield from frames(22)
    yield from right(s["santa"]["pos"])
    yield from frames(106)
    ids = ("survivor", "extra", "extra2", "extra3")[:count+1]
    result["throws"] = [s[key]["throws"] for key in ids]
    assert min(result["throws"]) >= 2
    console("csvprofile stop")
    yield from wait(2)
    note(f"Бойцы {count}, выпуски {result['throws']}")
