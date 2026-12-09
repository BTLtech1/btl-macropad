"""The app end to end, with a made-up track instead of a sound card: packets really go out over UDP."""
import json, os, socket, sys, threading, time, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from btl_music import app
from btl_music.link import unpack, PORT


def test_settings_are_cleaned_and_saved(tmp=None):
    import tempfile
    d = tempfile.mkdtemp(); p = os.path.join(d, "x", "settings.json")
    assert app.load_settings(p) == app.DEFAULTS                                    # no file yet
    app.save_settings({"sensitivity": 2.0, "delay_ms": 120}, p)
    assert app.load_settings(p) == dict(app.DEFAULTS, sensitivity=2.0, delay_ms=120)
    assert app.clean_settings({"sensitivity": 99, "delay_ms": -5}) == dict(app.DEFAULTS, sensitivity=3.0, delay_ms=0)
    # lights: only addresses on a home network, no repeats, a sane mode
    c = app.clean_settings({"lights": [{"addr": "192.168.1.50", "name": "Desk"}, {"addr": "192.168.1.50"}, {"addr": "8.8.8.8"}, {"addr": "evil.example"}, "junk",
                                       {"addr": "http://10.0.0.7/", "use": False}], "lights_on": 1, "light_mode": 999})
    assert c["lights"] == [{"addr": "192.168.1.50", "name": "Desk", "use": True}, {"addr": "10.0.0.7", "name": "10.0.0.7", "use": False}]
    assert c["lights_on"] is True and c["light_mode"] == 19 and app.clean_settings({"light_mode": 15})["light_mode"] == 15
    assert app.clean_settings({"sensitivity": "junk", "delay_ms": None, "extra": 1}) == app.DEFAULTS
    with open(p, "w") as f: f.write("{not json")
    assert app.load_settings(p) == app.DEFAULTS                                    # a damaged file doesn't stop it starting


def test_update_check():
    assert app.newer("0.4.1", "0.4.0") and app.newer("0.10.0", "0.9.9") and app.newer("1.0", "0.9.9")
    assert not app.newer("0.4.0", "0.4.0") and not app.newer("0.3.9", "0.4.0") and not app.newer("", "0.4.0") and not app.newer("junk", "0.4.0")
    from http.server import BaseHTTPRequestHandler, HTTPServer
    body = [b'{"version": "9.9.9"}']
    class H(BaseHTTPRequestHandler):
        def log_message(self, *a): pass
        def do_GET(self): self.send_response(200); self.end_headers(); self.wfile.write(body[0])
    srv = HTTPServer(("127.0.0.1", 0), H); threading.Thread(target=srv.serve_forever, daemon=True).start()
    url = f"http://127.0.0.1:{srv.server_address[1]}/x.json"
    assert app.fetch_latest(url) == "9.9.9"
    body[0] = b"<html>not json"; assert app.fetch_latest(url) == ""
    body[0] = b'{"version": "rm -rf"}'; assert app.fetch_latest(url) == ""
    assert app.fetch_latest("http://127.0.0.1:9/x.json", timeout=1) == ""             # offline: no fuss
    core = app.Core(app.Sender(["127.0.0.1"]), dict(app.DEFAULTS))
    assert core.state()["update"] is False and core.state()["version"] == app.__version__
    core.latest = "99.0.0"; st = core.state(); assert st["update"] is True and st["latest"] == "99.0.0" and st["download"].startswith("https://")


