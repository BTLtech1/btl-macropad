"""BTL Music: the app. Listens to what this computer is playing, works out what's in it (dsp.py), and
broadcasts that to the BTL Macropad (link.py). A small page in your browser shows what it hears.

Threads:  main = audio capture (Windows wants the sound devices used from the thread that set them up)
          sender = sends the queued packets when they fall due (the Bluetooth delay lives here)
          web = the control page on http://127.0.0.1:8777
"""
import json, os, socket, sys, threading, time, urllib.parse, wave, webbrowser
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import numpy as np

from . import __version__
from .dsp import Analyzer, HOP
from .link import Packer, PORT, EVENTS
from .page import PAGE
from . import lights as lightlib
from . import update as updater
from . import tray as traylib
from . import pad as padlib

UI_PORT = 8777
CLIP_SECONDS = 20
RUN_KEY = r"Software\Microsoft\Windows\CurrentVersion\Run"
APP_NAME = "BTL Music"
DOWNLOAD_URL = "https://btltech1.github.io/btl-macropad/#music"


# ---------- is there a newer version? (the swap itself is in update.py) ----------
version_tuple = updater.version_tuple


def newer(latest, mine=__version__):
    a, b = version_tuple(latest), version_tuple(mine)
    return bool(a) and bool(b) and a > b


def fetch_latest(url=None, timeout=6):
    """The newest published version, or "" if it can't be found out (offline, say)."""
    info = updater.fetch_info(url, timeout)
    return info["version"] if info else ""


def update_loop(core, every=6 * 3600):
    while not core.quit:
        info = updater.fetch_info()
        if info: core.latest = info["version"]; core.latest_info = info
        core.checked = True
        # Started by an update and there's still a "newer" one? Then that update didn't take: leave that version
        # alone for this run (the button still offers it) rather than updating round in circles.
        if info and core.just_updated and core.skip_version is None: core.skip_version = core.latest if newer(core.latest) else ""
        if info and core.settings.get("auto_update") and newer(core.latest) and core.latest != core.skip_version: core.install_update()
        for _ in range(int(every)):
            if core.quit or core.check_now: break
            time.sleep(1)
        core.check_now = False


# ---------- settings ----------
def settings_path():
    base = os.environ.get("APPDATA") or os.path.expanduser("~/.config")
    return os.path.join(base, APP_NAME, "settings.json")


DEFAULTS = {"sensitivity": 1.0, "delay_ms": 0, "auto_update": True, "pad": padlib.default_layout(), "lights": [], "lights_on": False, "lights_flip": False, "bar_repeat": False, "light_dials": lightlib.clean_dials(None), "light_mode": lightlib.MODE_MUSIC}


def load_settings(path=None):
    s = dict(DEFAULTS)
    try:
        with open(path or settings_path()) as f: s.update({k: v for k, v in json.load(f).items() if k in DEFAULTS})
    except Exception:
        pass
    return clean_settings(s)


def clean_settings(s):
    out = dict(DEFAULTS)
    try: out["sensitivity"] = min(3.0, max(0.3, float(s.get("sensitivity", 1.0))))
    except Exception: pass
    try: out["delay_ms"] = int(min(1000, max(0, float(s.get("delay_ms", 0)))))
    except Exception: pass
    seen = []
    for d in (s.get("lights") if isinstance(s.get("lights"), list) else [])[:lightlib.MAX_LIGHTS]:
        a = lightlib.clean_addr(d.get("addr")) if isinstance(d, dict) else None
        if a and a not in [x["addr"] for x in seen]:
            e = {"addr": a, "name": str(d.get("name") or a)[:40], "use": bool(d.get("use", True))}
            try: f = max(0, min(5000, int(d.get("from", 0))))
            except Exception: f = 0
            try: t = int(d.get("to", -1)); t = -1 if t < f else min(t, 5000)
            except Exception: t = -1
            w = ", ".join(str(x) for x in lightlib.wall_list(d.get("walls", "")))
            if f or t >= 0 or w: e.update({"from": f, "to": t, "walls": w})
            seen.append(e)
    out["lights"] = seen
    out["auto_update"] = bool(s.get("auto_update", True))
    out["pad"] = padlib.clean_layout(s.get("pad"))
    out["lights_on"] = bool(s.get("lights_on", False))
    out["lights_flip"] = bool(s.get("lights_flip", False))
    out["bar_repeat"] = bool(s.get("bar_repeat", False))
    out["light_dials"] = lightlib.clean_dials(s.get("light_dials"))
    try: out["light_mode"] = int(s["light_mode"]) if int(s["light_mode"]) in lightlib.MODES else lightlib.MODE_MUSIC
    except Exception: pass
    return out


