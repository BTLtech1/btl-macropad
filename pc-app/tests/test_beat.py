"""The beat tracker, run through the whole detector on made-up tracks of known tempo."""
import os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from btl_music.dsp import Analyzer, HOP
from btl_music import synth

SR = synth.SR


def beats_of(x, sr=SR, block=1024):
    a = Analyzer(sr); out = []; n = 0; bpm = 0.0
    for i in range(0, len(x), block):
        for f in a.feed(x[i:i + block]):
            n += 1
            if f.beat: out.append((n * HOP / sr, f.beat_pos))
            bpm = f.bpm
    return out, bpm, a


def test_follows_the_beat_at_any_tempo():
    for bpm in (84, 100, 120, 128, 150, 158):
        x, truth = synth.drum_track(seconds=24, bpm=bpm)
        beats, got_bpm, _ = beats_of(x)
        kicks = np.array(truth["kick"])                              # this track has a kick on every beat
        late = [t for t, _ in beats if 9 < t < kicks[-1] + 0.1]
        want = int(((kicks > 9) & (kicks < kicks[-1] + 0.1)).sum())
        err = np.array([t - kicks[np.argmin(abs(kicks - t))] for t in late]) * 1000
        print(f"{bpm} BPM: follows at {got_bpm:.1f}, {len(late)}/{want} beats, off by {err.mean():+.0f} ms on average, {abs(err).max():.0f} ms at worst")
        assert abs(got_bpm - bpm) < 1.5, bpm
        assert abs(len(late) - want) <= 1, bpm                        # one beat per beat: no doubles, none dropped
        assert abs(err).max() < 45 and -30 < err.mean() < 15, bpm     # on the beat, if anything a touch early
        assert beats[0][0] < 8.0, bpm                                 # it locks on within a few seconds


def test_the_one_comes_round_every_four_beats():
    x, truth = synth.drum_track(seconds=30, bpm=120)
    beats, _, _ = beats_of(x)
    pos = [p for t, p in beats if 12 < t < 28]
    assert all((b - a) % 4 == 1 for a, b in zip(pos, pos[1:])), pos   # 0 1 2 3 0 1 2 3 ...
    assert set(pos) == {0, 1, 2, 3}


def test_slow_and_fast_songs():
    x, truth = synth.drum_track(seconds=30, bpm=70)                  # slow: followed at its true tempo, on the kicks
    beats, got, _ = beats_of(x); print("70 BPM track followed at", round(got, 1)); assert abs(got - 70) < 1.5
    kicks = np.array(truth["kick"]); late = [t for t, _ in beats if 12 < t < kicks[-1] + 0.1]
    err = np.array([t - kicks[np.argmin(abs(kicks - t))] for t in late]) * 1000
    want = int(((kicks > 12) & (kicks < kicks[-1] + 0.1)).sum())
    print(f"  {len(late)}/{want} beats after 12 s, worst {abs(err).max():.0f} ms from a kick")
    assert abs(len(late) - want) <= 1 and abs(err).max() < 45
    x, _ = synth.drum_track(seconds=24, bpm=172)                     # fast: followed at half time
    _, got, _ = beats_of(x); print("172 BPM track followed at", round(got, 1)); assert abs(got - 86) < 3


def test_a_two_thirds_impostor_tempo_loses_to_the_real_one():
    """Modelled on a real clip (143 BPM) that the first tracker followed at 95: a three-beat figure repeating
    over a steady beat fits a tempo two-thirds as fast almost as well. What the real beat has is a clean half-beat
    tick; the impostor has nothing at half its length."""
    rng = np.random.default_rng(4)
    bpm = 143.0; beat = 60 / bpm; ev = []; truth = []
    t = 1.0; k = 0
    while t < 23:
        truth.append(t)
        ev.append((t, synth.tone(180, 0.12, 0.003, 0.05), 0.35))                 # a soft thud on every beat (no sub-bass)
        ev.append((t + beat / 2, synth.hat(rng), 0.3))                           # hi-hat on every half beat
        ev.append((t, synth.hat(rng), 0.2))
        if k % 3 == 0: ev.append((t, synth.clap(rng), 0.6))                      # a loud accent every THREE beats: the impostor's evidence
        if k % 3 == 0: ev.append((t + 1.5 * beat, synth.clap(rng), 0.6))         # ...and again one and a half beats later
        t += beat; k += 1
    x = synth.mix(24, ev) + synth.mix(24, [(0, synth.chord([220, 277.2, 329.6], 24), 0.25)])
    beats, got, _ = beats_of(x)
    late = [b for b, _ in beats if 10 < b < 22]
    truth = np.array(truth); err = np.array([b - truth[np.argmin(abs(truth - b))] for b in late]) * 1000
    print(f"three-beat accents over 143 BPM: followed at {got:.1f}, {len(late)} beats in 12 s, worst {abs(err).max():.0f} ms off")
    assert abs(got - 143) < 2 and abs(len(late) - 12 / beat) <= 1.5 and abs(err).max() < 45


