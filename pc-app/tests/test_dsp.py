"""Run: python -m pytest pc-app/tests  (or python pc-app/tests/test_dsp.py)"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(__file__))
from btl_music.dsp import Analyzer, HOP
from btl_music import synth

SR = synth.SR


def run(x, sr=SR, block=1024, **kw):
    """Feeds a track through in sound-card-sized blocks. Returns {event: [times]} and the frames."""
    a = Analyzer(sr, **kw)
    frames = []
    for i in range(0, len(x), block): frames += a.feed(x[i:i + block])
    got = {k: [] for k in ("kick", "clap", "hat", "note", "change")}
    for n, f in enumerate(frames):
        t = (n + 1) * HOP / sr
        for k in got:
            if getattr(f, k) > 0: got[k].append(t)
    return got, frames


def score(got, truth, tol):
    """(found, false alarms): each true hit may be matched by one detection within tol seconds."""
    got = list(got); found = 0
    for t in truth:
        m = [g for g in got if abs(g - t) <= tol]
        if m: found += 1; got.remove(min(m, key=lambda g: abs(g - t)))
    return found, len(got)


def test_drums_are_told_apart():
    x, truth = synth.drum_track()
    got, _ = run(x)
    for name in ("kick", "clap", "hat"):
        found, extra = score(got[name], truth[name], 0.05)
        print(f"{name}: found {found}/{len(truth[name])}, false {extra}")
        assert found >= len(truth[name]) * 0.9, name
        assert extra <= len(truth[name]) * 0.15, name


def test_drums_alone_and_at_other_levels_and_rates():
    for gain, sr in ((1.0, 48000), (0.05, 48000), (0.6, 44100)):       # loud, very quiet, and a 44.1 kHz device
        rng = np.random.default_rng(3)
        ev, truth = [], {"kick": [], "clap": [], "hat": []}
        for i in range(12):
            t = 1 + i * 0.5
            ev.append((t, synth.kick(sr), 0.9)); truth["kick"].append(t)
            if i % 2: ev.append((t, synth.clap(rng, sr), 0.5)); truth["clap"].append(t)
            ev.append((t + 0.25, synth.hat(rng, sr), 0.3)); truth["hat"].append(t + 0.25)
        x = synth.mix(8, ev, sr) * gain
        got, _ = run(x, sr)
        for name in truth:
            found, extra = score(got[name], truth[name], 0.05)
            assert found >= len(truth[name]) - 1 and extra <= 1, (gain, sr, name, found, extra)


def test_ambient_changes_notes_and_swell():
    x, truth = synth.ambient_track()
    got, frames = run(x)
    found, extra = score(got["change"], truth["change"], 1.2)          # a slow crossfade: "when" is fuzzy
    print(f"chord changes: found {found}/{len(truth['change'])}, false {extra}")
    assert found == len(truth["change"]) and extra <= 1
    found, extra = score(got["note"], truth["note"], 0.08)
    print(f"notes: found {found}/{len(truth['note'])}, false {extra}")
    assert found >= len(truth["note"]) - 1 and extra <= 2
    assert not got["kick"] and not got["clap"] and len(got["hat"]) <= 1   # no drums in it: none invented
    t = np.arange(len(frames)) * HOP / SR
    swell = np.array([f.swell for f in frames])
    assert swell[(t > 18.5) & (t < 21)].max() > 0.3                     # the rise near the end is felt
    assert abs(swell[(t > 9) & (t < 11)]).max() < 0.25                  # a steady stretch isn't
    hues = {round(f.hue / 256 * 12) % 12 for f in frames[int(4 * SR / HOP)::int(SR / HOP)]}
    assert len(hues) >= 3                                               # the colour moves with the chords


def test_claps_in_a_busy_mix():
    """Real mixes already fill the clap range (voices, guitars, cymbals), so a clap is a smaller, patchier jump."""
    rng = np.random.default_rng(7)
    times = [2 + i * 0.5 for i in range(10)]
    claps = synth.mix(8, [(t, synth.clap(np.random.default_rng(i)), 0.5) for i, t in enumerate(times)])
    n = 8 * SR; t = np.arange(n) / SR
    ph = 2 * np.pi * np.cumsum(220 * (1 + 0.02 * np.sin(2 * np.pi * 5.5 * t))) / SR
    voice = sum(np.sin(ph * k) / k for k in range(1, 24)) * 0.4          # a sung note with vibrato: harmonics up to 5 kHz
    for name, bed, need, allow in (("voice, quiet", voice * 0.05, 9, 0), ("voice, loud", voice * 0.4, 9, 0),
                                   ("noise, quiet", synth._noise(n, 300, 9000, rng) * 0.05, 9, 3),
                                   ("noise, as loud as the claps", synth._noise(n, 300, 9000, rng) * 0.4, 8, 4)):
        got, _ = run(claps + bed)
        found, extra = score(got["clap"], times, 0.05)
        print(f"claps over {name}: found {found}/10, false {extra}")
        assert found >= need and extra <= allow, name


def test_steady_sound_and_silence_trigger_nothing():
    t = np.arange(SR * 6) / SR
    got, frames = run(np.sin(2 * np.pi * 220 * t) * 0.5)
    late = {k: [v for v in got[k] if v > 1.0] for k in got}            # (the very start of any sound is an onset)
    assert not any(late.values()), late
    got, frames = run(np.zeros(SR * 3))
    assert not any(got.values()) and all(f.silent for f in frames)
    rng = np.random.default_rng(5)
    got, _ = run(rng.standard_normal(SR * 6) * 0.2)                     # steady noise: no rhythm in it
    late = sum(len([v for v in got[k] if v > 1.0]) for k in ("kick", "clap", "hat"))
    print("hits invented from steady noise over 5 s:", late)
    assert late <= 4


def test_levels_stay_in_range_and_follow_the_sound():
    x, _ = synth.drum_track(seconds=8)
    _, frames = run(np.concatenate([x, np.zeros(SR * 2)]))
    for f in frames:
        for k in ("volume", "bass", "mid", "high", "kick", "clap", "hat", "note", "change"):
            assert 0 <= getattr(f, k) <= 1, k
        assert -1 <= f.swell <= 1 and 0 <= f.hue <= 255
    assert max(f.bass for f in frames) > 0.5 and frames[-1].volume < 0.05 and frames[-1].silent


def test_sensitivity_and_odd_block_sizes():
    x, truth = synth.drum_track(seconds=8)
    base, _ = run(x)
    odd, _ = run(x, block=441)                                          # block size must not matter
    assert {k: len(v) for k, v in base.items()} == {k: len(v) for k, v in odd.items()}
    quiet_hats = synth.mix(6, [(1 + i * 0.5, synth.hat(np.random.default_rng(i)), 0.02) for i in range(8)]) \
        + synth.mix(6, [(0, synth.chord([220, 330], 6), 0.4)])
    lo, _ = run(quiet_hats, sensitivity=0.6)
    hi, _ = run(quiet_hats, sensitivity=2.5)
    print("faint hats heard: low sensitivity", len(lo["hat"]), "high", len(hi["hat"]))
    assert len(hi["hat"]) >= len(lo["hat"])


def test_six_bars_follow_where_the_sound_is():
    """A low tone lifts the bass bars and leaves the treble ones down, a high one the other way; silence drops them all."""
    sr = synth.SR; t = np.arange(sr * 3) / sr
    for freq, hot, cold in ((60.0, 0, 5), (150.0, 1, 5), (1000.0, 3, 0), (9000.0, 5, 0)):
        x = (0.4 * np.sin(2 * np.pi * freq * t) * (0.6 + 0.4 * np.sin(2 * np.pi * 2 * t))).astype(np.float32)
        an = Analyzer(sr); frames = an.feed(x)
        peak = np.max([f.bands for f in frames[len(frames) // 3:]], axis=0)
        assert peak[hot] > 0.8 and peak[cold] < 0.25, (freq, peak)
        tail = an.feed(np.zeros(sr, np.float32))
        assert max(tail[-1].bands) < 0.05
    x, _ = synth.drum_track(seconds=8)
    frames = Analyzer(sr).feed(x.astype(np.float32))
    b = np.array([f.bands for f in frames[len(frames) // 4:]])
    print("six bars on the drum track: average", np.round(b.mean(axis=0), 2), "peak", np.round(b.max(axis=0), 2))
    assert (b.max(axis=0) > 0.6).all() and (b.mean(axis=0) < 0.85).all() and b.min() >= 0 and b.max() <= 1     # every bar moves, none sits at the top


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"): fn(); print("ok", name)
    print("ALL DSP TESTS PASSED")