def save_settings(s, path=None):
    path = path or settings_path()
    try:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f: json.dump(s, f)
    except Exception:
        pass


# ---------- start with Windows ----------
def autostart_get():
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, RUN_KEY) as k:
            winreg.QueryValueEx(k, APP_NAME)
        return True
    except Exception:
        return False


def autostart_set(on):
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, RUN_KEY, 0, winreg.KEY_SET_VALUE) as k:
            if on:
                exe = sys.executable if getattr(sys, "frozen", False) else f'{sys.executable}" -m "btl_music'
                winreg.SetValueEx(k, APP_NAME, 0, winreg.REG_SZ, f'"{exe}" --background')
            else:
                try: winreg.DeleteValue(k, APP_NAME)
                except FileNotFoundError: pass
        return True
    except Exception:
        return False


# ---------- sending ----------
def local_addresses():
    """This computer's own IPv4 addresses, one per network it's on (Wi-Fi, Ethernet, a VPN...)."""
    out = set()
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET): out.add(info[4][0])
    except Exception:
        pass
    try:                                   # the address used to reach the wider network (never actually sends)
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.connect(("10.255.255.255", 1)); out.add(s.getsockname()[0]); s.close()
    except Exception:
        pass
    return sorted(a for a in out if not a.startswith("127."))


class Sender(threading.Thread):
    """Broadcasts each packet out of EVERY network this computer is on, so a VPN or a second adapter can't
    swallow it, after an optional delay (a Bluetooth speaker plays late; delaying the lights lines them up)."""

    def __init__(self, targets=None):
        super().__init__(daemon=True)
        self.targets = targets                 # None = broadcast; else a list of IPs (used by tests and --target)
        self.q = deque()
        self.delay = 0.0
        self.sent = 0
        self.socks = {}
        self.last_scan = 0.0
        self.stop = False
        self.error = ""
        self.also = None                       # called with each packet as it goes out (the lights played from here)

    def push(self, data):
        self.q.append((time.monotonic() + self.delay, data))
        while len(self.q) > 400: self.q.popleft()

    def _scan(self):
        self.last_scan = time.monotonic()
        want = set(local_addresses()) if self.targets is None else {""}
        for a in list(self.socks):
            if a not in want: self.socks.pop(a).close()
        for a in want:
            if a in self.socks: continue
            try:
                s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
                if a: s.bind((a, 0))
                self.socks[a] = s
            except Exception as e:
                self.error = f"network {a}: {e}"

    def run(self):
        while not self.stop:
            now = time.monotonic()
            if now - self.last_scan > 10 or not self.socks: self._scan()
            if not self.q or self.q[0][0] > now:
                time.sleep(0.004); continue
            _, data = self.q.popleft()
            if self.also:
                try: self.also(data)
                except Exception: pass
            ok = False
            for a, s in list(self.socks.items()):
                for t in (self.targets or ["255.255.255.255"]):
                    try: s.sendto(data, (t, PORT)); ok = True
                    except Exception as e: self.error = f"send via {a or 'default'}: {e}"
            if ok: self.sent += 1; self.error = ""


