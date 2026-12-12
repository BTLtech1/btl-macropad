"""The on-screen macropad: its layout, what each action sends to a light, the dials, and which lights it's aimed at."""
import json, os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from btl_music import app, pad

# Nothing here should touch the real settings file. Only while these tests run, so under pytest
# test_app can still save its own (temporary) one.
_real_save = app.save_settings
def setup_module(m=None): app.save_settings = lambda s, path=None: None
def teardown_module(m=None): app.save_settings = _real_save


class FakeLights:
    """Stands in for the lights: remembers what was sent and answers state requests."""
    def __init__(self, bri=128, on=True):
        self.sent, self.state, self.dead = [], {}, set()
        self.bri, self.on = bri, on
    def post(self, addr, body):
        if addr in self.dead: raise OSError("unreachable")
        self.sent.append((addr, body))
        st = self.state.setdefault(addr, {"on": self.on, "bri": self.bri})
        if isinstance(body.get("bri"), int): st["bri"] = body["bri"]
        if isinstance(body.get("on"), bool): st["on"] = body["on"]
        return {}
    def get(self, addr, path):
        if addr in self.dead: raise OSError("unreachable")
        if path == "/json/state": return dict(self.state.setdefault(addr, {"on": self.on, "bri": self.bri}), seg=[{"fx": 9, "pal": 3, "sx": 100, "ix": 50, "col": [[1, 2, 3]], "id": 0}])
        if path == "/json/eff": return ["Solid", "Blink", "RSVD", "Rainbow"]
        if path == "/json/pal": return ["Default", "Party"]
        if path == "/presets.json": return {"0": {}, "1": {"n": "Sunset"}, "2": {"n": ""}, "7": {"n": "Movie"}}
        raise OSError(path)


def make(lights=("192.168.1.10", "192.168.1.11", "192.168.1.12"), **kw):
    core = app.Core(app.Sender(["127.0.0.1"]), app.clean_settings({"lights": [{"addr": a, "name": "L" + a[-2:], "use": True} for a in lights]}))
    fl = FakeLights(**kw)
    core.pad = pad.Pad(core, fl.post, fl.get)
    return core, core.pad, fl


def settle(p): p.q.join()


def test_layout():
    d = pad.default_layout()
    assert len(d["keys"]) == 9 and len(d["dials"]) == 2 and pad.pins_needed(d) == pad.PINS == 15
    assert [k["num"] for k in d["keys"]] == list("789456123")                    # laid out like the number pad itself
    assert d["keys"][0]["act"] == {"t": "preset", "n": 1} and d["keys"][1]["x"] - d["keys"][0]["x"] == pad.PITCH
    assert pad.clean_layout(d) == d and pad.clean_layout(None) == d and pad.clean_layout({"keys": "x"}) == d
    assert app.clean_settings({})["pad"] == d and app.clean_settings({"pad": {"keys": [], "dials": []}})["pad"] == {"keys": [], "dials": []}
    messy = pad.clean_layout({"keys": [{"id": 5, "x": "12.345", "y": 1e9, "label": "x" * 50, "act": {"t": "preset", "n": 9999}, "num": "Q"},
                                       {"id": 5, "act": {"t": "format-disk"}}, "junk", {"act": {"t": "color", "c": "red"}}, {"act": {"t": "json", "b": "not json"}},
                                       {"act": {"t": "json", "b": '{"on":true}'}}, {"act": {"t": "toy", "n": 3}}, {"act": {"t": "toy", "n": 15}}],
                              "dials": [{"role": "volume"}, {"id": 5, "role": "pal", "x": -5}]})
    k = messy["keys"]
    assert k[0] == {"id": 5, "x": 12.35, "y": 300.0, "label": "x" * 14, "act": {"t": "preset", "n": 250}, "hold": {"t": "none"}, "num": ""}
    assert k[1]["act"] == {"t": "none"} and k[1]["id"] != 5 and len({x["id"] for x in k + messy["dials"]}) == len(k) + 2      # ids never clash
    assert k[2]["act"] == {"t": "color", "c": "#ffffff"} and k[3]["act"] == {"t": "json", "b": "{}"} and k[4]["act"] == {"t": "json", "b": '{"on":true}'}
    assert k[5]["act"] == {"t": "toy", "n": 19} and k[6]["act"] == {"t": "toy", "n": 15}                                  # only modes the app can play
    assert [d_["role"] for d_ in messy["dials"]] == ["bri", "pal"]
    big = pad.clean_layout({"keys": [{} for _ in range(99)], "dials": [{} for _ in range(99)]})
    assert len(big["keys"]) == pad.MAX_KEYS and len(big["dials"]) == pad.MAX_DIALS


