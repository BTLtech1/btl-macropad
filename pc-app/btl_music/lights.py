"""Plays straight onto WLED lights, with no pad involved.

The pictures come from the pad's own toy engine (BTL_Macropad/toy_logic.h, built into btl_toy.dll by
native/build.py), fed with the very same messages the pad would get. Each frame goes to the light over WLED's
realtime UDP port (DNRGB, protocol 4), the way the pad sends it.

While nothing is playing, the Music mode lets go of the lights, so they go back to whatever they were doing;
they're taken over again when the sound comes back.
"""
import ctypes, ipaddress, json, os, socket, threading, time, urllib.request
from collections import deque
from concurrent.futures import ThreadPoolExecutor

WLED_UDP = 21324
DNRGB_MAX = 489
RT_TIMEOUT_S = 2                    # the light goes back to normal this long after the last frame
MODE_MUSIC = 19
# the modes that play by themselves (numbers are the pad's toy::Mode)
MUSIC_MODES = (19, 20)             # these follow the sound; the rest play by themselves
MODES = {19: "Music (follows what's playing)", 20: "Music bars (level bars, bass to treble)", 15: "Beams", 16: "Fusion", 21: "Matrix (green code rain)", 14: "Pac-Man", 10: "Swarm (fireflies)", 9: "Rain", 11: "Rain vs Fire",
         # the ones you play: the mouse wheel on the app's page is the pad's toy dial (see the page's "Play with your mouse")
         0: "Ball (flick it)", 1: "Follow", 2: "Paint", 4: "Fireworks (flick to launch)", 5: "Swing (pump it)", 6: "Spring (stretch and let go)",
         7: "Bounce (throw it up, slam it down)", 8: "Campfire (stoke it)", 12: "Draw & erase", 13: "Laser pointer (one red dot)",
         17: "Pinball (a paddle on each dial)", 18: "Pong (swing out to hit it back, push into your wall twice for ice)", 22: "LED finder (shows an LED's number, for setting up)", 23: "Colour drop (turn to match colours and pop them)"}
MODE_FINDER = 22
SELF_RUNNING = (15, 16, 14, 10, 9, 11, 21)   # no input needed (the wheel still does something in most of them)
def mode_groups():
    """For the page: [[group name, [[mode, name], ...]], ...]"""
    name = lambda ms: sorted(([m, MODES[m]] for m in ms), key=lambda x: x[1])
    return [["Follows the music", [[m, MODES[m]] for m in MUSIC_MODES]], ["Runs on its own", name(SELF_RUNNING)],
            ["You play these (mouse wheel, below)", name(m for m in MODES if m not in MUSIC_MODES and m not in SELF_RUNNING)]]
# The pad's two dials, as sliders. Per mode: (which dial, label, fewest clicks, most clicks, what the ends mean,
# and for a slider that counts things, the count at 0 clicks). A value is clicks away from how the mode starts
# out; the ranges stop where the toy's own limits are, so a slider can never get out of step with it.
DIALS = {
    19: [(0, "Size of the hits", -10, 8, ("Small", "Big"), None), (1, "Glow between the hits", -10, 10, ("None", "Bright"), None)],
    20: [(0, "How tall the bars reach", -10, 8, ("Short", "Tall"), None), (1, "How many bars", -4, 2, ("2", "8"), 6)],
    15: [(0, "Speed", -23, 9, ("A crawl", "Fast"), None), (1, "How many beams", -5, 14, ("1", "20"), 6)],
    16: [(1, "Speed", -11, 7, ("Slow", "Fast"), None)],
    21: [(0, "Speed", -13, 9, ("Slow", "Fast"), None), (1, "More or fewer drops", -8, 12, ("Fewer", "More"), None), (2, "Tail length", -8, 10, ("Short", "Long"), None)],
    22: [(2, "Light colour", 0, 1, ("White", "Red"), None)],
}


def clean_dials(d):
    """{mode: [toy dial clicks, second dial clicks, third control clicks]} with every value inside its slider's range."""
    out = {}
    for mode, defs in DIALS.items():
        v = [0, 0, 0]
        got = (d or {}).get(str(mode), (d or {}).get(mode)) if isinstance(d, dict) else None
        for which, _, lo, hi, _, _ in defs:
            try: v[which] = max(lo, min(hi, int(got[which])))
            except Exception: pass
        out[str(mode)] = v
    return out