# ---------- the core: sound in, packets out ----------
class Core:
    def __init__(self, sender, settings, show=None):
        self.sender = sender
        self.show = show                           # plays on WLED lights directly (lights.Show), if there is one
        if show: sender.also = show.feed
        self.settings = settings
        self.sr = 48000
        self.an = Analyzer(self.sr, settings["sensitivity"])
        self.packer = Packer()
        self.hops = 0
        self.device = ""
        self.status = "starting"
        self.error = ""
        self.counts = {k: 0 for k in EVENTS}       # how many of each the page has to flash
        self.counts["beat"] = 0
        self.bpm = 0.0
        self.levels = {"volume": 0.0, "bass": 0.0, "mid": 0.0, "high": 0.0, "swell": 0.0, "hue": 0}
        self.silent = True
        self.quit = False
        self.tray = None                           # the tray icon (Windows), if there is one
        self.recent = deque()                      # the last CLIP_SECONDS of sound, for "save a clip for tuning"
        self.recent_n = 0
        self.latest = ""                           # the newest published version, once known
        self.checked = False; self.check_now = False
        self.latest_info = None; self.updating = ""; self.update_error = ""
        self.skip_version = None
        self.just_updated = False                  # this run was started by an update: don't update again (no loops)
        self.args = []                             # how it was started, to start the new version the same way
        self.pad = padlib.Pad(self)                # the on-screen macropad
        self.numpad = None                         # the keyboard's number pad as its keys (Windows; set up in main)
        self.found = -1                            # how many lights the last search found (-1 = not searched yet)
        self.apply_settings()

    def apply_settings(self):
        self.an.sens = self.settings["sensitivity"]
        self.sender.delay = self.settings["delay_ms"] / 1000.0
        if self.show: self.show.configure(self.settings["lights"], self.settings["lights_on"], self.settings["light_mode"], self.settings["lights_flip"], self.settings["light_dials"], self.settings["bar_repeat"])

    def change(self, **kw):
        """Changes some settings, as the page's /set does."""
        self.settings = clean_settings(dict(self.settings, **kw)); self.apply_settings(); save_settings(self.settings)

    def toy_turn(self, which, n):
        """The toy's dials (the page's mouse box, or the on-screen pad): like the real pad's toy dial, turning it
        starts the light show if it's off. Where the dial is a slider in this mode, it moves the slider."""
        if not n: return
        if self.show: self.show.touch()
        if not self.settings["lights_on"]: self.change(lights_on=True)
        mode = self.settings["light_mode"]
        slider = next((x for x in lightlib.DIALS.get(mode, []) if x[0] == which), None)
        if slider:
            d = {k: list(v) for k, v in self.settings["light_dials"].items()}
            d[str(mode)][which] += n
            self.change(light_dials=d)
        elif self.show: self.show.turn(which, n)

    def numpad_key(self, name):
        """A number-pad key while pad mode is on: + and - turn the first dial, the rest press the key tied to them."""
        if name in "+-":
            dials = self.settings["pad"]["dials"]
            self.pad.turn_role(dials[0]["role"] if dials else "bri", 1 if name == "+" else -1)
        else: self.pad.press(num=name)

    def install_update(self):
        """Downloads the new version, puts it in this one's place, starts it and quits. False (with update_error set) if it can't."""
        if self.updating: return False
        exe, info = updater.exe_path(), self.latest_info
        try:
            if not exe: raise ValueError("this copy is running from source, so there's no file to replace")
            if not info or not info.get("sha256"): raise ValueError("the published version has no checksum to check the download against")
            self.updating = "Downloading…"; self.update_error = ""
            def progress(pct): self.updating = f"Downloading… {pct}%"
            new = exe + ".new"
            updater.download(urllib.parse.urljoin(updater.update_url(), updater.EXE_NAME), new, info["sha256"], info.get("size", 0), progress)
            self.updating = "Restarting…"
            updater.swap_and_restart(exe, new, [a for a in self.args if a not in ("--background", "--updated")] + ["--background", "--updated"])
        except Exception as e:
            self.updating = ""
            self.update_error = ("Couldn't update by itself: " + (str(e) if isinstance(e, ValueError) else f"{type(e).__name__}: {e}") + ". Use the download button instead.")
            return False
        self.exit_soon(0.4)
        return True

    def exit_soon(self, after):
        """Quits the whole app in a moment (time for the last reply to go out), taking the tray icon away first."""
        self.quit = True
        if self.tray: self.tray.stop()
        threading.Timer(after, lambda: os._exit(0)).start()

    def find_lights(self):
        """Looks for WLED lights on this computer's network and adds the new ones (ticked)."""
        if not self.show or self.show.scanning: return
        self.show.scanning = True
        try:
            found = lightlib.scan(local_addresses())
            have = {d["addr"] for d in self.settings["lights"]}
            new = [{"addr": f["addr"], "name": f["name"], "use": True} for f in found if f["addr"] not in have]
            if new:
                merged = dict(self.settings); merged["lights"] = self.settings["lights"] + new
                if not have: merged["lights_on"] = True          # the first lights found: start playing on them straight away
                self.settings = clean_settings(merged); self.apply_settings(); save_settings(self.settings)
            self.found = len(found)
        finally:
            self.show.scanning = False

    def set_rate(self, sr):
        if sr != self.sr:
            self.sr = sr; self.an = Analyzer(sr, self.settings["sensitivity"])

    def feed(self, mono):
        keep = np.asarray(mono, np.float32)[-CLIP_SECONDS * self.sr:].copy()     # (one huge block: only its last 20 s)
        self.recent.append(keep); self.recent_n += len(keep)
        while self.recent and self.recent_n - len(self.recent[0]) >= CLIP_SECONDS * self.sr:
            self.recent_n -= len(self.recent.popleft())
        for fr in self.an.feed(mono):
            self.packer.add(fr)
            for k in EVENTS:
                if getattr(fr, k) > 0: self.counts[k] += 1
            if fr.beat: self.counts["beat"] += 1
            self.bpm = fr.bpm
            self.levels = {"volume": fr.volume, "bass": fr.bass, "mid": fr.mid, "high": fr.high, "swell": fr.swell, "hue": fr.hue}
            self.silent = fr.silent
            self.hops += 1
            if self.hops % 2 == 0:                 # every other hop: about 47 packets a second
                if self.show: self.packer.driving = self.show.driving()
                p = self.packer.pack()
                if p: self.sender.push(p)

    def save_clip(self, folder=None):
        """Writes the last 20 seconds it heard to a WAV file (for tuning the detector on real music). Returns the path."""
        if not self.recent: return None
        x = np.concatenate(list(self.recent))
        if folder is None:
            home = os.path.expanduser("~")
            folder = next((p for p in (os.path.join(home, "Downloads"), os.path.join(home, "Desktop"), os.path.join(home, "Documents")) if os.path.isdir(p)), home)
        path = os.path.join(folder, time.strftime("BTL-Music-clip-%Y%m%d-%H%M%S.wav"))
        with wave.open(path, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(self.sr)
            w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())
        return path

    def state(self):
        return {"version": __version__, "latest": self.latest, "update": newer(self.latest), "checked": self.checked, "download": DOWNLOAD_URL,
                "can_update": bool(updater.exe_path()), "updating": self.updating, "update_error": self.update_error, "just_updated": self.just_updated,
                "status": self.status, "error": self.error or self.sender.error, "device": self.device,
                "silent": self.silent, "counts": self.counts, "levels": self.levels, "sent": self.sender.sent, "bpm": round(self.bpm, 1),
                "networks": local_addresses() if self.sender.targets is None else self.sender.targets,
                "settings": self.settings, "autostart": autostart_get(),
                "show": dict(self.show.state(), found=self.found, modes=lightlib.mode_groups()) if self.show else None,
                "pad": dict(self.pad.state(), numpad=self.numpad.state() if self.numpad else {"mode": False, "available": False, "error": ""})}