def test_updater_pieces():
    import hashlib, tempfile, stat
    from btl_music import update as up
    from http.server import SimpleHTTPRequestHandler, HTTPServer
    import functools
    d = tempfile.mkdtemp(); web = os.path.join(d, "web"); os.makedirs(web)
    good = b"MZ" + bytes(range(256)) * 40
    open(os.path.join(web, "BTL-Music.exe"), "wb").write(good); open(os.path.join(web, "page.html"), "wb").write(b"<html>" * 500)
    sha = hashlib.sha256(good).hexdigest()
    json.dump({"version": "1.2.3", "sha256": sha, "size": len(good)}, open(os.path.join(web, "btl-music.json"), "w"))
    class Q(SimpleHTTPRequestHandler):
        def log_message(self, *a): pass
    srv = HTTPServer(("127.0.0.1", 0), functools.partial(Q, directory=web)); threading.Thread(target=srv.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{srv.server_address[1]}/"
    assert up.fetch_info(base + "btl-music.json") == {"version": "1.2.3", "sha256": sha, "size": len(good)}
    assert up.fetch_info(base + "page.html") is None and up.fetch_info(base + "missing.json") is None
    dest = os.path.join(d, "new.bin"); seen = []
    assert up.download(base + "BTL-Music.exe", dest, sha, len(good), seen.append) == len(good) and open(dest, "rb").read() == good and seen
    for url, s256, size, why in ((base + "BTL-Music.exe", "0" * 64, len(good), "match"), (base + "BTL-Music.exe", "", len(good), "match"),
                                 (base + "BTL-Music.exe", sha, len(good) + 5, "cut short"), (base + "page.html", sha, 0, "Windows program")):
        try: up.download(url, dest, s256, size); assert False, why
        except ValueError as e: assert why in str(e), (why, str(e))
    # the address can only be pointed elsewhere on this same computer
    os.environ["BTL_MUSIC_UPDATE_URL"] = "http://evil.example/x.json"; assert up.update_url() == up.UPDATE_URL
    os.environ["BTL_MUSIC_UPDATE_URL"] = "http://127.0.0.1:1/x.json"; assert up.update_url() == "http://127.0.0.1:1/x.json"
    del os.environ["BTL_MUSIC_UPDATE_URL"]; assert up.update_url() == up.UPDATE_URL
    assert "_MEIPASS2" not in up.clean_env() and up.clean_env()["PYINSTALLER_RESET_ENVIRONMENT"] == "1"
    # run from source there's nothing to swap, and it says so instead of doing anything
    core = app.Core(app.Sender(["127.0.0.1"]), dict(app.DEFAULTS)); core.latest_info = {"version": "9.0.0", "sha256": sha, "size": len(good)}
    assert up.exe_path() is None and core.install_update() is False and "running from source" in core.update_error and not core.quit
    assert app.clean_settings({})["auto_update"] is True and app.clean_settings({"auto_update": 0})["auto_update"] is False
    if os.name != "nt":                                           # the swap itself, with two little scripts standing in for the app
        exe = os.path.join(d, "app.exe"); new = exe + ".new"; mark = os.path.join(d, "ran.txt")
        open(exe, "w").write("#!/bin/sh\nexit 0\n"); open(new, "w").write(f"#!/bin/sh\necho \"$@\" > {mark}\n")
        for f in (exe, new): os.chmod(f, os.stat(f).st_mode | stat.S_IEXEC)
        up.swap_and_restart(exe, new, ["--background", "--updated"])
        for _ in range(40):
            if os.path.exists(mark): break
            time.sleep(0.05)
        assert open(mark).read().strip() == "--background --updated" and os.path.exists(exe + ".old") and not os.path.exists(new)
        up.remove_leftovers(exe); assert not os.path.exists(exe + ".old") and os.path.exists(exe)


def test_demo_track_reaches_the_network_and_the_page():
    rx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); rx.bind(("127.0.0.1", PORT)); rx.settimeout(0.5)
    sender = app.Sender(["127.0.0.1"]); sender.start()
    core = app.Core(sender, dict(app.DEFAULTS))
    from http.server import ThreadingHTTPServer
    srv = ThreadingHTTPServer(("127.0.0.1", 0), app.make_handler(core)); port = srv.server_address[1]
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    threading.Thread(target=app.demo_loop, args=(core, 5.0), daemon=True).start()
    got, t0 = [], time.time()
    while time.time() - t0 < 5.2:
        try: got.append((time.time() - t0, unpack(rx.recv(64))))
        except socket.timeout: pass
    pk = [p for _, p in got if p]
    rate = len(pk) / 5.0
    print(f"packets per second: {rate:.1f}")
    assert 40 <= rate <= 52
    evs = {}
    for p in pk: evs[p["evseq"]] = p
    kicks = sum(1 for p in evs.values() if p["kick"]); hats = sum(1 for p in evs.values() if p["hat"]); claps = sum(1 for p in evs.values() if p["clap"])
    print("events in 5 s of the demo track: kicks", kicks, "claps", claps, "hats", hats)
    assert 6 <= kicks <= 10 and 2 <= claps <= 5 and 6 <= hats <= 10               # 120 bpm from 1.0 s: about 8 kicks, 4 claps, 8 hats
    assert max(p["bass"] for p in pk) > 100
    seqs = [p["seq"] for p in pk]
    assert sum(1 for a, b in zip(seqs, seqs[1:]) if (b - a) & 255 != 1) <= 2       # none lost on the way (it's this machine)
    # the page and its state
    get = lambda path: urllib.request.urlopen(f"http://127.0.0.1:{port}{path}", timeout=2).read()
    assert b"BTL Music" in get("/") and b"How much it picks up" in get("/")
    st = json.loads(get("/state"))
    assert st["status"] == "listening" and st["counts"]["kick"] >= 6 and st["sent"] > 150 and "demo" in st["device"]
    post = lambda path, body, host=None: urllib.request.urlopen(urllib.request.Request(
        f"http://127.0.0.1:{port}{path}", json.dumps(body).encode(), {"Content-Type": "application/json", **({"Host": host} if host else {})}), timeout=2)
    orig = app.save_settings; saved = []; app.save_settings = lambda s, path=None: saved.append(dict(s))
    try:
        st = json.loads(post("/set", {"sensitivity": 2.2, "delay_ms": 250, "bogus": 1}).read())
        assert st["settings"] == dict(app.DEFAULTS, sensitivity=2.2, delay_ms=250) and saved[-1] == st["settings"]
        assert core.an.sens == 2.2 and abs(sender.delay - 0.25) < 1e-9
        try: post("/set", {"delay_ms": 0}, host="evil.example"); assert False, "a page on another site could change settings"
        except urllib.error.HTTPError as e: assert e.code == 403
        assert core.settings["delay_ms"] == 250
    finally:
        app.save_settings = orig
    # "save the last 20 seconds": a WAV of what it heard, readable back, no longer than 20 s
    import tempfile, wave
    import numpy as np
    d = tempfile.mkdtemp(); path = core.save_clip(d)
    with wave.open(path) as w:
        assert w.getnchannels() == 1 and w.getframerate() == core.sr and w.getsampwidth() == 2
        n = w.getnframes(); x = np.frombuffer(w.readframes(n), "<i2")
    assert 4 * core.sr <= n <= 5.5 * core.sr and np.abs(x).max() > 3000           # the 5 s of demo track, with sound in it
    core.feed(np.zeros(core.sr * 30, np.float32))
    assert core.recent_n <= (app.CLIP_SECONDS + 1) * core.sr                       # it only ever keeps about 20 s
    assert app.Core(sender, dict(app.DEFAULTS)).save_clip(d) is None               # nothing heard yet: nothing saved
    core.quit = True; sender.stop = True; srv.shutdown(); rx.close()


def test_delay_holds_packets_back():
    rx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); rx.bind(("127.0.0.1", PORT)); rx.settimeout(1.0)
    s = app.Sender(["127.0.0.1"]); s.delay = 0.3; s.start()
    t0 = time.monotonic(); s.push(b"BTLM" + bytes(14)); rx.recv(64); took = time.monotonic() - t0
    print(f"a 300 ms delay took {took * 1000:.0f} ms")
    assert 0.28 <= took <= 0.45
    s.stop = True; rx.close()


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"): fn(); print("ok", name)
    print("ALL APP TESTS PASSED")