QUIET_AFTER = 6.0                   # seconds of silence before Music lets go of the lights
MAX_LIGHTS = 8

_http = urllib.request.build_opener(urllib.request.ProxyHandler({}))      # lights are on the local network: never via a proxy


# ---------- the engine ----------
def engine_path():
    return os.path.join(os.path.dirname(os.path.abspath(__file__)), "btl_toy.dll" if os.name == "nt" else "btl_toy.so")


_lib = None
engine_error = ""


def engine():
    """The toy library, or None (engine_error says why)."""
    global _lib, engine_error
    if _lib is not None: return _lib
    try:
        lib = ctypes.CDLL(engine_path())
        lib.btl_new.restype = ctypes.c_void_p; lib.btl_new.argtypes = [ctypes.c_int, ctypes.c_uint]
        lib.btl_free.argtypes = [ctypes.c_void_p]
        lib.btl_mode.argtypes = [ctypes.c_void_p, ctypes.c_int]
        lib.btl_dial.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
        lib.btl_music.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]; lib.btl_music.restype = ctypes.c_int
        lib.btl_frame.argtypes = [ctypes.c_void_p, ctypes.c_float, ctypes.c_char_p]
        lib.btl_walls.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int), ctypes.c_int, ctypes.c_int]
        lib.btl_finder.argtypes = [ctypes.c_void_p]; lib.btl_finder.restype = ctypes.c_int
        lib.btl_click2.argtypes = [ctypes.c_void_p]
        if lib.btl_api() != 2: raise OSError("wrong engine version")
        _lib = lib; engine_error = ""
    except Exception as e:
        engine_error = f"The light engine didn't load ({type(e).__name__}: {e})"
        return None
    return _lib


class Toy:
    """One strip's worth of the pad's toy."""

    def __init__(self, leds, mode=MODE_MUSIC, seed=None):
        self.lib = engine()
        if self.lib is None: raise OSError(engine_error)
        self.leds = max(1, min(int(leds), self.lib.btl_max_leds()))
        self.h = self.lib.btl_new(self.leds, (seed if seed is not None else int(time.time() * 1000)) & 0x7FFFFFFF or 1)
        self.buf = ctypes.create_string_buffer(self.leds * 3)
        self.lib.btl_mode(self.h, mode)

    def music(self, packet): return self.lib.btl_music(self.h, packet, len(packet))
    def dial(self, which, clicks): self.lib.btl_dial(self.h, which, clicks)

    def walls(self, cuts, repeat):
        arr = (ctypes.c_int * max(1, len(cuts)))(*cuts)
        self.lib.btl_walls(self.h, arr, len(cuts), 1 if repeat else 0)

    def finder(self): return self.lib.btl_finder(self.h)
    def click2(self): self.lib.btl_click2(self.h)

    def frame(self, dt):
        self.lib.btl_frame(self.h, float(dt), self.buf)
        return self.buf.raw

    def close(self):
        if self.h: self.lib.btl_free(self.h); self.h = None

    def __del__(self):
        try: self.close()
        except Exception: pass


def dnrgb(px, timeout=RT_TIMEOUT_S):
    """The WLED realtime packets for one frame (3 bytes per LED): [4][timeout s][start hi][start lo][r g b]..."""
    n = len(px) // 3
    return [bytes((4, timeout, s >> 8, s & 255)) + px[s * 3:(s + DNRGB_MAX) * 3] for s in range(0, n, DNRGB_MAX)]


def own_addresses():
    """This computer's IPv4 addresses (to tell its own light show apart from a pad's)."""
    out = set()
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET): out.add(info[4][0])
    except Exception: pass
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.connect(("10.255.255.255", 1)); out.add(s.getsockname()[0]); s.close()
    except Exception: pass
    return out


def wall_list(s):
    """'120, 240' -> [120, 240]"""
    out = []
    for part in str(s or "").replace(";", ",").replace(" ", ",").split(","):
        if part.isdigit(): out.append(min(int(part), 100000))
    return out[:12]


def flipped(px):
    """The same picture end for end (LED 0 and the last LED swap places)."""
    return b"".join(px[i:i + 3] for i in range(len(px) - 3, -1, -3))