# ---------- where the sound comes from ----------
def capture_loop(core):
    """What this computer is playing, via the default speaker's loopback. Follows you when you switch speakers."""
    import soundcard as sc
    while not core.quit:
        try:
            spk = sc.default_speaker()
            mic = sc.get_microphone(id=str(spk.id), include_loopback=True)
            core.device = spk.name; core.status = "listening"; core.error = ""
            core.set_rate(48000)
            checked = time.monotonic()
            with mic.recorder(samplerate=48000, channels=2, blocksize=1024) as rec:
                while not core.quit:
                    data = rec.record(numframes=1024)
                    core.feed(np.asarray(data, np.float32).mean(axis=1))
                    if time.monotonic() - checked > 2:
                        checked = time.monotonic()
                        if str(sc.default_speaker().id) != str(spk.id): break      # you switched speakers: follow
        except Exception as e:
            core.status = "can't hear the computer's sound"; core.error = f"{type(e).__name__}: {e}"
            time.sleep(1.5)


def demo_loop(core, seconds=None):
    """No sound card needed: plays a made-up drum track into the detector in real time, to test the link to the pad."""
    from . import synth
    x, _ = synth.drum_track(seconds=16)
    core.device = "demo track (not your speakers)"; core.status = "listening"; core.set_rate(synth.SR)
    i, t0, n = 0, time.monotonic(), 0
    while not core.quit and (seconds is None or time.monotonic() - t0 < seconds):
        core.feed(x[i:i + 1024].astype(np.float32)); i = (i + 1024) % (len(x) - 1024); n += 1024
        ahead = n / synth.SR - (time.monotonic() - t0)
        if ahead > 0: time.sleep(ahead)


