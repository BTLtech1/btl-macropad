"""An on-screen macropad: keys and dials you lay out yourself, that run WLED lights directly.

It is also a way to try a pad before building one: the layout is in millimetres, so what you arrange and use
here is what the page exports as a drawing for the case.

The layout (saved with the settings):
    {"keys":  [{"id", "x", "y", "label", "act": {"t", ...}, "num"}],     x, y = the centre, in mm
     "dials": [{"id", "x", "y", "role"}]}
"num" ties a key to a key of the keyboard's number pad ("0"-"9", ".", "*", "/"), used while pad mode is on.

Actions ("t"): none, preset (n), toggle, on, off, bri (n = percent), fx (n), fxnext, fxprev, pal (n), palnext,
color (c = "#rrggbb"), toy (n = a toy mode, played by this app), toystop, aim (next light), aimlight (n = light
number, 0 = all), mirror, json (b = a WLED command).
Dial roles: bri, speed, fx, pal, toy (the toy's dial), toy2 (its second dial).
"""
import json, queue, threading, time

from . import lights as lightlib

PITCH = 19.05                      # mm between key centres on a normal keyboard
KEY_MM, CUTOUT_MM, DIAL_MM, DIAL_HOLE_MM = 17.0, 14.0, 20.0, 7.0
MAX_KEYS, MAX_DIALS = 24, 4        # on screen; a real pad has fewer (see PINS)
PINS = 15                          # an ESP32 DevKit has 15 safe pins: a key takes 1, a dial 3 (two for turning, one for its push)
REAL_DIALS = 2                     # the pad firmware reads two dials
NUMS = ("", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "*", "/")
# The same actions as the real pad's keys (BTL_Macropad/config.h), plus a few of this app's own
ACTS = ("none", "preset", "save", "cycle", "all", "allon", "alloff", "light", "toggle", "on", "off", "bri", "color",
        "fx", "fxnext", "fxprev", "pal", "palnext", "toy", "toynext", "toystop", "sleep", "pause",
        "aim", "aimlight", "mirror", "url", "json")
ROLES = ("bri", "speed", "fx", "pal", "toy", "toy2", "ix", "c1", "c2", "c3")
# Effect-setting dials turn one of the WLED effect's other sliders, like the pad's roles of the same
# name. Change per click (c3 only goes 0-31; 16 on c1 = half a PS Hourglass colour mode).
SLIDER_STEP = {"ix": 8, "c1": 16, "c2": 8, "c3": 2}
BRI_MIN = 5                        # the dial bottoms out here: it dims, it never switches the light off


def default_layout():
    """A 3 x 3 of keys laid out like the number pad's 7 8 9 / 4 5 6 / 1 2 3, presets 1-9, and two dials above."""
    keys = []
    for row, nums in enumerate(("789", "456", "123")):
        for col, num in enumerate(nums):
            n = row * 3 + col + 1
            keys.append({"id": n, "x": round(col * PITCH, 2), "y": round(26 + row * PITCH, 2), "label": "", "act": {"t": "preset", "n": n}, "hold": {"t": "none"}, "num": num})
    return {"keys": keys, "dials": [{"id": 101, "x": 0.0, "y": 0.0, "role": "bri"}, {"id": 102, "x": round(2 * PITCH, 2), "y": 0.0, "role": "fx"}]}


