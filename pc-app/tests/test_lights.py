"""Playing straight onto WLED lights: the engine (the pad's own toy code), the packets, and a pretend light
on this machine that the app finds, takes over while music plays, and lets go of when it stops."""
import json, os, socket, subprocess, sys, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from btl_music import app, lights, synth
from btl_music.link import Packer
from btl_music.dsp import Analyzer

if not os.path.exists(lights.engine_path()):
    subprocess.check_call([sys.executable, os.path.join(os.path.dirname(__file__), "..", "native", "build.py")])


def packets(seconds=6):
    """The messages the app would send for the made-up drum track."""
    x, _ = synth.drum_track(seconds=seconds)
    an, pk, out, n = Analyzer(synth.SR, 1.0), Packer(), [], 0
    for i in range(0, len(x) - 1024, 1024):
        for fr in an.feed(x[i:i + 1024].astype("float32")):
            pk.add(fr); n += 1
            if n % 2 == 0: out.append(pk.pack())
    return [p for p in out if p]


def test_engine_draws_the_music():
    assert lights.engine() is not None, lights.engine_error
    t = lights.Toy(120, seed=7)
    px = t.frame(0.02); assert len(px) == 360
    pk = packets()
    peak, worst, prev, white = 0, 0, None, 0
    for p in pk:
        assert t.music(p) == 1
        px = t.frame(1 / 47.0)
        peak = max(peak, max(px))
        if prev: worst = max(worst, max(abs(a - b) for a, b in zip(px, prev)))
        white += sum(1 for i in range(0, 360, 3) if min(px[i:i + 3]) > 150)
        prev = px
    print("music on 120 LEDs: peak", peak, "biggest single-frame change", worst, "white LEDs", white)
    assert peak > 60 and worst < 90 and white == 0            # it lights up, calmly, and never white
    assert t.music(b"junk") == 0
    # the modes that play by themselves do so with no input at all
    for mode in lights.MODES:
        if mode not in lights.SELF_RUNNING: continue
        t = lights.Toy(60, mode, seed=3); lit = 0
        for _ in range(400): lit += any(t.frame(0.02))
        assert lit > 100, (mode, lit)
    # Music bars: six sections with dark LEDs between; with drums and bass playing, the bass end moves
    t = lights.Toy(120, 20, seed=1); low = high = 0; gaps = 0
    for p in pk:
        t.music(p); px = t.frame(1 / 47.0)
        lit = [sum(px[i * 3:i * 3 + 3]) > 60 for i in range(120)]
        low = max(low, sum(lit[0:20])); high = max(high, sum(lit[100:120]))
        gaps += sum(lit[k * 20 + 17:k * 20 + 20] != [False] * 3 for k in range(6))
    print("music bars on 120 LEDs: tallest bass bar", low, "tallest treble bar", high, "of 17")
    assert low >= 12 and high >= 6 and gaps == 0
    # the sliders are the pad's dials: "how many bars" at its lowest leaves two bars, i.e. two dim base LEDs when idle
    assert lights.clean_dials({"20": [99, -99], "15": ["x"], "7": [1, 1]}) == {"19": [0, 0, 0], "20": [8, -4, 0], "15": [0, 0, 0], "16": [0, 0, 0], "21": [0, 0, 0], "22": [0, 0, 0]}
    t = lights.Toy(120, 20, seed=1); t.dial(1, -4); px = t.frame(0.02)
    assert sum(1 for i in range(120) if any(px[i * 3:i * 3 + 3])) == 2
    # the ones you play: nothing much until the dial turns, then the light moves (Follow: one click, one step)
    t = lights.Toy(60, 1, seed=3); a = t.frame(0.02); t.dial(0, 20)
    for _ in range(50): b = t.frame(0.02)
    brightest = lambda px: max(range(60), key=lambda i: sum(px[i * 3:i * 3 + 3]))
    assert brightest(b) > brightest(a) + 10
    groups = lights.mode_groups(); ids = [m for _, ms in groups for m, _ in ms]
    assert sorted(ids) == sorted(lights.MODES) and len(set(ids)) == len(ids) and 3 not in ids and groups[0][1][0][0] == 19
    assert lights.Toy(99999).leds == lights.engine().btl_max_leds()