# ---------- the control page ----------
def make_handler(core):
    class H(BaseHTTPRequestHandler):
        def log_message(self, *a): pass

        def _send(self, code, body, ctype="application/json"):
            b = body if isinstance(body, bytes) else body.encode()
            self.send_response(code); self.send_header("Content-Type", ctype); self.send_header("Content-Length", str(len(b)))
            self.send_header("Cache-Control", "no-store"); self.end_headers(); self.wfile.write(b)

        def _local(self):                      # only this computer's own browser may change things
            return self.client_address[0] in ("127.0.0.1", "::1") and self.headers.get("Host", "").split(":")[0] in ("127.0.0.1", "localhost")

        def do_GET(self):
            if self.path == "/": return self._send(200, PAGE, "text/html; charset=utf-8")
            if self.path == "/state": return self._send(200, json.dumps(core.state()))
            if self.path == "/pad/names": return self._send(200, json.dumps(core.pad.fetch_names()))
            self._send(404, "{}")

        def do_POST(self):
            if not self._local(): return self._send(403, "{}")
            try: body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0)) or 0) or b"{}")
            except Exception: return self._send(400, "{}")
            if self.path == "/set":
                if core.show and (body.get("lights_on") or "light_mode" in body or "light_dials" in body): core.show.touch()   # (you chose to play: it takes the lights)
                merged = dict(core.settings); merged.update({k: v for k, v in body.items() if k in DEFAULTS})
                core.settings = clean_settings(merged); core.apply_settings(); save_settings(core.settings)
                if "autostart" in body: autostart_set(bool(body["autostart"]))
                return self._send(200, json.dumps(core.state()))
            if self.path.startswith("/pad/"):          # the on-screen macropad
                try:
                    if self.path == "/pad/press": ok = core.pad.press(key_id=int(body["id"]), hold=bool(body.get("hold")))
                    elif self.path == "/pad/push": ok = core.pad.push(int(body["id"]))
                    elif self.path == "/pad/turn": ok = core.pad.turn(int(body["id"]), int(body["n"]))
                    elif self.path == "/pad/aim": core.pad.set_aim(int(body["i"])); ok = True
                    elif self.path == "/pad/save": core.change(pad=body.get("pad")); ok = True
                    elif self.path == "/pad/mode":
                        if core.numpad: core.numpad.set_mode(bool(body.get("on")))
                        ok = bool(core.numpad)
                    else: return self._send(404, "{}")
                except Exception: return self._send(400, "{}")
                return self._send(200, json.dumps({"ok": bool(ok)}))
            if self.path == "/turn":                   # the mouse wheel on the page: {d: which dial, n: clicks}
                try: which, n = int(body.get("d", 0)) & 1, max(-60, min(60, int(body.get("n", 0))))
                except Exception: return self._send(400, "{}")
                core.toy_turn(which, n)
                return self._send(200, "{}")
            if self.path == "/reverse":                # the lights' own (normal) effects: run them the other way, or back
                want = bool(body.get("on"))
                def go():
                    for d in core.settings["lights"]:
                        if d.get("use"): lightlib.Show._quiet_post(d["addr"], {"seg": {"rev": want}})
                threading.Thread(target=go, daemon=True).start()
                return self._send(200, "{}")
            if self.path == "/dial":                   # one slider of the light show: {mode, which, value}
                if core.show: core.show.touch()
                d = {k: list(v) for k, v in core.settings["light_dials"].items()}
                try: d[str(int(body["mode"]))][max(0, min(2, int(body["which"])))] = int(body["value"])
                except Exception: return self._send(400, "{}")
                core.settings = clean_settings(dict(core.settings, light_dials=d)); core.apply_settings(); save_settings(core.settings)
                return self._send(200, "{}")
            if self.path == "/update":
                threading.Thread(target=core.install_update, daemon=True).start()
                return self._send(200, "{}")
            if self.path == "/check":
                core.checked = False; core.latest = ""; core.check_now = True      # (forget the old answer: a failed check must not look like "up to date")
                return self._send(200, "{}")
            if self.path == "/find":
                core.found = -1
                threading.Thread(target=core.find_lights, daemon=True).start()
                return self._send(200, "{}")
            if self.path == "/light":                  # add one by its address
                a = lightlib.clean_addr(body.get("addr"))
                if not a: return self._send(200, json.dumps({"error": "That isn't an address on your network. It looks like 192.168.1.50."}))
                p = lightlib.probe(a, 1.5)
                if not p: return self._send(200, json.dumps({"error": "No WLED light answered at " + a + "."}))
                merged = dict(core.settings)
                merged["lights"] = [d for d in core.settings["lights"] if d["addr"] != a] + [{"addr": a, "name": p["name"], "use": True}]
                core.settings = clean_settings(merged); core.apply_settings(); save_settings(core.settings)
                return self._send(200, json.dumps({"ok": True}))
            if self.path == "/clip":
                try: path = core.save_clip()
                except Exception as e: return self._send(200, json.dumps({"error": f"{type(e).__name__}: {e}"}))
                return self._send(200, json.dumps({"path": path} if path else {"error": "Nothing heard yet."}))
            if self.path == "/quit":
                self._send(200, "{}"); core.exit_soon(0.3); return
            self._send(404, "{}")
    return H