# ---------- talking to a light ----------
def clean_addr(a):
    """'192.168.1.50' (or with ':port'), on a home network only. Returns it tidied, or None."""
    try:
        a = str(a).strip().replace("http://", "").strip("/")
        host, _, port = a.partition(":")
        ip = ipaddress.IPv4Address(host)
        if not ip.is_private or ip.is_unspecified or ip.is_multicast: return None
        if port and not (port.isdigit() and 0 < int(port) < 65536): return None
        return str(ip) + (":" + str(int(port)) if port else "")
    except Exception:
        return None


def http_json(addr, path, body=None, timeout=1.5):
    req = urllib.request.Request(f"http://{addr}{path}", None if body is None else json.dumps(body).encode(), {"Content-Type": "application/json"})
    with _http.open(req, timeout=timeout) as r: return json.loads(r.read(200000) or b"{}")


def probe(addr, timeout=0.7):
    """Is there a WLED light at this address? {'addr','name','leds'} or None."""
    try:
        j = http_json(addr, "/json/info", timeout=timeout)
        leds = int(j["leds"]["count"])
        if "ver" not in j or leds < 1: return None
        return {"addr": addr, "name": str(j.get("name") or "WLED")[:40], "leds": leds}
    except Exception:
        return None


def scan(local_addrs):
    """Asks every address on this computer's own network(s) whether it's a WLED light. A few seconds."""
    hosts = []
    for a in local_addrs[:4]:
        try:
            ip = ipaddress.IPv4Address(a)
            if not ip.is_private or ip.is_loopback: continue
            base = int(ip) & 0xFFFFFF00
            hosts += [str(ipaddress.IPv4Address(base + i)) for i in range(1, 255) if base + i != int(ip)]
        except Exception:
            pass
    hosts = list(dict.fromkeys(hosts))
    if not hosts: return []
    with ThreadPoolExecutor(64) as ex:
        return [r for r in ex.map(probe, hosts) if r]


# ---------- the show ----------
class Light:
    def __init__(self, addr, name="", use=True):
        self.addr, self.name, self.use = addr, name or addr, use
        self.leds = 0
        self.state = "idle"            # idle -> starting -> on, or failed
        self.error = ""
        self.toy = None
        self.mode = None               # the mode its toy is in
        self.applied = [0, 0, 0]       # dial clicks given to its toy so far
        self.from_, self.to, self.walls = 0, -1, ""   # the part of the strip the toy plays on, and where it turns corners
        self.toy_len = 0               # how long its toy is (0 = make a new toy)
        self.walls_key = None          # the walls (and flip, and repeat) its toy was last given
        self.held_until, self.held_by = 0.0, ""   # another sender (a BTL Macropad's toy) is playing on it: keep off until then
        self.finder = -1               # LED finder: the LED it's on, as the light counts it
        self.turned_on = False         # it was off and we switched it on: off again when we let go
        self.tried = 0.0

    def ip(self): return self.addr.split(":")[0]
    def info(self): return {"addr": self.addr, "name": self.name, "leds": self.leds, "use": self.use, "state": self.state, "error": self.error, "finder": self.finder,
                "held": self.held_until > time.monotonic(), "held_by": self.held_by}

    def part(self):
        """(first LED, how many) of the strip the toy plays on."""
        n = max(1, self.leds)
        f = min(max(0, int(self.from_)), n - 1)
        t = n - 1 if self.to is None or self.to < 0 or self.to >= n else int(self.to)
        return f, (t - f + 1 if t >= f else n - f)

    def cuts(self, flip):
        """Its corners as LED numbers in the toy's picture."""
        f, n = self.part()
        out = []
        for w in wall_list(self.walls):
            c = w - f
            if 0 < c < n: out.append(n - c if flip else c)
        return out


