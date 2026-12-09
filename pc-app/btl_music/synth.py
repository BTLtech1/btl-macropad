"""Made-up tracks with known hit times: for testing the detector without any audio hardware, and for the
app's --demo mode (which plays one to the pad so you can check the link without playing music)."""
import numpy as np

SR = 48000


def _env(n, attack, decay, sr=SR):
    t = np.arange(n) / sr
    return np.minimum(1.0, t / max(attack, 1e-5)) * np.exp(-t / decay)


def kick(sr=SR):
    n = int(sr * 0.25); t = np.arange(n) / sr
    f = 45 + 75 * np.exp(-t / 0.03)                       # pitch drops from ~120 Hz to 45 Hz
    return np.sin(2 * np.pi * np.cumsum(f) / sr) * _env(n, 0.002, 0.07, sr)


def _noise(n, lo, hi, rng, sr=SR):
    spec = np.fft.rfft(rng.standard_normal(n)); f = np.fft.rfftfreq(n, 1 / sr)
    spec[(f < lo) | (f > hi)] = 0
    x = np.fft.irfft(spec, n)
    return x / (np.abs(x).max() + 1e-9)


def clap(rng, sr=SR):
    n = int(sr * 0.12)
    return _noise(n, 1200, 6000, rng, sr) * _env(n, 0.001, 0.03, sr)


def hat(rng, sr=SR):
    n = int(sr * 0.05)
    return _noise(n, 8000, 15000, rng, sr) * _env(n, 0.0005, 0.012, sr)


def tone(freq, dur, attack, decay, sr=SR, harmonics=(1, 0.5, 0.25)):
    n = int(sr * dur); t = np.arange(n) / sr
    x = sum(a * np.sin(2 * np.pi * freq * (k + 1) * t) for k, a in enumerate(harmonics))
    return x * _env(n, attack, decay, sr) / sum(harmonics)


def chord(freqs, dur, sr=SR, fade=0.6):
    n = int(sr * dur); t = np.arange(n) / sr
    x = sum(np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * 2 * f * t) for f in freqs) / len(freqs)
    edge = np.minimum(1.0, np.minimum(t, dur - t) / fade)   # slow fade in and out: no attack at all
    return x * edge


def mix(length_sec, events, sr=SR):
    out = np.zeros(int(sr * length_sec))
    for at, sound, gain in events:
        i = int(at * sr); j = min(len(out), i + len(sound))
        out[i:j] += sound[:j - i] * gain
    return out


def drum_track(seconds=16, bpm=120, seed=1, with_music=True):
    """Four-on-the-floor kick, claps on 2 and 4, hats on the off-beats, over a bass line and a held chord."""
    rng = np.random.default_rng(seed)
    beat = 60 / bpm
    ev, truth = [], {"kick": [], "clap": [], "hat": []}
    t = 1.0
    b = 0
    while t < seconds - 1:
        ev.append((t, kick(), 0.9)); truth["kick"].append(t)
        if b % 2 == 1: ev.append((t, clap(rng), 0.5)); truth["clap"].append(t)
        ev.append((t + beat / 2, hat(rng), 0.25)); truth["hat"].append(t + beat / 2)
        t += beat; b += 1
    if with_music:
        notes = [55, 55, 65.4, 49]                          # a bass line: long notes with soft starts
        for k in range(int(seconds / 2)):
            ev.append((k * 2.0 + 0.13, tone(notes[k % 4], 1.9, 0.06, 1.2), 0.35))
        ev.append((0, chord([220, 277.2, 329.6], seconds), 0.2))
    return mix(seconds, ev), truth


def ambient_track(seconds=24, seed=2):
    """No drums: a slow pad whose chord changes every 6 s, a few soft plucked notes, and a swell near the end."""
    rng = np.random.default_rng(seed)
    chords = [[220, 277.2, 329.6], [174.6, 220, 261.6], [196, 246.9, 293.7], [146.8, 185, 220]]   # A, F, G, D
    ev, truth = [], {"change": [], "note": []}
    for k in range(int(seconds / 6)):
        ev.append((k * 6.0, chord(chords[k % 4], 6.6, fade=0.8), 0.3))
        if k: truth["change"].append(k * 6.0)
    for at, f in [(2.0, 523.3), (3.5, 659.3), (8.2, 440.0), (10.0, 523.3), (15.1, 587.3), (16.4, 740.0)]:
        ev.append((at, tone(f, 1.2, 0.012, 0.45), 0.22)); truth["note"].append(at)
    x = mix(seconds, ev)
    t = np.arange(len(x)) / SR
    x *= 1.0 + 1.5 * np.clip((t - (seconds - 6)) / 3.0, 0, 1)    # the last 6 s: it swells to 2.5x over 3 s
    x += rng.standard_normal(len(x)) * 0.0005                     # a little hiss, like a real recording
    return x, truth
