"""What's happening in the music, worked out from the raw sound.

Feed mono samples in; get one Frame back per HOP samples (about 94 a second at 48 kHz). Each frame says:

  kick, clap, hat   a drum hit landed in this frame (strength 0-1, 0 = none): low thump, mid crack, high tick
  note              a soft note began (piano, guitar, voice) with no drum behind it
  change            the harmony shifted (a chord change): the main "event" in calm music
  swell             -1..1, the overall level slowly falling / rising
  volume, bass, mid, high   smoothed levels 0-1, levelled automatically so quiet and loud tracks both fill the range
  hue               0-255, a colour for the current chord (neighbouring chords get neighbouring colours)

How: a short FFT (1024 samples) every hop gives the energy in a few bands. A hit is a sudden rise in a
band's log-energy ("spectral flux") that stands out from that band's last second or so, and is a local
peak. Harmony comes from a longer FFT (4096) folded into the 12 pitch classes; a chord change is when the
last third of a second stops resembling the last few seconds.

Everything here is plain numpy with no audio device, so it's tested on synthetic tracks (tests/test_dsp.py).
"""
from collections import deque
from dataclasses import dataclass
import numpy as np
from .beat import BeatTracker

N = 1024          # short window: drums
HOP = 512
N2 = 4096         # long window: pitch
EVERY2 = 4        # the long FFT runs once per this many hops
CLAP_JUMP = 1.6   # the clap range's total energy must rise to at least this many times its recent average
KCLAP = 1.6       # how far above the clap range's recent background a jump must be


@dataclass
class Frame:
    kick: float = 0.0
    clap: float = 0.0
    hat: float = 0.0
    note: float = 0.0
    change: float = 0.0
    swell: float = 0.0
    volume: float = 0.0
    bass: float = 0.0
    mid: float = 0.0
    high: float = 0.0
    bands: tuple = (0.0, 0.0, 0.0, 0.0, 0.0, 0.0)   # six levels 0-1 from bass to treble, each against its own recent loudest (for level bars)
    hue: int = 0
    silent: bool = True
    beat: bool = False        # a beat lands now (called slightly ahead of time by the beat tracker)
    beat_pos: int = 0         # its place in the bar: 0 = the "one", then 1, 2, 3
    bpm: float = 0.0          # 0 = no steady beat found (calm music, speech, silence)


class _Onset:
    """Picks the peaks out of one band's flux: above what's usual for that band lately, and a local maximum."""

    def __init__(self, hops_per_sec, floor, gap_sec, k=1.6, rel=0.3):
        self.hist = deque(maxlen=max(8, int(hops_per_sec * 0.9)))
        self.floor, self.k = floor, k
        self.rel = rel                 # a hit must be at least this fraction of the band's typical recent hit
        self.hits = deque(maxlen=5)    # (hop number, flux) of the last few hits
        self.keep_hops = int(hops_per_sec * 6)
        self.n = 0
        self.gap = max(1, int(round(gap_sec * hops_per_sec)))
        self.prev_e = [0.0, 0.0]
        self.f1 = self.f2 = 0.0        # flux one and two hops ago
        self.th1 = 1e9                 # threshold as it stood one hop ago
        self.since = 10 ** 6

    def step(self, e, sens=1.0):
        """e = this hop's log-energy. Returns the strength (0-1) of a hit that peaked ONE HOP AGO, or 0."""
        flux = max(0.0, e - max(self.prev_e))
        self.prev_e = [self.prev_e[1], e]
        return self.pick(flux, sens)

    def pick(self, flux, sens=1.0):
        """Same, for a flux worked out elsewhere."""
        out = 0.0
        self.since += 1
        self.n += 1
        while self.hits and self.n - self.hits[0][0] > self.keep_hops: self.hits.popleft()
        # "typical" = the median of the last few hits, once there are three: one freak (a track starting from
        # silence) can't then shut out the normal hits that follow it
        usual = float(np.median([f for _, f in self.hits])) if len(self.hits) >= 3 else 0.0
        if self.f1 > self.th1 and self.f1 > usual * self.rel and self.f1 >= flux and self.f1 > self.f2 and self.since >= self.gap:
            self.hits.append((self.n, self.f1))
            out = float(min(1.0, 0.25 + 0.75 * (self.f1 - self.th1) / (self.th1 * 2 + 1e-6)))
            self.since = 0
        h = np.fromiter(self.hist, float) if self.hist else np.zeros(1)
        th = (float(np.median(h)) * 1.5 + float(h.mean()) * 0.5) * self.k + self.floor
        self.hist.append(flux)
        self.f2, self.f1, self.th1 = self.f1, flux, th / max(0.25, sens)
        return out