def clean_act(a):
    if not isinstance(a, dict) or a.get("t") not in ACTS: return {"t": "none"}
    t, out = a["t"], {"t": a["t"]}
    def num(lo, hi, dflt):
        try: return max(lo, min(hi, int(a.get("n", dflt))))
        except Exception: return dflt
    if t in ("preset", "save"): out["n"] = num(1, 250, 1)
    elif t == "cycle": out["l"] = ",".join(str(x) for x in [int(v) for v in str(a.get("l", "")).replace(" ", ",").split(",") if v.isdigit()][:20] if 1 <= x <= 250) or "1,2"
    elif t == "light": out["n"] = num(1, lightlib.MAX_LIGHTS, 1)
    elif t == "sleep": out["n"] = num(1, 255, 30)
    elif t == "url":
        u = str(a.get("u", "")).strip()[:300]
        out["u"] = u if u.lower().startswith(("http://", "https://")) else ""
        out["m"] = "POST" if str(a.get("m", "")).upper() == "POST" else "GET"
        out["b"] = str(a.get("b", ""))[:300]
    elif t == "bri": out["n"] = num(1, 100, 50)
    elif t in ("fx", "pal"): out["n"] = num(0, 255, 0)
    elif t == "toy": out["n"] = num(0, 99, lightlib.MODE_MUSIC) if num(0, 99, -1) in lightlib.MODES else lightlib.MODE_MUSIC
    elif t == "aimlight": out["n"] = num(0, lightlib.MAX_LIGHTS, 0)
    elif t == "color":
        c = str(a.get("c", "#ffffff")).lower()
        out["c"] = c if len(c) == 7 and c[0] == "#" and all(ch in "0123456789abcdef" for ch in c[1:]) else "#ffffff"
    elif t == "json":
        b = str(a.get("b", ""))[:300]
        try: ok = isinstance(json.loads(b), dict)
        except Exception: ok = False
        out["b"] = b if ok else "{}"
    return out


def clean_layout(p):
    """Whatever was saved (or sent by the page), made safe: known actions, sane numbers, positions on the board."""
    if not isinstance(p, dict) or not isinstance(p.get("keys"), list) or not isinstance(p.get("dials"), list): return default_layout()
    def pos(d, k):
        try: return round(max(-300.0, min(300.0, float(d.get(k, 0)))), 2)
        except Exception: return 0.0
    used, out = set(), {"keys": [], "dials": []}
    def ident(d, base):
        try: i = int(d.get("id", 0))
        except Exception: i = 0
        if i <= 0 or i in used: i = next(n for n in range(base, base + 1000) if n not in used)
        used.add(i); return i
    for d in p["keys"][:MAX_KEYS]:
        if not isinstance(d, dict): continue
        num = str(d.get("num", ""))
        out["keys"].append({"id": ident(d, 1), "x": pos(d, "x"), "y": pos(d, "y"), "label": str(d.get("label", ""))[:14],
                            "act": clean_act(d.get("act")), "hold": clean_act(d.get("hold")), "num": num if num in NUMS else ""})
    for d in p["dials"][:MAX_DIALS]:
        if not isinstance(d, dict): continue
        out["dials"].append({"id": ident(d, 101), "x": pos(d, "x"), "y": pos(d, "y"), "role": d.get("role") if d.get("role") in ROLES else "bri"})
    return out


def preset_info(k, v):
    """One WLED preset, briefly: its name, whether loading it switches the light off, and whether it's a playlist."""
    return {"name": str(v.get("n") or ("Preset " + k))[:40], "off": v.get("on") is False, "playlist": isinstance(v.get("playlist"), dict)}


def pins_needed(layout):
    return len(layout["keys"]) + 3 * len(layout["dials"])


def wled_body(act):
    """The WLED command for an action, or None for the ones that aren't a plain command."""
    t = act.get("t")
    if t == "preset": return {"ps": act["n"]}
    if t == "toggle": return {"on": "t"}
    if t == "on": return {"on": True}
    if t == "off": return {"on": False}
    if t == "bri": return {"on": True, "bri": max(BRI_MIN, round(act["n"] * 2.55))}
    if t == "fx": return {"seg": {"fx": act["n"]}}
    if t == "fxnext": return {"seg": {"fx": "~"}}
    if t == "fxprev": return {"seg": {"fx": "~-"}}
    if t == "pal": return {"seg": {"pal": act["n"]}}
    if t == "palnext": return {"seg": {"pal": "~"}}
    if t == "color":
        c = act["c"]
        return {"on": True, "seg": {"fx": 0, "col": [[int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]]}}
    if t == "save": return {"psave": act["n"]}
    if t == "sleep": return {"on": True, "nl": {"on": True, "dur": act["n"], "mode": 1, "tbri": 0}}
    if t == "json": return json.loads(act["b"])
    return None