def _metronome(b0, b1, seconds):
    """A click on every beat with softer ticks on the quarter-beats, and true digital silence in between."""
    ev, t, clicks = [], 1.0, []
    while t < seconds - 1:
        bl = 60 / (b0 + (b1 - b0) * (t / seconds)); clicks.append(t)
        ev.append((t, synth.tone(1000, 0.05, 0.001, 0.015), 0.6))
        for k in (1, 2, 3): ev.append((t + k * bl / 4, synth.tone(1600, 0.03, 0.001, 0.01), 0.25))
        t += bl
    return synth.mix(seconds, ev), np.array(clicks)


def test_a_sparse_metronome_with_silence_between_the_clicks():
    """Beats are called slightly early, so on a metronome every one of them falls in the silence just before a
    click. They used to be thrown away there (found with a metronome video: no beats at all)."""
    for b0, b1, secs, ratio in ((64, 64, 30, 1.0), (60, 70, 40, 1.0), (100, 110, 40, 1.0), (120, 140, 40, 1.0)):
        x, clicks = _metronome(b0, b1, secs)
        beats, bpm, _ = beats_of(x)
        late = [t for t, _ in beats if 12 < t < clicks[-1]]
        grid = clicks                                                                  # one beat per click, slow tempos included
        err = np.array([abs(grid - t).min() for t in late]) * 1000
        want = int(((clicks > 12) & (clicks < clicks[-1])).sum()) * ratio
        print(f"metronome {b0}-{b1} BPM: {len(late)} beats after 12 s (about {want:.0f} expected), 90% within {np.percentile(err, 90):.0f} ms, ends showing {bpm:.0f}")
        assert len(late) > 0.8 * want and len(late) < 1.15 * want, (b0, b1)
        assert np.percentile(err, 90) < 40, (b0, b1)
        assert abs(bpm / b1 - ratio) < 0.08 * ratio, (b0, b1)                          # a rising tempo is followed, a few percent behind


def test_no_beat_is_invented():
    x, _ = synth.ambient_track()
    beats, bpm, _ = beats_of(x); assert not beats and bpm == 0        # calm music with no pulse
    rng = np.random.default_rng(1)
    beats, bpm, _ = beats_of(rng.standard_normal(SR * 10) * 0.2); assert not beats and bpm == 0     # steady noise
    t = np.arange(SR * 8) / SR
    beats, bpm, _ = beats_of(np.sin(2 * np.pi * 220 * t) * 0.5); assert not beats                     # one held note
    beats, bpm, _ = beats_of(np.zeros(SR * 5)); assert not beats and bpm == 0                         # silence


def test_the_beat_survives_a_quiet_bar_and_stops_when_the_music_does():
    x, truth = synth.drum_track(seconds=20, bpm=120)
    gap = x.copy(); gap[int(10.0 * SR):int(12.0 * SR)] *= 0.02                                      # a breakdown: two seconds almost silent
    beats, _, _ = beats_of(gap)
    inside = [t for t, _ in beats if 10.1 < t < 11.9]
    after = [t for t, _ in beats if 13 < t < 18]
    kicks = np.array(truth["kick"])
    err = np.array([t - kicks[np.argmin(abs(kicks - t))] for t in after]) * 1000
    print(f"through a 2 s breakdown: {len(inside)} beats kept coming, back in step afterwards within {abs(err).max():.0f} ms")
    assert 3 <= len(inside) <= 5 and abs(err).max() < 45
    stop = np.concatenate([x[:int(12 * SR)], np.zeros(SR * 8)])                                     # the song ends
    beats, bpm, _ = beats_of(stop)
    assert not [t for t, _ in beats if t > 16.5] and bpm == 0                                        # the beat lamp goes dark within a few seconds


def test_a_new_song_at_a_new_tempo_is_picked_up():
    a, _ = synth.drum_track(seconds=16, bpm=100); b, tb = synth.drum_track(seconds=20, bpm=140)
    x = np.concatenate([a, b]); beats, bpm, _ = beats_of(x)
    kicks = np.array(tb["kick"]) + 16
    late = [t for t, _ in beats if 26 < t < kicks[-1]]
    err = np.array([t - kicks[np.argmin(abs(kicks - t))] for t in late]) * 1000
    print(f"after a change from 100 to 140 BPM: following at {bpm:.1f}, worst {abs(err).max():.0f} ms")
    assert abs(bpm - 140) < 2 and abs(err).max() < 45


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"): fn(); print("ok", name)
    print("ALL BEAT TESTS PASSED")
