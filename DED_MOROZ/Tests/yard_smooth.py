def smooth():
    import statistics
    traces = result["traces"] = {}
    errors = []
    yield from frames(10)
    dt = game.get_world_delta_seconds(editor.get_game_world())
    fps = round(1/dt)
    assert fps in (30,60,144), dt

    def trial(role):
        hero, arena = role!="yard", role=="arena"
        assert hero==(s["active"]=="santa") and arena==s["arena"]
        cx,cy = (1753,145) if hero else (147,933)
        w,h = (1800,1000) if arena else (12200,9000)
        origin = 4000 if arena else -3400
        dpi = width/1920
        scale = (214/math.hypot(w,h) if hero else 226/w)*dpi
        old = [s[k] for k in ("orders","hero_orders","units","selected")]
        rows = traces[role] = []
        eye_delta = s["eye"][0]-s["focus"][0]
        def x(): return (s["eye"][1]-origin)*scale
        def send(action,u,v=0):
            probe(f"screen {action} {cx*dpi+u} {cy*dpi+v}")
        def sample(label,points,action="hold"):
            count = s.get("map_samples",0)
            for u in points: send(action,u)
            yield
            assert s["map_drag"] and s["captured"]
            a,b,gx,gy = s["map_sample"]
            received = s["map_samples"]-count if count else 1
            rows.append([label,points,received,a,b,gx,gy,x(),s["map_frame"],s["time"],time.monotonic()])
            assert s["map_frame"] and received==len(points), rows[-1]
            assert math.dist(s["focus"],[s["eye"][0]-eye_delta,s["eye"][1]])<.001
            if label in ("start","fast","jump"):
                assert near(s["focus"],(gx,gy),.001), rows[-1]
        begin = s["time"]
        # inspect сдвигает только курсор Slate. При запоздалом событии
        # камера должна видеть актуальную позицию, включая следующий кадр.
        yield from sample("start",[-24],"down")
        for u in (-12,0,12):
            before = s["map_samples"]
            send("inspect",u)
            yield
            assert s["captured"] and s["map_frame"] and s["map_samples"]==before
            assert math.dist(s["map_cursor"],s["map_sample"][:2])<.001
            assert near(s["focus"],s["map_sample"][2:],.001) and abs(x()-u)<2
        # После события курсор успел пройти ещё один физический пиксель.
        before = s["map_samples"]
        send("hold",23)
        send("inspect",24)
        yield
        assert s["map_samples"]==before+1 and s["map_frame"]
        assert math.dist(s["map_cursor"],s["map_sample"][:2])<.001
        assert near(s["focus"],s["map_sample"][2:],.001) and abs(x()-24)<2
        # Событие ещё точнее платформенного целого пикселя. Округление
        # не должно подменить цель ни на этом кадре, ни при остановке.
        yield from sample("jump",[-18.375])
        exact = x()
        yield from frames(5)
        assert abs(x()-exact)<.001 and s["map_frame"]
        send("up",-18.375)
        yield
        assert abs(x()-exact)<.001
        assert not s["map_drag"] and not s["captured"]
        console("csvprofile start")
        yield from sample("start",[-24],"down")
        steps = []
        for i in range(96):
            prev = x()
            yield from sample("alternate",[-23+i//2] if i%2==0 else [])
            if i>=8: steps.append(x()-prev)
        cv = statistics.pstdev(steps)/statistics.mean(steps)
        note(f"{role} {fps} Гц, CV {cv:.5f}, остановок {sum(abs(t)<.0001 for t in steps)}, максимум {max(steps):.4f}")
        if cv>=.999: errors.append(role)
        runs = []
        for n in (1,8):
            yield from sample("jump",[-15])
            runs.append([])
            for i in range(36):
                last = x()
                yield from sample("slow"+str(n),[-15+(i+j/n)*15*dt for j in range(1,n+1)])
                target = (s["map_sample"][3]-origin)*scale
                assert last <= x() <= target+.0001 and target-x() <= 15*.033
                runs[-1].append(x())
            for i in range(6):
                yield from sample("pause",[])
                if (i+1)*dt>=.033: assert abs(target-x())<.0001
        assert math.dist(*runs)<.001
        yield from sample("jump",[-30])
        for i in range(1,1+fps//10):
            yield from sample("fast",[-30+i*600*dt])
        # Целый пиксель через 2, 4 или 9–10 кадров. Эталон №20 сразу применял ограниченную цель.
        yield from sample("jump",[-20])
        yield from frames(math.ceil(fps/15)-1)
        raw, view = [], []
        for i in range(fps//3):
            step = 15*i//fps
            last = x()
            start = i==0 or step!=15*(i-1)//fps
            if start: changed = i
            yield from sample("sparse",[-19+step] if start else [])
            target = (s["map_sample"][3]-origin)*scale
            assert last<=x()+.0001 and -.0001<=target-x()<=.033*15
            if (i-changed)*dt>=.033: assert abs(target-x())<.0001
            raw.append(float(start))
            view.append(x()-last)
        spread = statistics.pstdev(view)/statistics.mean(view)
        direct = statistics.pstdev(raw)/statistics.mean(raw)
        assert spread<direct
        note(f"{role} 15 пикс/с, CV {direct:.4f} → {spread:.4f}, остановок {sum(t<.0001 for t in view)}/{len(view)}")
        # У №20 каждый кадр сразу показывал последнюю точку. Сравниваем в целых периодах.
        patterns = [(2,0),(2,1,0),(3,0),(3,0,0),(2,0,0,0)]
        if fps in (30,60): patterns.extend([(5,0),(4,5,0,0),(5,4,0,0)])
        if fps==30: patterns.append((1,1,0,0,0))
        patterns.extend([(1,1,2,0),(1,2,1,0),(1,2)])
        if fps<=60: patterns.append((2,3))
        if fps==30 and not arena:
            # Периоды округлённой прямой при 7, 8 и 9 пикс/с.
            for speed in (8,7,9):
                patterns.append(tuple(i*speed//fps-(i-1)*speed//fps
                                      for i in range(fps//math.gcd(speed,fps))))
        # Один пик за период, пропуск до или после него. Граница быстрого
        # движения в пикселях за кадр зависит от частоты обновления.
        if fps==144:
            patterns.extend([(1,1,2.01,0),(1,1,2.02,0),(.95,.95,2.1,0),(0,0,1,1,3),
                             (1,1,0,2.02),(1,.5,1,1,2.1,0,1)])
        if fps==60:
            patterns.extend([(2,2,5,0),(2,2,0,5),(2,2,4.8,0),(1,1,1,1,5,0),(5,1,0,1,5)])
        if fps==30:
            patterns.extend([(1,1,9.6,0),(1,1,9.8,0),(1,0,1,9.8)])
        for pattern in patterns:
            u = -54 if sum(pattern)>5 else -30
            yield from sample("jump",[u])
            speed = fps*statistics.mean(pattern)
            raw,view,lags = [],[],[]
            label = "/".join(map(str,pattern))
            repeats = 12 if sum(pattern)<=9 else 8
            for i,step in enumerate(pattern*repeats):
                last = x()
                u += step
                yield from sample(label,[u] if step else [])
                lag = (s["map_sample"][3]-origin)*scale-x()
                assert last<=x()+.0001 and -.0001<=lag<=.033*speed+.0001, rows[-1]
                if i>=2*len(pattern):
                    raw.append(step)
                    view.append(x()-last)
                    lags.append(1000*lag/speed)
            direct = statistics.pstdev(raw)/statistics.mean(raw)
            spread = statistics.pstdev(view)/statistics.mean(view)
            note(f"{role} {label}, CV {direct:.4f} → {spread:.4f}, максимум {max(view):.4f}, до {max(lags):.4f} мс")
            if spread>=direct-.001: errors.append((role,label))
            if pattern==(2,0) and fps==144:
                for _ in range(3):
                    u += 400*dt
                    last = x()
                    yield from sample("after-sparse",[u])
                    lag = (s["map_sample"][3]-origin)*scale-x()
                    if abs(lag)>.0001 or x()-last-400*dt>.2501: errors.append((role,"after-sparse",lag))
            if (pattern==(3,0) and fps==144) or (pattern==(5,0) and fps==60):
                for _ in range(3):
                    u += 600*dt
                    yield from sample("fast",[u])
        if fps==144:
            yield from sample("jump",[-47])
            raw,view = [],[]
            for i in range(fps):
                n = (i+1)*125//fps
                step = .75*(n-i*125//fps)
                last = x()
                yield from sample("125Hz",[-47+.75*n] if step else [])
                raw.append(step)
                view.append(x()-last)
            assert statistics.pstdev(view)/statistics.mean(view)<statistics.pstdev(raw)/statistics.mean(raw)
        # Возобновление после короткой паузы на медленной прямой.
        for gap in (1,2,3):
            for speed in (300,400,500,580):
                u = -36
                yield from sample("jump",[u])
                for _ in range(4):
                    u += 60*dt
                    yield from sample("lead",[u])
                for _ in range(gap): yield from sample("pause",[])
                label = f"restart/{gap}/{speed}"
                for _ in range(3):
                    last = x()
                    u += speed*dt
                    yield from sample(label,[u])
                    lag = (s["map_sample"][3]-origin)*scale-x()
                    extra = x()-last-speed*dt
                    if abs(lag)>.0001 or extra>.2501: errors.append((role,label,lag,extra))
        for gap in (1,math.ceil(.1*fps)):
            yield from sample("jump",[-30])
            for _ in range(gap): yield from sample("pause",[])
            yield from sample("fast",[-30+600*dt])
            for _ in range(gap): yield from sample("pause",[])
            yield from sample("jump",[24])
        yield from sample("jump",[0])
        yield from sample("turn",[1])
        last = x()
        yield from sample("turn",[0])
        assert x() < last
        yield from sample("edge",[w*.5*scale-1])
        yield from sample("edge",[w*.5*scale+.5])
        assert abs(x()-w*.5*scale)<.0001
        send("hold",w*.5*scale+1,-h*.5*scale+1)
        yield
        send("hold",w*.5*scale+1,-h*.5*scale-1)
        yield
        assert s["map_frame"] and near([s["eye"][0]-eye_delta,s["eye"][1]],(h/2,origin+w/2),.001)
        # У края сравниваем вид с фактической ограниченной целью на свободной оси.
        # На короткой стороне арены при 720p есть только 69 пикселей для пробы.
        edges = result.setdefault("edges",{})[role] = []
        small,peak = {30:(1,9.8),60:(2,5),144:(1,2.02)}[fps]
        cycles = [(small,small,peak,0),(small,small,0,peak)]
        if fps==60: cycles.append((4,5,0,0))
        if fps==144: cycles.extend([(1,1,3,0),(1,0)])
        for axis in (0,1):
            for sign in (-1,1):
                offset = sign*(h,w)[axis]/2
                limit = offset + (origin if axis else 0)
                def along(pos):
                    outside = offset*scale+sign*10
                    if axis==0: send("hold",pos,-outside)
                    else: send("hold",outside,-pos)
                def measure():
                    view = (s["eye"][0]-eye_delta,s["eye"][1])
                    target = s["map_sample"][2:]
                    assert s["map_drag"] and s["captured"] and s["map_frame"]
                    assert abs(view[axis]-limit)<.001 and abs(target[axis]-limit)<.001
                    return target[1-axis]*scale,view[1-axis]*scale
                for cycle in cycles:
                    u = -30 if axis else -52
                    send("hold",0,0)
                    yield
                    along(u)
                    yield
                    target,view = measure()
                    assert abs(target-view)<.0001
                    speed = fps*statistics.mean(cycle)
                    series = []
                    edges.append([axis,sign,cycle,series])
                    for step in cycle*min(8,int(-2*u/sum(cycle))):
                        u += step
                        if step: along(u)
                        yield
                        previous,last = target,view
                        target,view = measure()
                        lag = (target-view)/speed
                        assert last<=view+.0001 and -.000001<=lag<=.033001
                        series.append([target-previous,view-last,lag,s["time"]])
                    direct,filtered = [statistics.pstdev(q)/statistics.mean(q)
                                       for q in list(zip(*series[2*len(cycle):]))[:2]]
                    if filtered>=direct-.001:
                        errors.append((role,axis,sign,cycle,direct,filtered))
                along(u-600*dt)
                yield
                target,view = measure()
                assert abs(target-view)<.0001
        send("up",0)
        yield
        console("csvprofile stop")
        length = round((s["time"]-begin)*fps)
        yield from frames(32)
        assert not s["map_drag"] and not s["captured"]
        for end in ("release","escape","uncapture"):
            yield from sample("start",[0],"down")
            yield from sample("single",[.5])
            px = x()
            target = (s["map_sample"][3]-origin)*scale
            assert px<target
            if end=="escape":
                yield from press("Escape")
            elif end=="uncapture":
                probe("uncapture")
            else:
                send("up",.5)
                px = target
            for i in range(6):
                yield
                assert not s["map_drag"] and not s["captured"]
                assert abs(x()-px)<.0001, (end,px,x())
            if end!="release": send("up",.5)
            yield
        if not hero and width==1280:
            # Левый край схемы попадает в полосу обычной прокрутки.
            yield from sample("start",[-70],"down")
            last=x()
            send("up",-70)
            yield
            assert abs(x()-last)<.0001, ("Отпускание в полосе прокрутки",last,x())
            send("move",0)
            yield
        assert old==[s[k] for k in ("orders","hero_orders","units","selected")]
        return length
    yield from trial("yard")
    yield from press("Tab")
    yield from frames(4)
    yield from trial("hero")
    def enter():
        probe("arenahealth")
        probe("warp santa 600 700")
        yield from frames(3)
        yield from press("SpaceBar")
        yield from left((600,1000))
        yield from until(lambda:s["arena"],"Вход на арену")
        yield from frames(12)
    yield from enter()
    duration = yield from trial("arena")
    # У противников на арене собственные маршруты. Повторяем тот же интервал без ведения.
    yield from reset()
    yield from press("Tab")
    yield from enter()
    console("csvprofile start")
    yield from frames(duration)
    console("csvprofile stop")
    yield from frames(32)
    assert not errors, ("Разброс не снижен",errors)
