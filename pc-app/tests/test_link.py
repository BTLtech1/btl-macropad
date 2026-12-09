import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from btl_music.dsp import Frame
from btl_music.link import Packer, unpack, SIZE, MAGIC


def test_packet_layout_and_event_counter():
    p = Packer()
    assert p.pack() is None                                        # nothing analysed yet
    p.add(Frame(volume=0.5, bass=1.0, mid=0.25, high=0.0, hue=200, swell=0.5, silent=False))
    a = p.pack()
    assert len(a) == SIZE and a[:4] == MAGIC
    d = unpack(a)
    assert d["volume"] == 128 and d["bass"] == 255 and d["mid"] == 64 and d["high"] == 0 and d["hue"] == 200
    assert 60 <= d["swell"] <= 66 and d["evseq"] == 0 and d["kick"] == 0
    # two frames between packets: a kick in one, a faint clap in the other -> one event carrying both
    p.add(Frame(kick=0.8)); p.add(Frame(clap=0.001))
    d = unpack(p.pack())
    assert d["evseq"] == 1 and d["kick"] == 204 and d["clap"] == 1 and d["hat"] == 0   # a faint hit still counts (never rounds to 0)
    # nothing new: the same event is repeated, the counter stays put (so the pad won't replay it)
    p.add(Frame()); d2 = unpack(p.pack())
    assert d2["evseq"] == 1 and d2["kick"] == 204 and d2["seq"] == (d["seq"] + 1) & 255
    p.add(Frame(change=1.0)); d3 = unpack(p.pack())
    assert d3["evseq"] == 2 and d3["change"] == 255 and d3["kick"] == 0
    for _ in range(600): p.add(Frame(hat=0.5)); last = unpack(p.pack())                # counters wrap, values stay bytes
    assert 0 <= last["evseq"] <= 255 and 0 <= last["seq"] <= 255
    assert unpack(b"nope") is None and unpack(b"XXXX" + a[4:]) is None
    p.add(Frame(swell=-5, volume=9)); d = unpack(p.pack()); assert d["swell"] == -128 and d["volume"] == 255   # clamped


if __name__ == "__main__":
    test_packet_layout_and_event_counter(); print("ALL LINK TESTS PASSED")