def already_running():
    try:
        s = socket.create_connection(("127.0.0.1", UI_PORT), timeout=0.4); s.close(); return True
    except Exception:
        return False


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    background = "--background" in argv
    url = f"http://127.0.0.1:{UI_PORT}/"
    updated = "--updated" in argv                # started by the previous version, which is quitting: wait for it to go
    if updated:
        for _ in range(60):
            if not already_running(): break
            time.sleep(0.25)
    if already_running():                      # opening it again just shows the page of the one that's running
        webbrowser.open(url); return 0
    threading.Thread(target=updater.remove_leftovers, daemon=True).start()
    targets = [a.split("=", 1)[1] for a in argv if a.startswith("--target=")] or None
    sender = Sender(targets); sender.start()
    show = lightlib.Show(); show.start()
    core = Core(sender, load_settings(), show)
    core.args = list(argv); core.just_updated = updated
    core.numpad = padlib.NumPad(core.numpad_key, lambda on: None); core.numpad.start()
    srv = ThreadingHTTPServer(("127.0.0.1", UI_PORT), make_handler(core))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    threading.Thread(target=update_loop, args=(core,), daemon=True).start()
    # In the tray, by the clock: click to open the page, right-click to quit (it runs with no window of its own)
    core.tray = traylib.start(lambda: webbrowser.open(url), lambda: core.exit_soon(0.2))
    if not background: webbrowser.open(url)
    if "--demo" in argv: demo_loop(core)
    else: capture_loop(core)
    return 0
