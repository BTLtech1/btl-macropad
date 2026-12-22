#!/usr/bin/env python3
"""Draws the wiring diagrams in web/ (wiring-c3.svg, wiring-s3-supermini.svg, wiring-t-energy.svg).

  python3 tools/make_wiring.py           draw them again
  python3 tools/make_wiring.py --check   fail if a drawing is out of date

The pins come from the factory settings in BTL_Macropad/config.h, so a drawing can't disagree with the pad.
(The ESP32 DevKit's drawing, wiring-esp32.png, is an older picture and isn't made here.)
"""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
cfg = (root / "BTL_Macropad/config.h").read_text(encoding="utf-8")

def keys(name):
    return [int(x) for x in re.search(r"int8_t " + name + r"\[\]\s*=\s*\{([^}]*)\}", cfg).group(1).split(",")]

def dials(c3):
    out = []
    for i in (0, 1):
        for f in "a", "b", "sw":
            m = re.search(r"c\.dial\[%d\]\.%s = c3 \? (\d+) : s3 \? (\d+) :" % (i, f), cfg)
            out.append(int(m.group(1 if c3 else 2)))
    return out

ORANGE, PURPLE, BLUE, INK, GREY = "#e66f00", "#8e3bc9", "#006fd6", "#141414", "#6b6b6b"

def jobs(d, k):
    j = {}
    for i, n in enumerate(("A", "B", "push")):
        j[d[i]] = ("Dial 1 " + n, ORANGE)
        j[d[3 + i]] = ("Dial 2 " + n, PURPLE)
    for i, p in enumerate(k):
        j[p] = ("Key %d" % (i + 1), BLUE)
    return j

def esc(s): return s.replace("&", "&amp;").replace("<", "&lt;")

class Svg:
    def __init__(s): s.o = []
    def add(s, x): s.o.append(x)
    def text(s, x, y, t, size=20, fill=INK, anchor="start", w=400):
        s.add('<text x="%g" y="%g" font-size="%g" fill="%s" text-anchor="%s" font-weight="%d">%s</text>' % (x, y, size, fill, anchor, w, esc(t)))
    def rect(s, x, y, w, h, fill, r=6, stroke="none", sw=0):
        s.add('<rect x="%g" y="%g" width="%g" height="%g" rx="%g" fill="%s" stroke="%s" stroke-width="%g"/>' % (x, y, w, h, r, fill, stroke, sw))
    def line(s, pts, col=INK, w=4):
        s.add('<polyline points="%s" fill="none" stroke="%s" stroke-width="%g" stroke-linejoin="round" stroke-linecap="round"/>' % (" ".join("%g,%g" % p for p in pts), col, w))
    def dot(s, x, y, r=7, fill=INK, stroke="none", sw=0):
        s.add('<circle cx="%g" cy="%g" r="%g" fill="%s" stroke="%s" stroke-width="%g"/>' % (x, y, r, fill, stroke, sw))
    def pill(s, x, y, t, col, side):
        w = 24 + 11.2 * len(t)
        s.rect(x if side > 0 else x - w, y - 15, w, 30, col)
        s.text(x + side * w / 2, y + 7, t, 19, "#fff", "middle", 700)

def pin(s, x, y, name, side, job, notes, step):
    """One pin on the board's edge at (x, y). side: -1 = left edge, 1 = right edge."""
    s.dot(x, y, 8, "#e8c35a", "#8a6d1c", 2)
    s.text(x - side * 16, y + 6, name, 17, "#fff", "end" if side > 0 else "start", 600)
    far = x + side * 66
    if name in ("G", "GND"):
        s.line([(x + side * 9, y), (far, y)], INK, 5); s.pill(far, y, "Ground", INK, side)
    elif name.isdigit() and int(name) in job:
        t, col = job[int(name)]
        s.line([(x + side * 9, y), (far, y)], col, 5); s.pill(far, y, t, col, side)
    elif name in notes:
        s.text(x + side * 24, y + 6, notes[name], 16, GREY, "start" if side > 0 else "end")