class Analyzer:
    def __init__(self, sr=48000, sensitivity=1.0):
        self.sr = sr
        self.sens = sensitivity                    # 1 = normal; higher picks up fainter hits
        self.hps = sr / HOP
        self.buf = np.zeros(N2, np.float32)        # the last N2 samples
        self.pending = np.zeros(0, np.float32)
        self.win = np.hanning(N).astype(np.float32)
        self.win2 = np.hanning(N2).astype(np.float32)
        f = np.fft.rfftfreq(N, 1 / sr)
        band = lambda lo, hi: (f >= lo) & (f < hi)
        self.i_kick, self.i_low = band(35, 115), band(35, 250)
        self.i_mid, self.i_clap = band(250, 2000), band(1500, 6000)
        self.i_hat, self.i_high = band(7000, 16000), band(2000, 16000)
        # the six level bars: sub-bass, bass, low mids, mids, presence, treble
        self.i_bars = [band(lo, hi) for lo, hi in ((35, 90), (90, 250), (250, 700), (700, 2000), (2000, 6000), (6000, 16000))]
        self.bar_ref = np.full(6, 1e-9)            # each bar's own recent loudest moment
        self.bars = np.zeros(6)
        # the beat tracker's rhythm signal: rises in four wide bands, the low end counting most (so hi-hats on the
        # off-beats can't pass for the beat)
        # (24 bands from 50 Hz to 12 kHz, evenly spaced by pitch. A real clip showed why a few fixed bands leaning on
        # the sub-bass aren't enough: it had 3% of its energy under 120 Hz and its drums spread from 120 Hz up.)
        edges = np.geomspace(50.0, 12000.0, 25)
        self.beat_bands = [band(lo, hi) for lo, hi in zip(edges[:-1], edges[1:])]
        self.beat_bands = [m for m in self.beat_bands if m.any()]
        self.beat_w = np.linspace(1.0, 0.5, len(self.beat_bands))
        self.beat_w /= self.beat_w.sum()
        self.beat_prev = np.zeros((2, len(self.beat_bands)))   # the last two hops (a rise must beat both: see _hop)
        self.beat = BeatTracker(self.hps)
        self.on_kick = _Onset(self.hps, 0.50, 0.16, rel=0.45)
        self.on_clap = _Onset(self.hps, 0.07, 0.09, k=KCLAP, rel=0.35)
        self.clap_prev = [np.zeros(int(self.i_clap.sum())), np.zeros(int(self.i_clap.sum()))]
        self.kick_share_prev = 0.0
        self.clap_avg = 0.0                        # the clap range's energy, averaged over the last ~0.3 s
        self.on_hat = _Onset(self.hps, 0.45, 0.05, rel=0.25)
        self.on_note = _Onset(self.hps, 0.012, 0.12, k=2.0, rel=0.3)
        self.i_note = band(250, 4000)
        self.note_prev = [np.zeros(int(self.i_note.sum())), np.zeros(int(self.i_note.sum()))]
        # each band is measured against its own recent loudest moment, so quiet hats in a bass-heavy mix still
        # register; the floor (a fraction of the whole mix) stops an empty band's hiss being blown up into "hits"
        self.band_ref = np.full(4, 1e-9)           # kick, clap, hat, mid
        # (measured: claps ~2e-2 of the mix and a kick's click up there ~1e-5; hats ~5e-3 and a note's leakage ~4e-6)
        self.band_floor = np.array([2e-2, 2e-3, 3e-4, 1e-3])
        self.warm = 0                              # hops of sound since the last silence
        f2 = np.fft.rfftfreq(N2, 1 / sr)
        self.i_tone = (f2 >= 130) & (f2 < 2100)
        self.pc = (np.round(12 * np.log2(np.maximum(f2[self.i_tone], 1) / 440.0)).astype(int)) % 12
        self.cs = np.zeros(12)                     # chroma, last ~1/3 s
        self.cl = np.zeros(12)                     # chroma, last few seconds
        self.since_change = 10 ** 6
        self.hop_n = 0
        self.ref = 1e-7                            # running "loud" reference for auto-levelling (total energy)
        self.vol_fast = 0.0
        self.db_fast = self.db_slow = None         # raw loudness in dB, quick and slow averages (for swells)
        self.lv = np.zeros(3)                      # bass, mid, high (smoothed)
        self.hue = 0.0
        self.quiet_hops = 0

    # ---- public ----
    def feed(self, samples):
        """samples: mono float array (-1..1), any length. Returns a list of Frames, one per hop."""
        self.pending = np.concatenate([self.pending, np.asarray(samples, np.float32)])
        out = []
        while len(self.pending) >= HOP:
            chunk, self.pending = self.pending[:HOP], self.pending[HOP:]
            self.buf = np.concatenate([self.buf[HOP:], chunk])
            out.append(self._hop())
        return out

    # ---- one hop ----
    def _hop(self):
        fr = Frame()
        self.hop_n += 1
        pw = np.abs(np.fft.rfft(self.buf[-N:] * self.win)) ** 2
        total = float(pw.sum())
        # auto-level: the reference follows loud passages quickly and forgets them over ~10 s
        self.ref = max(self.ref * (1 - 1 / (self.hps * 10)), total, 1e-7)
        if total < 1e-6:                           # digital silence (nothing playing)
            self.quiet_hops += 1
            self.vol_fast *= 0.9
            self.lv *= 0.9
            self.bars *= 0.9; fr.bands = tuple(float(v) for v in self.bars)
            # the beat clock keeps running through a gap between sounds: a beat due now is still a beat
            fr.beat, fr.beat_pos = self.beat.step(0.0, 0.0); fr.bpm = self.beat.bpm
            self.beat_prev[:] = 0
            if self.quiet_hops > self.hps * 3:      # a long silence: forget the old levels, and warm up again when sound returns
                self.beat.reset(); fr.beat = False; fr.bpm = 0.0
                self.ref = 1e-7; self.band_ref[:] = 1e-9; self.bar_ref[:] = 1e-9; self.warm = 0
            fr.volume = float(self.vol_fast); fr.hue = int(self.hue) & 255
            for o in (self.on_kick, self.on_hat): o.step(0.0)
            self.on_clap.pick(0.0); self.clap_prev = [np.zeros_like(self.clap_prev[0]), np.zeros_like(self.clap_prev[0])]
            self.on_note.pick(0.0); self.note_prev = [np.zeros_like(self.note_prev[0]), np.zeros_like(self.note_prev[0])]
            return fr
        self.quiet_hops = 0
        self.warm += 1
        fr.silent = False
        be = np.array([pw[self.i_kick].sum(), pw[self.i_clap].sum(), pw[self.i_hat].sum(), pw[self.i_mid].sum()])
        self.band_ref = np.maximum(np.maximum(self.band_ref * (1 - 1 / (self.hps * 10)), be), self.ref * self.band_floor)
        le = np.log1p(100.0 * be / self.band_ref)
        # Kick: a sudden rise in the lows that actually carries a real share of the sound (measured: real kicks
        # hold 14-90% of the energy down there at the hit, a wobble in an empty low end under 0.2%)
        share = float(be[0] / total)
        kick = self.on_kick.step(float(le[0]), self.sens)
        if kick and max(share, self.kick_share_prev) < 0.08: kick = 0.0
        self.kick_share_prev = share
        # Clap / snare: noise, so much of the 1.5-6 kHz range jumps at once; a soft note lands up there only as a
        # few narrow peaks. "spread" is how evenly the rise is shared between the bins (1 = all, near 0 = a few).
        # Measured: claps over a sparse backing 0.67-0.93, but over a busy mix (voices, guitars, cymbals already
        # filling the range) only 0.25-0.52, with soft notes at 0.05-0.18. So spread is just a loose gate, and what
        # decides is the size of the jump against that range's last second (the _Onset threshold): in a busy mix
        # claps rise 0.12-0.37 where everything else stays under 0.16.
        mc = np.log1p(30.0 * np.sqrt(pw[self.i_clap] / self.band_ref[1]))
        dc = np.maximum(0.0, mc - np.maximum(self.clap_prev[0], self.clap_prev[1]))
        self.clap_prev = [self.clap_prev[1], mc]
        spread = float(dc.sum() ** 2 / (len(dc) * float((dc ** 2).sum()) + 1e-20))
        crise = float(dc.mean())
        # ...and the range's TOTAL energy must jump too. In steady noise (applause, a long cymbal crash) single
        # frequencies flicker up and down constantly, but the total barely moves; a clap lifts it.
        jump = float(be[1]) / (self.clap_avg + 1e-12)
        self.clap_avg += (float(be[1]) - self.clap_avg) * (1 / (self.hps * 0.3))
        clap = self.on_clap.pick(crise if spread >= 0.22 and jump >= CLAP_JUMP else 0.0, self.sens)
        # (the hit just reported peaked one hop ago: its size is the last entry in the detector's memory)
        if clap and kick and self.on_clap.hits and self.on_clap.hits[-1][1] < 0.35: clap = 0.0   # a kick's own click up there, not a clap on top of it
        hat = self.on_hat.step(float(le[2]), self.sens)
        # Notes: each frequency on its own. A new note puts energy where there was none; a held chord only wobbles
        # where it already is. So: per-bin rise in log-magnitude over the last two hops, averaged over the mids.
        m = np.log1p(30.0 * np.sqrt(pw[self.i_note] / self.band_ref[3]))
        nflux = float(np.maximum(0.0, m - np.maximum(self.note_prev[0], self.note_prev[1])).mean())
        self.note_prev = [self.note_prev[1], m]
        note = self.on_note.pick(nflux, self.sens)
        if clap or kick: note = 0.0                # a drum's own mid-range crack isn't a note
        if self.warm < self.hps * 0.15:            # sound has only just started: everything "rises", nothing is a hit yet
            kick = clap = hat = note = 0.0
        fr.kick, fr.clap, fr.hat, fr.note = kick, clap, hat, note
        # levels: quick to rise, about a quarter second to fall
        lv = np.sqrt(np.array([pw[self.i_low].sum(), pw[self.i_mid].sum(), pw[self.i_high].sum()]) / self.ref)
        lv = np.minimum(1.0, lv * np.array([1.0, 1.6, 3.0]))        # highs carry far less energy; lift them into range
        fall = 1 - 1 / (self.hps * 0.25)
        self.lv = np.maximum(lv, self.lv * fall)
        fr.bass, fr.mid, fr.high = (float(v) for v in self.lv)
        # The six bars. Each is measured against its own loudest moment of the last several seconds, so the treble
        # bar moves as much as the bass bar even though it carries a fraction of the energy. That loudest moment
        # can't sink below a small share of the whole sound's level, or a band with nothing in it would show hiss.
        be6 = np.sqrt(np.array([pw[i].sum() for i in self.i_bars]))
        self.bar_ref = np.maximum(np.maximum(be6, self.bar_ref * (1 - 1 / (self.hps * 8))), 0.04 * np.sqrt(self.ref))
        b6 = np.minimum(1.0, be6 / self.bar_ref) ** 1.3          # a little contrast: quiet stays low
        self.bars = np.maximum(b6, self.bars * fall)
        fr.bands = tuple(float(v) for v in self.bars)
        vol = min(1.0, float(np.sqrt(total / self.ref)))
        self.vol_fast += (vol - self.vol_fast) * (1 / (self.hps * 0.15))
        fr.volume = float(self.vol_fast)
        # Swell: is it getting louder or quieter over a second or two? Measured on the raw loudness (in dB), not the
        # auto-levelled volume, because the levelling follows a rise so fast that it would hide it. 6 dB = full scale.
        db = 10.0 * np.log10(total)
        if self.db_fast is None or self.warm < self.hps * 1.0:
            # the first second after silence is the track fading in, not a swell: follow it, report nothing
            self.db_fast = self.db_slow = db if self.db_fast is None or self.warm < 2 else self.db_fast + (db - self.db_fast) * (1 / (self.hps * 0.2))
        else:
            self.db_fast += (db - self.db_fast) * (1 / (self.hps * 1.0))     # a second: one note or drum hit barely moves it
            self.db_slow += (db - self.db_slow) * (1 / (self.hps * 4.0))
            self.db_slow = float(np.clip(self.db_slow, self.db_fast - 9.0, self.db_fast + 9.0))   # never stuck for long after a big jump
        fr.swell = float(np.clip((self.db_fast - self.db_slow) / 6.0, -1, 1))
        if self.hop_n % EVERY2 == 0: fr.change = self._harmony()
        be4 = np.array([np.log1p(100.0 * pw[m].sum() / self.ref) for m in self.beat_bands])
        # A rise counts only against the HIGHER of the last two hops. Two sustained notes close in pitch beat against
        # each other, and in a narrow band that shows up as a flicker from one hop to the next; measured against
        # just the previous hop, every flicker would look like an onset.
        onset = float((np.maximum(0.0, be4 - self.beat_prev.max(axis=0)) * self.beat_w).sum())
        self.beat_prev = np.vstack([self.beat_prev[1], be4])
        fr.beat, fr.beat_pos = self.beat.step(onset, float(be[0] / self.ref))
        fr.bpm = self.beat.bpm
        fr.hue = int(self.hue) & 255
        return fr

    def _harmony(self):
        mag = np.abs(np.fft.rfft(self.buf * self.win2))[self.i_tone] ** 2
        c = np.bincount(self.pc, weights=mag, minlength=12)
        s = c.sum()
        if s <= 0: return 0.0
        c = c / s
        rate = self.hps / EVERY2
        self.cs += (c - self.cs) * min(1.0, 1 / (rate * 0.35))
        self.since_change += 1
        nov = 0.0
        if self.cl.sum() > 0:
            nov = 1.0 - float(self.cs @ self.cl) / (np.linalg.norm(self.cs) * np.linalg.norm(self.cl) + 1e-12)
        out = 0.0
        # 0.16: on test tracks real chord changes score 0.2-0.33, steady chords with notes over them under 0.08
        if nov > 0.16 / max(0.25, self.sens) and self.since_change > rate * 0.8:
            out = float(min(1.0, nov * 1.6))
            self.since_change = 0
            self.cl = self.cs.copy()               # the new chord is now "what it's been lately"
        else:
            self.cl += (self.cs - self.cl) * min(1.0, 1 / (rate * 3.0))
        # a colour for the chord: strongest pitch class, laid out by fifths so related chords sit close together
        top = int(np.argmax(self.cs))
        target = ((top * 7) % 12) * 256.0 / 12.0
        d = ((target - self.hue + 128) % 256) - 128
        self.hue = (self.hue + d * min(1.0, 1 / (rate * 0.6))) % 256
        return out