class Show(threading.Thread):
    def __init__(self, udp_port=WLED_UDP):
        super().__init__(daemon=True)
        self.udp_port = udp_port
        self.lights = []               # Light
        self.on = False
        self.mode = MODE_MUSIC
        self.flip = False              # draw end for end
        self.repeat = False            # Music bars: every wall shows all the bars
        self.dials = clean_dials(None)
        self.packets = deque()
        self.override_until = 0.0     # you used the app's own controls just now: it plays on, whoever else is sending
        self.own = set(own_addresses())
        self.clicks = deque()          # second-dial clicks from the page, for the show thread
        self.turns = deque()           # (which dial, clicks) from the page's mouse wheel, for the show thread
        self.last_sound = 0.0
        self.playing = False           # frames are going out right now
        self.frames = 0
        self.stop = False
        self.scanning = False
        self.lock = threading.Lock()
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    # --- settings ---
    def configure(self, lights, on, mode, flip=False, dials=None, repeat=False):
        self.flip = bool(flip)
        self.repeat = bool(repeat)
        self.dials = clean_dials(dials)
        """lights: [{'addr','name','use'}] as saved. Keeps the lights already running."""
        with self.lock:
            old = {L.addr: L for L in self.lights}
            new = []
            for d in lights:
                L = old.pop(d["addr"], None) or Light(d["addr"], d.get("name", ""), d.get("use", True))
                L.use = bool(d.get("use", True))
                if d.get("name"): L.name = d["name"]
                L.from_, L.to, L.walls = d.get("from", 0), d.get("to", -1), d.get("walls", "")
                new.append(L)
            gone = list(old.values()) + [L for L in new if not L.use]
            self.lights = new
            self.mode = mode                   # (each light's toy is switched over by the show thread)
            self.on = bool(on)
        for L in gone: self._release(L)

    def saved(self):
        return [{"addr": L.addr, "name": L.name, "use": L.use} for L in self.lights]

    def feed(self, packet):
        """A message that has just gone out to the pad (so it's already been through the Bluetooth delay)."""
        if len(packet) > 12 and packet[12] >= 3: self.last_sound = time.monotonic()
        if self.on:
            self.packets.append(packet)
            while len(self.packets) > 200: self.packets.popleft()

    # --- taking a light over, and giving it back ---
    def _engage(self, L):
        try:
            p = probe(L.addr, 1.5)
            if not p: raise ValueError("no WLED light answered (is it on, and on this network?)")
            L.leds = p["leds"]
            if L.name == L.addr: L.name = p["name"]
            st = http_json(L.addr, "/json/state")
            fix = {}
            if not st.get("on", True): fix["on"] = True; L.turned_on = True
            if st.get("lor", 0) != 0: fix["lor"] = 0
            if fix: http_json(L.addr, "/json/state", fix)
            if L.toy: L.toy.close()
            if L.toy: L.toy.close()
            L.toy = None; L.toy_len = 0                 # (the show thread makes its toy, to the size of its part of the strip)
            L.error = ""; L.state = "on"
        except Exception as e:
            L.error = str(e) if isinstance(e, ValueError) else (engine_error or "couldn't reach it (is it on, and on this network?)")
            L.state = "failed"

    def _release(self, L):
        was, L.state = L.state, "idle"
        toy, L.toy = L.toy, None
        if toy: toy.close()
        if was == "on" and L.turned_on:
            L.turned_on = False
            threading.Thread(target=lambda: self._quiet_post(L.addr, {"on": False}), daemon=True).start()

    @staticmethod
    def _quiet_post(addr, body):
        try: http_json(addr, "/json/state", body)
        except Exception: pass

    def driving(self):
        """The lights being played on right now (their IPv4 addresses), for telling a pad to keep off them."""
        return [L.ip() for L in self.lights if L.use and L.state == "on" and not self.held(L)] if self.playing else []

    # Sharing a light with a BTL Macropad (or anything else that sends live frames). The pad wins: while
    # another sender is driving a light (WLED reports where its live data comes from), the app stops sending
    # there, and using the app's own controls doesn't take it back (that made the two fight frame by frame: a
    # pattern the pad streams doesn't step aside). When the other sender stops, the app picks the light up again
    # within a few seconds. Checked three times a second, so a pad taking over flickers for a moment at most.
    # A light that's switched off is left alone the same way (held_by "off") until it's switched on again.
    def touch(self):
        self.override_until = time.monotonic() + 4.0   # kept for the page ("you just used it"); holds stay

    def held(self, L, now=None):
        now = now or time.monotonic()
        return L.held_until > now

    def _watch(self):
        while not self.stop:
            time.sleep(0.3)
            if not self.on: continue
            with self.lock: ls = [L for L in self.lights if L.use and L.state == "on"]
            for L in ls:
                try: si = http_json(L.addr, "/json/si", timeout=0.8)
                except Exception: continue
                info, st = si.get("info") or {}, si.get("state") or {}
                lip = str(info.get("lip") or "")
                if info.get("live") and lip and lip != "0.0.0.0" and lip not in self.own:
                    L.held_until = time.monotonic() + 2.5; L.held_by = lip
                elif st.get("on") is False:
                    # Switched off (a pad's "all lights off", the WLED app): WLED would still show the app's live
                    # frames, so the bars came back by themselves. Keep off it until someone switches it on again.
                    L.held_until = time.monotonic() + 2.5; L.held_by = "off"

    def click2(self):
        """The second dial clicked, on every light."""
        self.clicks.append(1)

    def turn(self, which, clicks):
        """The mouse wheel on the page: turns one of the toy's two dials on every light."""
        if self.playing and clicks:
            self.touch()
            self.turns.append((which & 1, max(-60, min(60, int(clicks)))))
            while len(self.turns) > 100: self.turns.popleft()

    def wanted(self, now):
        if not self.on or engine() is None: return False
        return self.mode not in MUSIC_MODES or now - self.last_sound < QUIET_AFTER

    def run(self):
        threading.Thread(target=self._watch, daemon=True).start()
        last = time.monotonic()
        while not self.stop:
            now = time.monotonic()
            dt, last = now - last, now
            want = self.wanted(now)
            with self.lock: lights = list(self.lights)
            if not want:
                self.packets.clear()
                for L in lights:
                    if L.state != "idle": self._release(L)
                self.playing = False
                time.sleep(0.05); continue
            pk = []
            while self.packets: pk.append(self.packets.popleft())
            turns = []
            while self.turns: turns.append(self.turns.popleft())
            clicks = len(self.clicks); self.clicks.clear()
            sent = False
            for L in lights:
                if not L.use: continue
                if L.state == "idle" or (L.state == "failed" and now - L.tried > 10):
                    L.state = "starting"; L.tried = now
                    threading.Thread(target=self._engage, args=(L,), daemon=True).start()
                if L.state != "on" or self.held(L, now): continue
                try:
                    start, n = L.part()
                    if not L.toy or L.toy_len != n:             # new, or the part of the strip it plays on changed
                        if L.toy: L.toy.close()
                        L.toy = Toy(n, self.mode); L.toy_len = n; L.mode = self.mode; L.applied = [0, 0, 0]; L.walls_key = None
                    toy = L.toy
                    key = (L.walls, self.flip, self.repeat, n)
                    if key != L.walls_key: toy.walls(L.cuts(self.flip), self.repeat); L.walls_key = key
                    if L.mode != self.mode:                     # a different mode was picked: it starts out fresh
                        L.mode = self.mode; toy.lib.btl_mode(toy.h, L.mode); L.applied = [0, 0, 0]
                    want = self.dials.get(str(L.mode), [0, 0, 0])
                    for which in (0, 1, 2):                        # the sliders: turn its dials to match
                        if want[which] != L.applied[which]:
                            toy.dial(which, want[which] - L.applied[which]); L.applied[which] = want[which]
                    for which, n in turns: toy.dial(which, n)
                    for _ in range(clicks): toy.click2()
                    for p in pk: toy.music(p)
                    px = toy.frame(dt)
                    if self.flip: px = flipped(px)
                    if L.mode == MODE_FINDER: p = toy.finder(); L.finder = start + (n - 1 - p if self.flip else p)
                    else: L.finder = -1
                    px = bytes(start * 3) + px + bytes(max(0, L.leds - start - n) * 3)      # the rest of the strip stays dark
                    for d in dnrgb(px): self.sock.sendto(d, (L.ip(), self.udp_port))
                    sent = True
                except Exception as e:
                    L.error = f"{type(e).__name__}: {e}"; L.state = "failed"; L.tried = now
            self.playing = sent
            if sent: self.frames += 1
            spare = 0.02 - (time.monotonic() - now)
            time.sleep(spare if spare > 0.001 else 0.001)
        for L in self.lights: self._release(L)

    def state(self):
        return {"on": self.on, "mode": self.mode, "flip": self.flip, "repeat": self.repeat,
                "dials": [{"which": w, "label": lab, "min": lo, "max": hi, "ends": ends, "base": base, "value": self.dials[str(self.mode)][w]}
                          for w, lab, lo, hi, ends, base in DIALS.get(self.mode, [])], "playing": self.playing, "frames": self.frames, "scanning": self.scanning,
                "engine": engine() is not None, "engine_error": engine_error, "lights": [L.info() for L in self.lights],
                "waiting": self.on and self.mode in MUSIC_MODES and not self.wanted(time.monotonic())}