def draw(b):
    s, W = Svg(), 1000
    job, step = jobs(b["dials"], b["keys"]), b["step"]
    n = max(len(b["left"]), len(b["right"]))
    s.text(W / 2, 52, b["title"], 34, anchor="middle", w=800)
    s.text(W / 2, 84, b["sub"], 19, GREY, "middle")
    # the board
    bw = b["w"]; x0, x1 = W / 2 - bw / 2, W / 2 + bw / 2
    top = 150; low = b.get("lower", 0)          # low: how far down the left row starts compared with the right one
    h = b["pad"] + step * (n - 1) + low + b.get("foot", b["pad"]); y0 = top + b["pad"]
    s.rect(x0, top, bw, h, "#1c1c1c", 14)
    ux, uy = (W / 2 - 42, top - 26) if b["usb"] == "top" else (x0 - 26, top + h - 92)
    s.rect(ux, uy, 84, 70, "#c9c9c9", 10); s.text(ux + 42, uy + 42, "USB-C", 17, INK, "middle", 700)
    for x, y, w, hh, t, fill, ink in b["parts"]:
        s.rect(W / 2 + x, top + y, w, hh, fill, 6); 
        for i, ln in enumerate(t.split("|")): s.text(W / 2 + x + w / 2, top + y + hh / 2 + 6 + 20 * (i - (len(t.split("|")) - 1) / 2), ln, 16, ink, "middle", 700)
    for i, p in enumerate(b["left"]):  pin(s, x0 + 14, y0 + low + i * step, p, -1, job, b["notes"], step)
    for i, p in enumerate(b["right"]): pin(s, x1 - 14, y0 + i * step, p, 1, job, b["notes"], step)
    y = top + h + 60
    # small pads on the back
    if b.get("back"):
        s.text(60, y, "The back of the board: small pads", 24, w=800); y += 28
        s.text(60, y, "Turned over, USB still at the top. Keys 5 to 9 start here. Other pads aren't drawn. Use thin wire.", 18, GREY); y += 26
        bh = 40 * (len(b["back"]) - 1) + 70
        s.rect(W / 2 - 130, y, 260, bh, "#1c1c1c", 14); s.rect(W / 2 - 42, y - 14, 84, 40, "#c9c9c9", 8)
        for i, p in enumerate(b["back"]):
            py = y + 38 + i * 40; px = W / 2 - 70
            s.dot(px, py, 9, "#e8c35a", "#8a6d1c", 2); s.text(px + 20, py + 6, p, 17, "#fff", w=600)
            if int(p) in job:
                t, col = job[int(p)]; s.line([(px - 10, py), (px - 120, py)], col, 5); s.pill(px - 120, py, t, col, -1)
            elif p in b["notes"]: s.text(px - 72, py + 6, b["notes"][p], 16, GREY, "end")
        y += bh + 56
    # one dial and one key, close up
    s.text(60, y, "How each dial and key is wired", 24, w=800); y += 28
    s.text(60, y, "All the ground wires can share one wire. No resistors needed.", 18, GREY); y += 40
    dx, dy = 300, y + 40
    s.line([(110, dy - 26), (110, dy + 236), (780, dy + 236)], INK, 6)                          # shared ground wire
    s.pill(150, dy + 262, "To " + b["gname"] + " on the board", INK, 1)
    s.rect(dx - 80, dy, 160, 150, "#00937f", 10, INK, 3); s.dot(dx, dy + 74, 27, "#bdbdbd", INK, 3)
    s.text(dx - 96, dy + 80, "Dial", 22, "#00705f", "end", 800)
    for ox, t in ((-38, "push"), (38, "push")): s.text(dx + ox, dy + 24, t, 16, "#fff", "middle", 700)
    for ox, t in ((-50, "A"), (0, "middle"), (50, "B")): s.text(dx + ox, dy + 140, t, 16, "#fff", "middle", 700)
    s.line([(dx - 38, dy - 8), (dx - 38, dy - 26), (110, dy - 26)]); s.dot(dx - 38, dy - 8); s.dot(110, dy - 26)
    s.line([(dx + 38, dy - 8), (dx + 38, dy - 26), (dx + 90, dy - 26)], ORANGE, 5); s.dot(dx + 38, dy - 8); s.pill(dx + 90, dy - 26, "push pin", ORANGE, 1)
    s.line([(dx - 50, dy + 158), (dx - 50, dy + 190)], ORANGE, 5); s.dot(dx - 50, dy + 158); s.pill(dx - 20, dy + 200, "A pin", ORANGE, -1)
    s.line([(dx + 50, dy + 158), (dx + 50, dy + 190)], ORANGE, 5); s.dot(dx + 50, dy + 158); s.pill(dx + 26, dy + 200, "B pin", ORANGE, 1)
    s.line([(dx, dy + 158), (dx, dy + 236)]); s.dot(dx, dy + 158); s.dot(dx, dy + 236)
    kx = 780
    s.rect(kx - 70, dy, 140, 150, "#f4f5ee", 10, INK, 3); s.dot(kx, dy + 75, 25, "none", "#949494", 3)
    s.text(kx + 86, dy + 80, "Key", 22, "#4a4a4a", "start", 800)
    s.line([(kx - 40, dy + 36), (kx - 40, dy - 26), (kx + 10, dy - 26)], BLUE, 5); s.dot(kx - 40, dy + 36); s.pill(kx + 10, dy - 26, "key's pin", BLUE, 1)
    s.line([(kx, dy + 120), (kx, dy + 236)]); s.dot(kx, dy + 120); 
    y = dy + 330
    # the list
    s.text(60, y, "The list", 24, w=800); y += 38
    d, k = b["dials"], b["keys"]
    rows = [("Dial 1", ORANGE, "A to %d, B to %d, push to %d" % tuple(d[:3])), ("Dial 2", PURPLE, "A to %d, B to %d, push to %d" % tuple(d[3:]))]
    for i in range(0, len(k), 5):
        g = k[i:i + 5]; rows.append(("Keys %d-%d" % (i + 1, i + len(g)), BLUE, ", ".join(map(str, g)) + " (in that order)"))
    rows.append(("Ground", INK, "Middle pin and one push pin of each dial, one leg of each key: to " + b["gname"]))
    for t, col, v in rows: s.pill(60, y, t, col, 1); s.text(220, y + 7, v, 19); y += 42
    y += 12
    for t in b["tips"]: s.text(60, y, t, 18, "#333"); y += 28
    H = y + 16
    return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" font-family="Segoe UI, Roboto, Helvetica, Arial, sans-serif">\n'
            '<title>%s</title>\n<rect width="100%%" height="100%%" fill="#fff"/>\n' % (W, H, W, H, esc(b["title"]))) + "\n".join(s.o) + "\n</svg>\n"