def test_what_each_action_sends():
    w = lambda **a: pad.wled_body(pad.clean_act(a))
    assert w(t="preset", n=7) == {"ps": 7} and w(t="toggle") == {"on": "t"} and w(t="on") == {"on": True} and w(t="off") == {"on": False}
    assert w(t="bri", n=100) == {"on": True, "bri": 255} and w(t="bri", n=1)["bri"] == pad.BRI_MIN
    assert w(t="fx", n=38) == {"seg": {"fx": 38}} and w(t="fxnext") == {"seg": {"fx": "~"}} and w(t="fxprev") == {"seg": {"fx": "~-"}}
    assert w(t="pal", n=6) == {"seg": {"pal": 6}} and w(t="palnext") == {"seg": {"pal": "~"}}
    assert w(t="color", c="#FF8000") == {"on": True, "seg": {"fx": 0, "col": [[255, 128, 0]]}}
    assert w(t="json", b='{"seg":{"rev":true}}') == {"seg": {"rev": True}}
    assert w(t="none") is None and w(t="aim") is None and w(t="toy", n=15) is None
    # the brightness dial: 8 a click, finer at the bottom, and it bottoms out dim rather than off
    assert pad.step_bri(128, 1) == 136 and pad.step_bri(128, -2) == 112 and pad.step_bri(250, 5) == 255
    assert pad.step_bri(30, 1) == 32 and pad.step_bri(30, -1) == 28 and pad.step_bri(8, -50) == pad.BRI_MIN


def test_keys_dials_and_aim():
    core, p, fl = make()
    all3 = ["192.168.1.10", "192.168.1.11", "192.168.1.12"]
    assert p.press(key_id=7) and not p.press(key_id=999); settle(p)                # key 7 is preset 7, on every ticked light
    assert fl.sent == [(a, {"ps": 7}) for a in all3]
    fl.sent.clear(); assert p.press(num="9") and not p.press(num="+") and not p.press(num=""); settle(p)
    assert fl.sent == [(a, {"ps": 3}) for a in all3]                               # number-pad 9 is the top-right key: preset 3
    # the brightness dial steps each light from its own brightness
    fl.sent.clear(); fl.state["192.168.1.11"] = {"on": True, "bri": 20}
    assert p.turn(101, 2) and not p.turn(555, 1); settle(p)
    assert sorted(fl.sent) == sorted([("192.168.1.10", {"bri": 144}), ("192.168.1.11", {"bri": 24}), ("192.168.1.12", {"bri": 144})])
    fl.sent.clear(); p.turn(101, -30); settle(p)
    assert {b["bri"] for _, b in fl.sent} == {pad.BRI_MIN}                         # all the way down: dim, not off
    fl.sent.clear(); p.turn(102, 2); p.turn(102, 1); settle(p)                     # the effect dial: a step per click
    assert [b for a, b in fl.sent if a == all3[0]] == [{"seg": {"fx": "~"}}] * 3
    fl.sent.clear(); p.turn_role("speed", -3); p.turn_role("pal", -1); settle(p)
    assert (all3[0], {"seg": {"sx": "~-30"}}) in fl.sent and (all3[0], {"seg": {"pal": "~-"}}) in fl.sent
    # aimed at one light: it winks, and everything goes to it alone
    fl.sent.clear(); fl.state["192.168.1.11"]["bri"] = 120; p.set_aim(1); settle(p)
    assert p.aim == 1 and fl.sent == [("192.168.1.11", {"bri": 20, "tt": 0}), ("192.168.1.11", {"bri": 120, "tt": 2})]
    fl.sent.clear(); p.press(key_id=2); p.turn(101, 1); settle(p)
    assert fl.sent == [("192.168.1.11", {"ps": 2}), ("192.168.1.11", {"bri": 128})]
    # the "which light" key steps on, and comes back round to all (which winks them all)
    p.run({"t": "aim"}); assert p.aim == 2
    p.run({"t": "aim"}); settle(p); assert p.aim == -1 and p.targets() == all3
    p.run({"t": "aimlight", "n": 1}); assert p.aim == 0
    p.run({"t": "aimlight", "n": 0}); assert p.aim == -1
    p.run({"t": "aimlight", "n": 9}); settle(p); assert p.aim == -1                # no such light: all
    # an unticked light is left alone unless it's aimed at directly
    core.change(lights=[dict(d, use=d["addr"] != all3[2]) for d in core.settings["lights"]])
    fl.sent.clear(); p.press(key_id=1); settle(p)
    assert [a for a, _ in fl.sent] == all3[:2]
    # a light that's off doesn't wink (it would switch itself on); one that can't be reached is reported, the rest still get it
    fl.state[all3[0]]["on"] = False; fl.sent.clear(); p.set_aim(0); settle(p); assert fl.sent == []
    p.set_aim(-1); settle(p); fl.dead.add(all3[1]); fl.sent.clear(); p.press(key_id=4); settle(p)
    assert fl.sent == [(all3[0], {"ps": 4})] and all3[1] in p.error
    fl.dead.clear(); p.press(key_id=4); settle(p); assert p.error == ""


