"""Finds the beat, live, and calls each one slightly BEFORE it lands (by predicting it), so lights can hit on time.

Classical, no neural network:
  1. "Onset strength" arrives once per analysis hop: how much new energy just appeared across the spectrum.
  2. Tempo: the last ~6 s of onset strength is compared with itself shifted by every candidate beat length
     (autocorrelation, 80-160 BPM, leaning gently toward ~120). The best shift is the beat length.
  3. Phase: which offset, repeated every beat length, lines up with the most onset energy.
  4. A beat clock runs at that tempo and is nudged toward the measured phase a little at a time, so it
     doesn't jump around. Beats come from the clock, so they keep coming through a quiet bar.
  5. Confidence: how clearly periodic the music is. Below a threshold (ambient music, speech, silence) no
     beats are reported at all, rather than made-up ones.
The bar's "one" is guessed as the beat position (of four) that carries the most low-end energy over time.
"""
from collections import deque
import numpy as np

# The search covers one octave of tempo, so there is exactly one candidate per song and it can't flip between a
# tempo and its double. A 170 BPM song is therefore followed at 85. A slow song's candidate is its half-beat;
# whether to follow that or the true, slower beat is decided separately (see SLOW_ON in _retune).
MIN_BPM, MAX_BPM = 80.0, 160.0      # (the search itself stops just short of the slow end: see BeatTracker.lags)
SLOW_ON, SLOW_OFF = 1.35, 1.15       # evidence two steps apart vs one step apart: go to the slow beat above the
                                     # first, come back below the second. Measured: slow material holds 1.42 or more
                                     # (a 64 BPM metronome) up to 3+ (slow drums); normal-speed music stays under
                                     # 1.12, apart from a spike to 1.5 for a moment after a real clip changed tempo.
SLOW_VOTES_IN, SLOW_VOTES_OUT = 5, 3  # retunes in a row (about 0.35 s each) the evidence must hold: a spike can't do it
SLOWEST_BPM = 40.0
LEAD_HOPS = 3.0                      # beats are called this many hops early: measuring an onset lags the sound by ~30 ms
SUBDIV_FULL = 0.15                   # half-beat evidence at or above this counts as a clean subdivision
ONSET_FLOOR = 0.03                   # the rhythm signal must peak above this to mean anything (measured: real
                                     # onsets peak at 0.3-0.7 whatever the volume, a held note's "onsets" at 0.0007)
MIN_ONSETS_PER_SEC = 0.7             # fewer clear onsets than this in the history = no pulse to follow (ambient music)
HISTORY_SEC = 6.0
CONF_ON, CONF_OFF = 0.20, 0.12        # confidence needed to start reporting beats / below which they stop