def test_parts_and_corners():
    L = lights.Light("192.168.1.5"); L.leds = 100
    assert L.part() == (0, 100)
    L.from_, L.to = 10, 59; assert L.part() == (10, 50)
    L.to = 500; assert L.part() == (10, 90)
    L.from_, L.to = 300, -1; assert L.part() == (99, 1)
    L.from_, L.to, L.walls = 10, 59, "40, 5, 25;  70 x"
    assert lights.wall_list(L.walls) == [40, 5, 25, 70] and L.cuts(False) == [30, 15] and L.cuts(True) == [20, 35]
    c = app.clean_settings({"lights": [{"addr": "192.168.1.5", "from": "12", "to": 5, "walls": "9; 30 abc"}], "bar_repeat": 1})
    assert c["lights"][0] == {"addr": "192.168.1.5", "name": "192.168.1.5", "use": True, "from": 12, "to": -1, "walls": "9, 30"} and c["bar_repeat"] is True
    assert app.clean_settings({"lights": [{"addr": "192.168.1.5"}]})["lights"][0] == {"addr": "192.168.1.5", "name": "192.168.1.5", "use": True}
    # the engine: walls reach Music bars, and the finder reports its LED
    t = lights.Toy(120, 20, seed=1); t.walls([40, 70], False); t.dial(1, -4); px = t.frame(0.02)
    assert sum(1 for i in range(120) if any(px[i * 3:i * 3 + 3])) == 2                 # idle: 2 bars, so 2 dim base LEDs
    t = lights.Toy(50, 22); assert t.finder() == 0; t.dial(0, 4); t.dial(1, 1); assert t.finder() == 14
    px = t.frame(0.02); assert px[14 * 3:15 * 3] == b"\xff\xff\xff"                      # white...
    t.dial(2, 1); px = t.frame(0.02); assert px[14 * 3:15 * 3] == b"\xff\x00\x00"         # ...or red (the third control)
    assert sum(1 for i in range(50) if any(px[i * 3:i * 3 + 3])) == 2                     # just LED 0's mark and the light: no marks every 10
    # Matrix: the third control is the tail length; shorter tails = fewer lit LEDs for the same drops
    def lit_avg(tail):
        t = lights.Toy(200, 21, seed=5); t.dial(2, tail); n = 0
        for f in range(600):
            px = t.frame(0.02)
            if f > 200: n += sum(1 for i in range(200) if sum(px[i * 3:i * 3 + 3]) > 30)
        return n / 400
    short, mid, long_ = lit_avg(-8), lit_avg(0), lit_avg(10)
    print("matrix lit LEDs, short/normal/long tails:", round(short), round(mid), round(long_))
    assert short < mid * 0.6 and long_ > mid * 1.5


def test_packets():
    px = (bytes(range(256)) * 12)[:1000 * 3]                     # 1000 LEDs
    ps = lights.dnrgb(px)
    assert [len(p) for p in ps] == [4 + 489 * 3, 4 + 489 * 3, 4 + 22 * 3]
    assert ps[0][:4] == bytes((4, 2, 0, 0)) and ps[1][:4] == bytes((4, 2, 489 >> 8, 489 & 255)) and ps[2][:4] == bytes((4, 2, 978 >> 8, 978 & 255))
    assert b"".join(p[4:] for p in ps) == px
    assert lights.flipped(bytes((1, 2, 3, 4, 5, 6, 7, 8, 9))) == bytes((7, 8, 9, 4, 5, 6, 1, 2, 3)) and lights.flipped(b"") == b""
    assert lights.clean_addr(" http://192.168.1.50/ ") == "192.168.1.50" and lights.clean_addr("10.0.0.7:8080") == "10.0.0.7:8080"
    for bad in ("8.8.8.8", "wled.local", "", None, "192.168.1.999", "192.168.1.5:99999", "0.0.0.0", "192.168.1.5/json"):
        assert lights.clean_addr(bad) is None, bad


class FakeWled:
    """Enough of a WLED light: /json/info, /json/state (GET and POST), and the realtime UDP port."""

    def __init__(self, leds=90, on=False):
        self.state = {"on": on, "lor": 1}
        self.posts = []
        self.frames = []
        self.live_from = None          # pretend another sender (a pad) is playing on it
        fake = self

        class H(BaseHTTPRequestHandler):
            def log_message(self, *a): pass

            def _send(self, obj):
                b = json.dumps(obj).encode(); self.send_response(200); self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)

            def do_GET(self):
                if self.path == "/json/info": return self._send({"ver": "0.15.0", "name": "Pretend strip", "leds": {"count": leds}, "live": fake.live_from is not None, "lip": fake.live_from or ""})
                if self.path == "/json/si": return self._send({"state": fake.state, "info": {"ver": "0.15.0", "name": "Pretend strip", "leds": {"count": leds}, "live": fake.live_from is not None, "lip": fake.live_from or ""}})
                if self.path == "/json/state": return self._send(fake.state)
                self.send_response(404); self.end_headers()

            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))) or b"{}")
                fake.posts.append(body); fake.state.update(body); self._send(fake.state)

        self.http = ThreadingHTTPServer(("127.0.0.1", 0), H)
        threading.Thread(target=self.http.serve_forever, daemon=True).start()
        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); self.udp.bind(("127.0.0.1", 0)); self.udp.settimeout(0.2)
        self.addr = f"127.0.0.1:{self.http.server_address[1]}"
        self.run = True
        threading.Thread(target=self._listen, daemon=True).start()

    def _listen(self):
        while self.run:
            try: self.frames.append((time.monotonic(), self.udp.recv(2000)))
            except socket.timeout: pass