def test_the_real_pads_actions():
    core, p, fl = make()
    all3 = ["192.168.1.10", "192.168.1.11", "192.168.1.12"]
    assert pad.clean_act({"t": "cycle", "l": "3, 9 x 300,1"}) == {"t": "cycle", "l": "3,9,1"} and pad.clean_act({"t": "cycle", "l": ""})["l"] == "1,2"
    assert pad.clean_act({"t": "url", "u": "file:///etc/passwd"})["u"] == "" and pad.clean_act({"t": "url", "u": "http://192.168.1.9/relay/0?turn=on", "m": "post"})["m"] == "POST"
    # a cycle key steps through its list, one press at a time
    core.change(pad={"keys": [{"id": 1, "act": {"t": "cycle", "l": "4,5"}, "hold": {"t": "save", "n": 9}}], "dials": [{"id": 101, "role": "toy"}, {"id": 102, "role": "bri"}]})
    for _ in range(3): p.press(key_id=1)
    settle(p); assert [b for a, b in fl.sent if a == all3[0]] == [{"ps": 4}, {"ps": 5}, {"ps": 4}]
    fl.sent.clear(); p.press(key_id=1, hold=True); settle(p); assert fl.sent[0] == (all3[0], {"psave": 9})   # held: its hold action
    # all lights: if any is on, all go off (even ones that aren't ticked or aimed at); then all on
    p.set_aim(0); settle(p); fl.sent.clear(); p.run({"t": "all"}); settle(p)
    assert sorted(a for a, b in fl.sent if b.get("on") is False) == all3
    fl.sent.clear(); p.run({"t": "all"}); settle(p); assert sorted(a for a, b in fl.sent if b == {"on": True}) == all3
    fl.sent.clear(); p.run({"t": "light", "n": 3}); settle(p); assert fl.sent == [(all3[2], {"on": "t"})]
    # sleep timer: on, and pressed again (while it's running) cancelled
    p.set_aim(-1); settle(p); fl.sent.clear(); p.run({"t": "sleep", "n": 20}); settle(p)
    assert fl.sent[0] == (all3[0], {"on": True, "nl": {"on": True, "dur": 20, "mode": 1, "tbri": 0}})
    for a in all3: fl.state[a]["nl"] = {"on": True}
    fl.sent.clear(); p.run({"t": "sleep", "n": 20}); settle(p); assert fl.sent[0] == (all3[0], {"nl": {"on": False}})
    fl.sent.clear(); p.run({"t": "pause"}); p.run({"t": "pause"}); settle(p)
    assert [b for a, b in fl.sent if a == all3[0]] == [{"seg": {"frz": True}}, {"seg": {"frz": False}}]
    # the toy dial: turning starts the light show; pushing it steps to the next mode
    assert core.settings["lights_on"] is False
    p.turn(101, 1); assert core.settings["lights_on"] is True
    was = core.settings["light_mode"]; assert p.push(101) and core.settings["light_mode"] != was
    order = [m for _, ms in pad.lightlib.mode_groups() for m, _ in ms]; assert core.settings["light_mode"] == order[(order.index(was) + 1) % len(order)]
    fl.sent.clear(); assert p.push(102); settle(p); assert fl.sent[0] == (all3[0], {"on": "t"}) and not p.push(999)