chip = lambda y, t: (-58, y, 116, 74, t, "#a9a9a9", INK)
btn = lambda x, y, t: (x, y, 60, 28, t, "#e9e9e9", INK)
# what changes when "LILYGO T-Energy-S3" is picked on the pad's page (pickBoard in web_page.h): 15 and 16 aren't on its edge
TE = {15: 1, 16: 2}

BOARDS = {
    "wiring-c3.svg": dict(title="BTL Macropad: ESP32-C3 SuperMini", sub="Chip side facing you, USB at the top. The numbers are printed on the board.",
        dials=dials(True), keys=keys("c3Keys"), left="5 6 7 8 9 10 20 21".split(), right="5V G 3.3 4 3 2 1 0".split(), gname="G",
        step=46, w=270, pad=44, usb="top", parts=[btn(-66, 74, "BOOT"), btn(6, 74, "RST"), chip(150, "ESP32-C3")],
        notes={"8": "leave free: the blue LED", "9": "leave free: BOOT button", "2": "leave free: start-up pin", "5V": "not used", "3.3": "not used"},
        tips=["Want more keys? Use one dial (up to 7 keys) or none (up to 10). Set the pins on the pad's page.", "This is how the pad is set up when new. Any pin can be changed on the pad's page."]),
    "wiring-s3-supermini.svg": dict(title="BTL Macropad: ESP32-S3 SuperMini", sub="Chip side facing you, USB at the top. The numbers are printed on the board.",
        dials=dials(False), keys=keys("s3Keys"), left="TX RX 1 2 3 4 5 6 7".split(), right="5V GND 3V3 13 12 11 10 9 8".split(), gname="GND",
        back="21 18 17 16 15 14".split(), step=46, w=290, pad=44, usb="top", parts=[btn(-66, 74, "BOOT"), btn(6, 74, "RESET"), chip(170, "ESP32-S3")],
        notes={"1": "free: good for a key", "2": "free: good for a key", "3": "leave free: start-up pin", "TX": "not used", "RX": "not used", "5V": "not used", "3V3": "not used", "21": "free"},
        tips=["Easier: with 6 keys or fewer, move Key 5 to pin 1 and Key 6 to pin 2 and skip the back pads.", "This is how the pad is set up when new. Any pin can be changed on the pad's page.", "Other S3 boards start with the same pin numbers, but the pins sit in a different order."]),
    "wiring-t-energy.svg": dict(title="BTL Macropad: LILYGO T-Energy-S3", sub="Chip side facing you, silver chip at the top. The numbers are printed on the board (IO10 is 10 here).",
        dials=dials(False), keys=[TE.get(p, p) for p in keys("s3Keys")],
        left="3V REST 37 35 36 45 48 47 21 14 13 12 11 G 10 9 46 NC 5V NC".split(), right="G 1 2 TXD RXD 42 G 4 5 6 7 17 18 0 8 41 40 39 38 NC".split(), gname="G",
        step=37, w=290, pad=200, foot=120, lower=44, usb="left",
        parts=[(-105, 18, 210, 150, "ESP32-S3", "#a9a9a9", INK), (-64, 520, 128, 60, "18650 battery|on the back", "#333", "#fff"), btn(-52, 1020, "RST"), btn(18, 1020, "BOT"), (90, 966, 48, 84, "ON||OFF", "#e9e9e9", INK)],
        notes={"21": "free: good for a key", "0": "the BOT button (can be a key)", "5V": "not used"},
        tips=["First pick \"LILYGO T-Energy-S3\" as the board on the pad's page: it sets these pins and the battery level.", "Pins with nothing next to them aren't used by the pad. The battery reading (pin 3) is wired inside the board.", "Any of these three G pins works for ground. Put the battery in the right way round: match + and -."]),
}

bad = False
for name, b in BOARDS.items():
    on = set(b["left"] + b["right"] + b.get("back", []))
    for p in b["dials"] + b["keys"]:
        if str(p) not in on: sys.exit("%s: pin %d isn't on the board as drawn" % (name, p))
    if len(set(b["dials"] + b["keys"])) != len(b["dials"] + b["keys"]): sys.exit(name + ": a pin is used twice")
    out = root / "web" / name; svg = draw(b)
    if "--check" in sys.argv:
        if not out.exists() or out.read_text(encoding="utf-8") != svg: print(name, "is out of date: run  python3 tools/make_wiring.py"); bad = True
    else:
        out.write_text(svg, encoding="utf-8", newline="\n"); print(name, len(svg), "bytes")
if bad: sys.exit(1)
if "--check" in sys.argv: print("wiring diagrams match the pad's pins")