def step_bri(bri, clicks):
    """One dial click: 8 steps of 255, finer near the bottom, never below BRI_MIN."""
    for _ in range(abs(clicks)):
        bri += (1 if clicks > 0 else -1) * (2 if bri <= 32 else 8)
    return max(BRI_MIN, min(255, bri))


class Pad:
    """Runs the on-screen pad's presses and turns. Everything that talks to a light happens on one worker thread."""

    def __init__(self, core, post=None, get=None):
        self.core = core
        self.aim = -1                                  # -1 = every ticked light, else an index into the saved lights
        self.post = post or (lambda addr, body: lightlib.http_json(addr, "/json/state", body, timeout=1.5))
        self.get = get or (lambda addr, path: lightlib.http_json(addr, path, timeout=1.5))
        self.q = queue.Queue()
        self.turns = {}                                # dial role -> clicks not yet sent
        self.bri = {}                                  # addr -> (brightness, when it was read)
        self.last = ""                                 # what the last press did, for the page
        self.error = ""
        self.names = None; self.names_at = 0
        self.cycles = {}                               # key id -> where its preset cycle is
        self.paused = False
        self.lock = threading.Lock()
        threading.Thread(target=self._work, daemon=True).start()

    # --- which lights ---
    def lights(self):
        return [d for d in self.core.settings["lights"] if d.get("use")]

    def targets(self):
        ls = self.core.settings["lights"]
        if 0 <= self.aim < len(ls): return [ls[self.aim]["addr"]]
        return [d["addr"] for d in self.lights()]

    def set_aim(self, i):
        ls = self.core.settings["lights"]
        self.aim = i if 0 <= i < len(ls) else -1
        self.bri.clear()
        self.q.put(("wink", self.targets()))

    # --- input ---
    def layout(self): return self.core.settings["pad"]

    def press(self, key_id=None, num=None, hold=False):
        """A key, by its id (a click on the page) or by its number-pad key; hold = it was held down (its hold
        action, if it has one). True if there is such a key."""
        for k in self.layout()["keys"]:
            if (key_id is not None and k["id"] == key_id) or (num is not None and num != "" and k["num"] == num):
                act = k.get("hold") if hold and k.get("hold", {}).get("t", "none") != "none" else k["act"]
                self.run(act, k["id"]); return True
        return False

    def push(self, dial_id):
        """A dial pushed in, like the real pad's: the toy dial steps to the next mode, its second dial clicks
        (Matrix: tail length; LED finder: red or white); brightness switches the lights on and off."""
        for d in self.layout()["dials"]:
            if d["id"] != dial_id: continue
            r = d["role"]
            if r == "toy": self.run({"t": "toynext"})
            elif r == "toy2":
                if self.core.show: self.core.show.touch(); self.core.show.click2()
            elif r == "bri": self.run({"t": "toggle"})
            elif r in ("fx", "pal"): self.run({"t": r + "next"} if r == "pal" else {"t": "fxnext"})
            return True
        return False

    def turn(self, dial_id, clicks):
        for d in self.layout()["dials"]:
            if d["id"] == dial_id: self.turn_role(d["role"], clicks); return True
        return False

    def turn_role(self, role, clicks):
        clicks = max(-30, min(30, int(clicks)))
        if not clicks: return
        if role in ("toy", "toy2"):
            self.core.toy_turn(1 if role == "toy2" else 0, clicks)
            return
        with self.lock: self.turns[role] = self.turns.get(role, 0) + clicks
        self.q.put(("turns", None))

    def run(self, act, key_id=None):
        t = act.get("t")
        self.last = t or ""
        if t == "toynext":
            order = [m for _, ms in lightlib.mode_groups() for m, _ in ms]
            cur = self.core.settings["light_mode"]
            nxt = order[(order.index(cur) + 1) % len(order)] if cur in order else order[0]
            if self.core.show: self.core.show.touch()
            self.core.change(light_mode=nxt, lights_on=True); return
        if t == "cycle":
            l = [int(x) for x in act.get("l", "1").split(",") if x]
            i = self.cycles.get(key_id, -1) + 1
            self.cycles[key_id] = i % len(l)
            act = {"t": "preset", "n": l[i % len(l)]}; t = "preset"
        if t in ("all", "allon", "alloff"): self.q.put(("all", t)); return
        if t == "light": self.q.put(("light", act["n"] - 1)); return
        if t == "pause": self.paused = not self.paused; self.q.put(("post", (self.targets(), {"seg": {"frz": self.paused}}))); return
        if t == "sleep": self.q.put(("sleep_toggle", act["n"])); return
        if t == "url":
            if act.get("u"): self.q.put(("url", act))
            return
        if t == "toy":
            if self.core.show: self.core.show.touch()
            self.core.change(light_mode=act["n"], lights_on=True)
        elif t == "toystop": self.core.change(lights_on=False)
        elif t == "aim":
            n = len(self.core.settings["lights"])
            self.set_aim(-1 if n < 2 or self.aim + 1 >= n else self.aim + 1)
        elif t == "aimlight": self.set_aim(act["n"] - 1)
        elif t == "mirror": self.q.put(("mirror", None))
        else:
            body = wled_body(act)
            if body is None: return
            # The app's own light show is playing on these lights? Then it steps aside, the way the real pad's
            # toy does when a key changes the lights, and "live": false lets WLED show the change at once
            # instead of after its realtime timeout.
            if self.release_show():
                body = dict(body, live=False)
                self.q.put(("sleep", 0.1))          # (let the show's last frame go by first, or it would take the light back)
            self.q.put(("post", (self.targets(), body)))

    def release_show(self):
        """Stops the app's light show if it's playing on any light this press goes to. True if it was."""
        show = self.core.show
        if not show or not self.core.settings.get("lights_on"): return False
        mine = {a.split(":")[0] for a in self.targets()}
        if not (set(show.driving()) & mine): return False
        self.core.change(lights_on=False)
        return True

    # --- the worker ---
    def _send(self, addrs, body):
        bad = []
        for a in addrs:
            try: self.post(a, body)
            except Exception: bad.append(a)
        self.error = ("Couldn't reach " + ", ".join(bad)) if bad else ""
        if "bri" in body or "ps" in body or "on" in body: self.bri.clear()

    def _bri(self, addr):
        b = self.bri.get(addr)
        if b and time.monotonic() - b[1] < 5: return b[0]
        st = self.get(addr, "/json/state")
        return int(st.get("bri", 128))

    def _turns(self):
        with self.lock: turns, self.turns = self.turns, {}
        addrs = self.targets()
        for role, n in turns.items():
            if role == "bri":
                for a in addrs:
                    try:
                        b = step_bri(self._bri(a), n)
                        self.post(a, {"bri": b}); self.bri[a] = (b, time.monotonic()); self.error = ""
                    except Exception: self.error = "Couldn't reach " + a
            elif role == "speed": self._send(addrs, {"seg": {"sx": "~" + str(max(-250, min(250, n * 10)))}})
            elif role in SLIDER_STEP:
                d = max(-255, min(255, n * SLIDER_STEP[role]))
                self._send(addrs, {"seg": {role: ("" if role == "ix" else "w") + "~" + str(d)}})
            else:
                for _ in range(min(abs(n), 6)): self._send(addrs, {"seg": {role: "~" if n > 0 else "~-"}})

    def _wink(self, addrs):
        """The picked light(s) dip and come back, so the room shows what the pad is aimed at."""
        dipped = []
        for a in addrs:
            try:
                st = self.get(a, "/json/state")
                if not st.get("on"): continue
                b = int(st.get("bri", 128))
                self.post(a, {"bri": max(1, b // 6), "tt": 0}); dipped.append((a, b))
            except Exception: pass
        if dipped: time.sleep(0.26)
        for a, b in dipped:
            try: self.post(a, {"bri": b, "tt": 2})
            except Exception: pass

    def _states(self, addrs):
        out = {}
        for a in addrs:
            try: out[a] = self.get(a, "/json/state")
            except Exception: pass
        return out

    def _all(self, how):
        """Every light in the list (ticked or not): on, off, or "all": if any is on, all off, else all on."""
        addrs = [d["addr"] for d in self.core.settings["lights"]]
        if how == "all": on = not any(st.get("on") for st in self._states(addrs).values())
        else: on = how == "allon"
        self._send(addrs, {"on": on, "live": False} if not on else {"on": True})

    def _light(self, i):
        ls = self.core.settings["lights"]
        if 0 <= i < len(ls): self._send([ls[i]["addr"]], {"on": "t"})
        else: self.error = "There's no light " + str(i + 1) + " in the list"

    def _sleep(self, minutes):
        """Sleep timer: the lights fade out over `minutes` and switch off (WLED's nightlight). Again: cancelled."""
        addrs = self.targets()
        if any((st.get("nl") or {}).get("on") for st in self._states(addrs).values()): self._send(addrs, {"nl": {"on": False}})
        else: self._send(addrs, wled_body({"t": "sleep", "n": minutes}))

    def _url(self, act):
        import urllib.request
        try:
            data = act.get("b", "").encode() if act["m"] == "POST" else None
            req = urllib.request.Request(act["u"], data, {"Content-Type": "application/json"} if data else {}, method=act["m"])
            urllib.request.build_opener(urllib.request.ProxyHandler({})).open(req, timeout=4).read(2000)
            self.error = ""
        except Exception as e: self.error = f"The web address didn't answer ({type(e).__name__})"

    def _mirror(self):
        """Every other ticked light takes on the first one's look and follows it from then on (WLED sync)."""
        ls = [d["addr"] for d in self.lights()]
        if len(ls) < 2: self.error = "Mirror needs at least two ticked lights"; return
        try:
            st = self.get(ls[0], "/json/state"); seg = (st.get("seg") or [{}])[0]
            body = {"on": st.get("on", True), "bri": st.get("bri", 128), "udpn": {"recv": True},
                    "seg": {k: seg[k] for k in ("fx", "pal", "sx", "ix", "col") if k in seg}}
            self._send(ls[1:], body)
            self.post(ls[0], {"udpn": {"send": True}})
        except Exception: self.error = "Couldn't reach " + ls[0]

    def _work(self):
        while True:
            what, arg = self.q.get()
            try:
                if what == "post": self._send(*arg)
                elif what == "turns": self._turns()
                elif what == "wink": self._wink(arg)
                elif what == "mirror": self._mirror()
                elif what == "all": self._all(arg)
                elif what == "light": self._light(arg)
                elif what == "sleep_toggle": self._sleep(arg)
                elif what == "url": self._url(arg)
                elif what == "sleep": time.sleep(arg)
            except Exception as e:
                self.error = f"{type(e).__name__}: {e}"
            self.q.task_done()

    # --- names for the page's drop-downs ---
    def fetch_names(self):
        if self.names and time.monotonic() - self.names_at < 60: return self.names
        ls = self.lights() or self.core.settings["lights"]
        out = {"fx": [], "pal": [], "presets": {}, "lights": []}
        if ls:
            a = ls[0]["addr"]
            try:
                out["fx"] = [str(x)[:40] for x in self.get(a, "/json/eff")][:256]
                out["pal"] = [str(x)[:40] for x in self.get(a, "/json/pal")][:256]
            except Exception: pass
            # Each WLED light keeps its own numbered presets, so the same number can be a different look (or "off")
            # on each one. Read every light's list, so the page can show what a number does on each.
            for i, d in enumerate(ls[:lightlib.MAX_LIGHTS]):
                try: pre = self.get(d["addr"], "/presets.json")
                except Exception: out["lights"].append({"addr": d["addr"], "name": d.get("name", d["addr"]), "ok": False, "presets": {}}); continue
                mine = {k: preset_info(k, v) for k, v in pre.items() if k.isdigit() and int(k) > 0 and isinstance(v, dict) and v}
                out["lights"].append({"addr": d["addr"], "name": d.get("name", d["addr"]), "ok": True, "presets": mine})
                if i == 0: out["presets"] = {k: v["name"] for k, v in mine.items()}
            if any(l["ok"] for l in out["lights"]): self.names, self.names_at = out, time.monotonic()
        return out

    def state(self):
        lay = self.layout()
        return {"layout": lay, "aim": self.aim, "last": self.last, "error": self.error, "pins": pins_needed(lay), "pins_max": PINS,
                "real_dials": REAL_DIALS, "mm": {"pitch": PITCH, "key": KEY_MM, "cutout": CUTOUT_MM, "dial": DIAL_MM, "hole": DIAL_HOLE_MM},
                "nums": NUMS, "roles": ROLES, "acts": ACTS, "max_keys": MAX_KEYS, "max_dials": MAX_DIALS}


# ---------- the keyboard's number pad (Windows) ----------
VK = {0x60 + i: str(i) for i in range(10)}
VK.update({0x6A: "*", 0x6B: "+", 0x6D: "-", 0x6E: ".", 0x6F: "/"})
TOGGLE_VK, TOGGLE_MODS = 0x6A, 0x0001 | 0x0002         # Ctrl + Alt + number-pad *  switches pad mode


class NumPad(threading.Thread):
    """While pad mode is on, the number pad's keys belong to the pad (so they no longer type numbers anywhere):
    0-9 . * / press the keys tied to them, + and - turn the first dial. Ctrl+Alt+numpad * switches it on and off.
    NumLock has to be on, or Windows reports those keys as arrows and Home/End instead."""

    def __init__(self, on_key, on_toggle):
        super().__init__(daemon=True)
        self.on_key, self.on_toggle = on_key, on_toggle
        self.mode = False
        self.want = False
        self.error = ""
        self.available = False
        self.tid = 0

    def set_mode(self, on):
        self.want = bool(on)
        if self.tid:
            import ctypes
            ctypes.windll.user32.PostThreadMessageW(self.tid, 0x8001, 0, 0)        # WM_APP + 1: look at self.want

    def run(self):
        try:
            import ctypes
            from ctypes import wintypes
            user32, kernel32 = ctypes.windll.user32, ctypes.windll.kernel32
        except Exception:
            self.error = "The number pad can only be used on Windows."; return
        self.tid = kernel32.GetCurrentThreadId()
        msg = wintypes.MSG()
        user32.PeekMessageW(ctypes.byref(msg), None, 0, 0, 0)                      # makes this thread's message queue
        if user32.RegisterHotKey(None, 1, TOGGLE_MODS | 0x4000, TOGGLE_VK): self.available = True
        else: self.error = "Ctrl+Alt+numpad * is taken by another program, so use the button to switch."; self.available = True
        ids = {}
        def apply():
            if self.want and not self.mode:
                failed = []
                for i, (vk, name) in enumerate(VK.items()):
                    rep = 0 if name in "+-" else 0x4000                            # + and - repeat while held; the rest fire once
                    if user32.RegisterHotKey(None, 100 + i, rep, vk): ids[100 + i] = name
                    else: failed.append(name)
                self.mode = True
                self.error = ("Another program has these number-pad keys: " + " ".join(failed)) if failed else ""
            elif not self.want and self.mode:
                for i in list(ids): user32.UnregisterHotKey(None, i); ids.pop(i)
                self.mode = False; self.error = ""
        apply()
        while user32.GetMessageW(ctypes.byref(msg), None, 0, 0) > 0:
            if msg.message == 0x8001: apply()
            elif msg.message == 0x0312:                                            # WM_HOTKEY
                if msg.wParam == 1:
                    self.want = not self.mode; apply()
                    try: self.on_toggle(self.mode)
                    except Exception: pass
                elif msg.wParam in ids:
                    try: self.on_key(ids[msg.wParam])
                    except Exception: pass

    def state(self):
        return {"mode": self.mode, "available": self.available, "error": self.error}