class BeatTracker:
    def __init__(self, hops_per_sec):
        self.hps = hops_per_sec
        self.n = int(HISTORY_SEC * hops_per_sec)
        self.env = deque(maxlen=self.n)              # onset strength, one per hop
        self.low = deque(maxlen=self.n)              # low-end energy, one per hop (for finding the "one")
        self.hop = 0
        self.period = 0.0                            # beat length in hops (0 = unknown)
        self.base = 0.0                              # the beat length found inside the search range; period is this, or twice it
        self.slow = False                            # following a slow song at its true tempo (period = 2 x base)
        self.slow_votes = 0
        self.next_beat = 0.0                         # hop number of the next beat
        self.conf = 0.0
        self.activity = 0.0                          # clear onsets per second in the history
        self.active = False
        self.count = 0                               # beats reported so far
        self.bar = np.zeros(4)                       # low-end energy landing on each of four beat positions
        self.one = 0                                 # which of those four is the bar's "one"
        # Beat lengths to try, in hops: from the fastest tempo up to just short of DOUBLE that length. Stopping one
        # short matters: if a length and its double were both allowed, a song at the edge of the range could be
        # followed at either, and flip.
        l0 = int(round(hops_per_sec * 60 / MAX_BPM))
        self.lags = np.arange(l0, 2 * l0)
        self.votes = 0                               # retunes in a row that preferred a different tempo
        bpm = 60.0 * hops_per_sec / self.lags
        self.prior = np.exp(-0.5 * (np.log2(bpm / 120.0) / 0.9) ** 2)   # a gentle lean toward ~120

    @property
    def bpm(self):
        return 60.0 * self.hps / self.period if self.period > 0 and self.active else 0.0

    def reset(self):
        self.env.clear(); self.low.clear(); self.period = 0.0; self.base = 0.0; self.slow = False; self.slow_votes = 0; self.conf = 0.0; self.active = False; self.bar[:] = 0; self.votes = 0

    def step(self, onset, low_energy):
        """Call once per hop. Returns (beat, position): beat is True on the hop a beat lands; position 0-3 is
        its place in the bar (0 = the "one"). Returns (False, 0) while no steady beat is found."""
        self.hop += 1
        self.env.append(float(onset)); self.low.append(float(low_energy))
        if len(self.env) >= self.hps * 2.5 and self.hop % max(1, int(self.hps * 0.35)) == 0:
            self._retune()
        if not self.active or self.period <= 0: return False, 0
        if self.hop + LEAD_HOPS < self.next_beat: return False, 0
        self.next_beat += self.period
        self.count += 1
        k = self.count % 4
        e = np.fromiter(self.low, float)[-3:].mean() if len(self.low) >= 3 else 0.0
        self.bar *= 0.985; self.bar[k] += e                       # which position keeps getting the bass?
        best = int(np.argmax(self.bar))
        if self.bar[best] > 1.25 * self.bar[self.one]: self.one = best    # only move the "one" on clear evidence
        return True, (k - self.one) % 4

    # ---- tempo and phase from the recent onset history ----
    def _retune(self):
        x = np.fromiter(self.env, float)
        if float(x.max()) < ONSET_FLOOR:                           # nothing is starting anywhere: no rhythm to follow
            self.activity = 0.0; self.conf *= 0.5; self._gate(); return
        x = np.convolve(x, [0.25, 0.5, 0.25], mode="same")     # takes out any hop-to-hop flicker; a beat is many hops long
        x = x - x.mean()
        e0 = float(x @ x)
        if e0 <= 1e-12:
            self.conf *= 0.5; self._gate(); return
        # is there a pulse at all? count the clear onsets (local peaks well above the usual level)
        raw = x + 0.0
        med = float(np.median(np.abs(raw)))
        pk = (raw[1:-1] > raw[:-2]) & (raw[1:-1] >= raw[2:]) & (raw[1:-1] > 4.0 * med + 0.25 * float(raw.max()))
        self.activity = float(pk.sum()) / (len(x) / self.hps)
        norm = e0 / len(x)
        ac1 = np.array([float(x[l:] @ x[:-l]) / (len(x) - l) for l in self.lags]) / norm
        # A slow song (say 70 BPM) is followed at double time, and its drums may only land every SECOND one of
        # those beats. So a candidate also counts the evidence at twice its length, but for less than direct
        # evidence: with a fast song (172 BPM) a wrong length of one-and-a-half beats is "supported" by three
        # beats, and must lose to the directly supported two beats (86 BPM).
        ac2 = np.array([float(x[2 * l:] @ x[:-2 * l]) / (len(x) - 2 * l) if 2 * l < len(x) - 8 else 0.0 for l in self.lags]) / norm
        ac = np.maximum(ac1, 0.75 * ac2)
        # Tie-break. Some songs fit a wrong tempo two-thirds (or one-and-a-half times) the real one almost exactly
        # as well; a real clip at 144 BPM scored 0.79 at 144 and 0.78 at 95. What the real beat has and the false
        # one lacks is a clean subdivision: something (hi-hats, usually) ticking at half the beat length. On that
        # clip: strong at half of the 144 length, nearly nothing at half of the 95 length.
        # In that clip's first seconds the false tempo was even ahead on direct evidence (0.41 to 0.24), with only
        # the subdivision (0.05 to 0.22) pointing the right way. So a candidate with no subdivision is marked down
        # hard (to 40%), not just denied a bonus. If nothing in the music subdivides the beat at all (a bare kick
        # drum, a swung rhythm), every candidate is marked down alike and the direct evidence decides as before.
        half = np.array([self._ac_at(x, l / 2.0) for l in self.lags]) / norm
        score = ac * (0.4 + 0.6 * np.clip(half / SUBDIV_FULL, 0.0, 1.0)) * self.prior
        i = int(np.argmax(score))
        if self.base > 0:                                          # stay with the current tempo unless another is clearly better...
            cur = int(np.argmin(np.abs(self.lags - self.base)))
            near = slice(max(0, cur - 2), min(len(score), cur + 3))
            j = near.start + int(np.argmax(score[near]))
            if near.start <= i < near.stop or score[j] >= 0.9 * score[i]:
                i = j; self.votes = 0
            else:                                                  # ...and better twice running: one odd bar mustn't change the tempo
                self.votes += 1
                if self.votes < 2: i = j
                else: self.votes = 0
        # refine between whole hops (a parabola through the peak and its neighbours)
        lag = float(self.lags[i])
        if 0 < i < len(ac) - 1:
            a, b, c = ac[i - 1], ac[i], ac[i + 1]
            d = a - 2 * b + c
            if d < 0: lag += float(np.clip(0.5 * (a - c) / d, -0.5, 0.5))
        conf = float(max(0.0, ac[i])) if self.activity >= MIN_ONSETS_PER_SEC else 0.0
        self.conf += (conf - self.conf) * 0.5
        self._gate()
        new_tempo = self.base <= 0 or abs(lag - self.base) > 0.08 * self.base
        self.base = lag if new_tempo else self.base + (lag - self.base) * 0.3
        # Slow songs. The search range finds a pulse between 80 and 160 a minute; for a 64 BPM song that is the
        # half-beat. What gives a truly slow beat away: the strong hits come only every SECOND step of that pulse,
        # so the rhythm matches itself far better two steps apart than one. (A metronome at 64: 1.00 two steps
        # apart, 0.63 one step apart. A real 143 BPM clip: 0.74 against 0.79.) When that is clearly so for a couple
        # of seconds, the beat followed is the slow one, at its true tempo. Coming back needs clear evidence too, so it
        # doesn't hop between the two.
        one = max(1e-6, float(ac1[i]))
        two = self._ac_at(x, 2.0 * self.base) / norm
        want_slow = (two >= SLOW_ON * one) if not self.slow else (two > SLOW_OFF * one)
        if new_tempo: self.slow_votes = 0
        if want_slow != self.slow:
            self.slow_votes += 1
            if self.slow_votes >= (SLOW_VOTES_IN if want_slow else SLOW_VOTES_OUT): self.slow = want_slow; self.slow_votes = 0; new_tempo = True
        else:
            self.slow_votes = 0
        if 60.0 * self.hps / (2.0 * self.base) < SLOWEST_BPM: self.slow = False
        self.period = self.base * (2.0 if self.slow else 1.0)
        # phase: where, modulo the beat length, does the onset energy pile up? (recent hops count for more)
        t = np.arange(len(x)) + (self.hop - len(x) + 1)            # absolute hop number of each sample
        w = np.maximum(x, 0) * np.linspace(0.3, 1.0, len(x))
        # Fold the history onto one beat length and take the SHARPEST point, not the average: a drum hit is a tall
        # narrow spike, while a bass note that swells in just after the beat is low and wide and would drag an
        # average late.
        nb = max(4, int(round(self.period)))
        hist = np.bincount(((t % self.period) / self.period * nb).astype(int) % nb, weights=w, minlength=nb)
        hist = 0.25 * np.roll(hist, 1) + 0.5 * hist + 0.25 * np.roll(hist, -1)
        b = int(np.argmax(hist))
        a0, b0, c0 = hist[(b - 1) % nb], hist[b], hist[(b + 1) % nb]
        d0 = a0 - 2 * b0 + c0
        frac = float(np.clip(0.5 * (a0 - c0) / d0, -0.5, 0.5)) if d0 < 0 else 0.0
        phase = ((b + 0.5 + frac) / nb * self.period) % self.period         # beats fall at hop ≡ phase (mod period)
        target = self.hop + ((phase - self.hop) % self.period)              # the next such hop
        if new_tempo or self.next_beat < self.hop - self.period:
            self.next_beat = target
        else:                                                      # nudge the clock toward it, the short way round
            err = ((target - self.next_beat + self.period / 2) % self.period) - self.period / 2
            self.next_beat += float(np.clip(err * 0.5, -0.12 * self.period, 0.12 * self.period))
        while self.next_beat < self.hop - LEAD_HOPS: self.next_beat += self.period

    @staticmethod
    def _ac_at(x, lag):
        """Autocorrelation at a lag that may fall between whole hops."""
        lo = int(np.floor(lag)); fr = lag - lo
        if lo < 1 or lo + 1 >= len(x) - 8: return 0.0
        a = float(x[lo:] @ x[:-lo]) / (len(x) - lo)
        b = float(x[lo + 1:] @ x[:-(lo + 1)]) / (len(x) - lo - 1)
        return a * (1 - fr) + b * fr

    def _gate(self):
        if not self.active and self.conf >= CONF_ON: self.active = True; self.bar[:] = 0
        elif self.active and self.conf < CONF_OFF: self.active = False