def test_a_light_is_taken_over_for_music_and_given_back():
    lights.QUIET_AFTER = 1.0
    w = FakeWled(leds=90, on=False)
    assert lights.probe(w.addr) == {"addr": w.addr, "name": "Pretend strip", "leds": 90}
    assert lights.probe("127.0.0.1:9") is None
    show = lights.Show(udp_port=w.udp.getsockname()[1]); show.start()
    sender = app.Sender(["127.0.0.1"]); sender.start()
    settings = app.clean_settings({"lights": [{"addr": w.addr, "use": True}], "lights_on": True})
    core = app.Core(sender, settings, show)
    time.sleep(0.6)
    assert not w.frames and not w.posts and show.state()["waiting"]            # silence: the light is left alone
    threading.Thread(target=app.demo_loop, args=(core, 3.0), daemon=True).start()
    time.sleep(3.0)
    st = show.state()
    assert st["playing"] and st["lights"][0]["state"] == "on" and st["lights"][0]["leds"] == 90 and st["lights"][0]["name"] == "Pretend strip"
    assert show.driving() == ["127.0.0.1"] and core.packer.driving == ["127.0.0.1"]   # and the pad is told which light is taken
    assert w.posts == [{"on": True, "lor": 0}]                                  # it was off, and set to ignore realtime: both fixed, once
    n = len(w.frames); rate = n / (w.frames[-1][0] - w.frames[0][0])
    print(f"frames to the light: {n}, {rate:.0f} a second")
    assert 35 <= rate <= 60
    assert all(len(d) == 4 + 90 * 3 and d[:4] == bytes((4, 2, 0, 0)) for _, d in w.frames)
    assert max(max(d[4:]) for _, d in w.frames) > 60                            # something was drawn
    time.sleep(2.2)                                                             # the music has stopped
    n = len(w.frames); time.sleep(0.5)
    assert len(w.frames) == n and not show.state()["playing"] and show.state()["waiting"] and show.driving() == []
    assert w.posts[-1] == {"on": False} and len(w.posts) == 2                   # we'd switched it on, so it's switched back off
    # a mode that plays by itself needs no music; unticking the light stops it
    core.settings = app.clean_settings(dict(core.settings, light_mode=15)); core.apply_settings()
    time.sleep(1.0)
    assert show.state()["playing"] and len(w.frames) > n + 20
    # flipped: the same picture arrives end for end (Music bars' first LED of each bar is always lit, so its place shows)
    show.last_sound = time.monotonic() + 60                                     # (as if music were playing)
    core.settings = app.clean_settings(dict(core.settings, light_mode=20, lights_flip=False)); core.apply_settings(); time.sleep(0.5)
    assert w.frames[-1][1][4:7] != b"\0\0\0" and w.frames[-1][1][-3:] == b"\0\0\0"
    # a slider reaches the running show: fewer bars = fewer lit base LEDs (music has stopped, so that's all that's lit... once the bars have sunk)
    count = lambda: sum(1 for i in range(90) if any(w.frames[-1][1][4 + i * 3:7 + i * 3]))
    assert count() == 6
    core.settings = app.clean_settings(dict(core.settings, light_dials={"20": [0, -4]})); core.apply_settings(); time.sleep(0.4)
    assert count() == 2 and show.state()["dials"][1]["value"] == -4 and show.state()["dials"][1]["base"] == 6
    core.settings = app.clean_settings(dict(core.settings, light_dials={"20": [0, 2]})); core.apply_settings(); time.sleep(0.4)
    assert count() == 8
    core.settings = app.clean_settings(dict(core.settings, light_dials={})); core.apply_settings(); time.sleep(0.4)
    assert count() == 6
    core.settings = app.clean_settings(dict(core.settings, lights_flip=True)); core.apply_settings(); time.sleep(0.5)
    assert w.frames[-1][1][4:7] == b"\0\0\0" and w.frames[-1][1][-3:] != b"\0\0\0"
    # a pad starts playing on the light: the app keeps off it until the pad lets go, even if the app is used
    show.override_until = 0; w.live_from = "192.168.1.160"; time.sleep(2.0)
    n = len(w.frames); time.sleep(0.5)
    assert len(w.frames) == n and show.state()["lights"][0]["held"] and show.driving() == []
    show.touch(); time.sleep(0.5)                                                       # using the app doesn't take it back
    assert len(w.frames) == n and show.state()["lights"][0]["held"]
    w.live_from = None; time.sleep(3.2)                                                 # the pad lets go: the app plays again
    assert len(w.frames) > n + 10 and not show.state()["lights"][0]["held"]
    # someone switches the light off (a pad's "all lights off"): the app stops sending there (WLED would show the
    # frames anyway), and starts again when it's switched on
    w.state["on"] = False; time.sleep(1.0); n = len(w.frames); time.sleep(0.5)
    assert len(w.frames) == n and show.state()["lights"][0]["held"] and show.state()["lights"][0]["held_by"] == "off"
    w.state["on"] = True; time.sleep(3.2)
    assert len(w.frames) > n + 10 and not show.state()["lights"][0]["held"]
    # LED finder on part of the strip: the toy plays on LEDs 10-59 only, and the page is told which LED is lit
    lit = lambda: [i for i in range(90) if w.frames[-1][1][4 + i * 3:7 + i * 3] == b"\xff\xff\xff"]
    core.settings = app.clean_settings(dict(core.settings, light_mode=22, lights_flip=False, lights=[{"addr": w.addr, "use": True, "from": 10, "to": 59}])); core.apply_settings(); time.sleep(0.5)
    f = w.frames[-1][1][4:]
    assert len(f) == 270 and f[:30] == bytes(30) and f[60 * 3:] == bytes(90) and lit() == [10]
    assert show.state()["lights"][0]["finder"] == 10
    show.turn(0, 7); show.turn(1, 2); time.sleep(0.4)
    assert lit() == [37] and show.state()["lights"][0]["finder"] == 37
    core.settings = app.clean_settings(dict(core.settings, lights_flip=True)); core.apply_settings(); time.sleep(0.4)
    assert lit() == [59 - 27] and show.state()["lights"][0]["finder"] == 32          # flipped: same toy LED, counted from the other end of the part
    core.settings = app.clean_settings(dict(core.settings, lights=[{"addr": w.addr, "use": True}], lights_flip=False)); core.apply_settings(); time.sleep(0.4)
    assert lit() == [0]                                                              # the whole strip again: a new toy, from LED 0
    show.last_sound = 0; core.settings = app.clean_settings(dict(core.settings, light_mode=15, lights_flip=False)); core.apply_settings(); time.sleep(0.3)
    # the mouse wheel: in a mode you play it reaches the toy; in a mode with a slider for that dial it moves the slider
    from http.server import ThreadingHTTPServer
    import urllib.request
    srv = ThreadingHTTPServer(("127.0.0.1", 0), app.make_handler(core)); threading.Thread(target=srv.serve_forever, daemon=True).start()
    post = lambda path, body: urllib.request.urlopen(urllib.request.Request(f"http://127.0.0.1:{srv.server_address[1]}{path}", json.dumps(body).encode(), {"Content-Type": "application/json"}), timeout=2).read()
    orig = app.save_settings; app.save_settings = lambda s, path=None: None
    try:
        core.settings = app.clean_settings(dict(core.settings, light_mode=1, lights_flip=False)); core.apply_settings(); time.sleep(0.5)
        spot = lambda: max(range(90), key=lambda i: sum(w.frames[-1][1][4 + i * 3:7 + i * 3]))
        before = spot(); post("/turn", {"d": 0, "n": 30}); time.sleep(1.0)
        assert spot() > before + 15, (before, spot())
        core.settings = app.clean_settings(dict(core.settings, light_mode=15)); core.apply_settings()
        post("/turn", {"d": 1, "n": 3}); assert core.settings["light_dials"]["15"] == [0, 3, 0]
        post("/turn", {"d": 1, "n": 99}); assert core.settings["light_dials"]["15"] == [0, 14, 0]
        post("/reverse", {"on": True}); time.sleep(0.5); assert {"seg": {"rev": True}} in w.posts
    finally:
        app.save_settings = orig
    core.settings = app.clean_settings(dict(core.settings, lights_on=False)); core.apply_settings()
    time.sleep(0.4); n = len(w.frames); time.sleep(0.4)
    assert len(w.frames) == n and not show.state()["playing"]
    # a light that isn't there says so, and doesn't hold anything up
    core.settings = app.clean_settings({"lights": [{"addr": "127.0.0.1:9"}, {"addr": w.addr}], "lights_on": True, "light_mode": 15}); core.apply_settings()
    for _ in range(80):                                                          # (Windows takes a couple of seconds to give up on a closed port)
        time.sleep(0.1)
        by = {l["addr"]: l for l in show.state()["lights"]}
        if by["127.0.0.1:9"]["state"] == "failed" and by[w.addr]["state"] == "on": break
    assert by["127.0.0.1:9"]["state"] == "failed" and "answered" in by["127.0.0.1:9"]["error"]
    assert by[w.addr]["state"] == "on" and show.state()["playing"]
    show.stop = True; sender.stop = True; w.run = False


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"): fn(); print("ok", name)
    print("ALL LIGHTS TESTS PASSED")