def test_a_key_stops_the_light_show():
    core, p, fl = make()
    class FakeShow:
        playing_on = ["192.168.1.10", "192.168.1.11"]
        def driving(self): return self.playing_on
        def configure(self, *a, **k): pass
    core.show = FakeShow(); core.change(lights_on=True)
    p.press(key_id=1); settle(p)                                                   # a preset key while the show plays: the show stops
    assert core.settings["lights_on"] is False and fl.sent[0] == ("192.168.1.10", {"ps": 1, "live": False})
    fl.sent.clear(); p.press(key_id=1); settle(p)                                  # nothing playing now: a plain command
    assert fl.sent[0] == ("192.168.1.10", {"ps": 1})
    core.change(lights_on=True); core.show.playing_on = ["192.168.1.12"]; p.set_aim(0); settle(p)
    fl.sent.clear(); p.press(key_id=2); settle(p)                                  # aimed at a light the show isn't on: it keeps playing
    assert core.settings["lights_on"] is True and fl.sent == [("192.168.1.10", {"ps": 2})]
    p.turn(101, 1); settle(p); assert core.settings["lights_on"] is True           # and the brightness dial never stops it


def test_toy_mirror_names_and_state():
    core, p, fl = make()
    p.run({"t": "toy", "n": 15}); assert core.settings["light_mode"] == 15 and core.settings["lights_on"] is True
    p.run({"t": "toystop"}); assert core.settings["lights_on"] is False
    p.run({"t": "mirror"}); settle(p)
    look = {"on": True, "bri": 128, "udpn": {"recv": True}, "seg": {"fx": 9, "pal": 3, "sx": 100, "ix": 50, "col": [[1, 2, 3]]}}
    assert fl.sent == [("192.168.1.11", look), ("192.168.1.12", look), ("192.168.1.10", {"udpn": {"send": True}})]
    n = p.fetch_names()
    assert n["fx"][3] == "Rainbow" and n["pal"] == ["Default", "Party"] and n["presets"] == {"1": "Sunset", "2": "Preset 2", "7": "Movie"}
    assert len(n["lights"]) == 3 and n["lights"][0]["presets"]["1"] == {"name": "Sunset", "off": False, "playlist": False}
    # each light's own list: the same number can be a different look, or switch a light off
    other = {"1": {"on": False, "n": "Preset 1"}, "4": {"playlist": {"ps": [1]}, "n": "Mix"}}
    old = p.get
    p.get = lambda addr, path: other if path == "/presets.json" and addr == "192.168.1.11" else (_ for _ in ()).throw(OSError()) if addr == "192.168.1.12" and path == "/presets.json" else old(addr, path)
    p.names = None; n = p.fetch_names()
    by = {l["addr"]: l for l in n["lights"]}
    assert by["192.168.1.11"]["presets"]["1"]["off"] and by["192.168.1.11"]["presets"]["4"]["playlist"] and not by["192.168.1.12"]["ok"]
    assert n["presets"]["1"] == "Sunset"                                           # (the first light's names still label the keys)
    p.get = old
    st = p.state()
    assert st["pins"] == 15 and st["pins_max"] == 15 and st["mm"]["cutout"] == 14.0 and st["layout"] == core.settings["pad"]
    json.dumps(core.state())                                                       # the whole state still goes out as JSON
    # the number pad: + and - turn the first dial; the rest press their keys
    fl.sent.clear(); core.numpad_key("+"); core.numpad_key("5"); settle(p)
    assert ("192.168.1.10", {"bri": 136}) in fl.sent and ("192.168.1.10", {"ps": 5}) in fl.sent
    np = pad.NumPad(lambda k: None, lambda on: None)
    assert np.state() == {"mode": False, "available": False, "error": ""}
    if os.name != "nt":
        np.start(); time.sleep(0.2); assert "Windows" in np.state()["error"] and not np.state()["available"]
        np.set_mode(True); assert np.state()["mode"] is False                      # nothing to switch on here, and no crash



def test_effect_setting_roles():
    """Dials can turn a WLED effect's other sliders, relative so the app never needs their value."""
    import threading
    import btl_music.pad as padmod
    assert {"ix", "c1", "c2", "c3"} <= set(padmod.ROLES)
    sent = []
    p = padmod.Pad.__new__(padmod.Pad)
    p.lock = threading.Lock(); p.turns = {"c1": 2, "ix": -3, "c3": 1}
    p.targets = lambda: ["192.0.2.5"]
    p._send = lambda addrs, body: sent.append(body)
    padmod.Pad._turns(p)
    assert {"seg": {"c1": "w~32"}} in sent and {"seg": {"ix": "~-24"}} in sent and {"seg": {"c3": "w~2"}} in sent, sent


if __name__ == "__main__":
    setup_module()
    for name, fn in list(globals().items()):
        if name.startswith("test_"): fn(); print("ok", name)
    print("ALL PAD TESTS PASSED")
