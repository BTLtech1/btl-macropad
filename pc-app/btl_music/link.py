"""The message BTL Music sends to the pad, about 47 times a second, as a UDP broadcast on port 21555.

27 bytes:
   0-3  "BTLM"
   4    version (1)
   5    packet counter (wraps)
   6    event counter: goes up by one each time a new hit/note/change is reported (wraps)
   7-11 kick, clap, hat, note, change: strengths 1-255 of the hits in the LATEST event (0 = that kind didn't happen)
  12-15 volume, bass, mid, high: levels 0-255
  16    hue: 0-255, a colour for the current chord
  17    swell: 128 = steady, above = getting louder, below = getting quieter
  18    beat counter: goes up by one on every beat (wraps)
  19    the latest beat's place in the bar (0 = the "one", 1-3), plus 128 while a steady beat is being followed
  20    tempo in beats per minute (0 = none)
  21-26 six levels 0-255 from bass to treble, each against its own recent loudest (for the Music bars mode)
  27    how many lights the app itself is playing on right now (0-4), then 4 bytes of IPv4 address for each.
        A pad whose own toy is on one of those lights steps aside, so the two never draw over each other.

Bytes 18-20 were added in app 0.2.0 21-26 in 0.4.0 and 27 on in 0.6.0; a pad that only knows the earlier ones ignores the rest.

The latest event is repeated in every packet until the next one, and the pad acts only when the event counter
changes. So a lost packet can't lose a hit, and a repeated one can't play it twice.
"""
import socket, struct

PORT = 21555
MAGIC = b"BTLM"
VERSION = 1
SIZE = 28            # with no lights listed
SIZE_BANDS = 27      # before the list of lights
SIZE_BEAT = 21       # before the six bands
SIZE_V0 = 18            # before the beat fields
EVENTS = ("kick", "clap", "hat", "note", "change")


def _b(v):
    return max(0, min(255, int(round(v * 255))))


class Packer:
    """Folds analysis frames into packets. Call add() for every frame, pack() whenever a packet is due."""

    def __init__(self):
        self.seq = 0
        self.evseq = 0
        self.last_event = [0, 0, 0, 0, 0]
        self.pending = [0.0] * 5          # strongest of each kind since the last packet
        self.beatseq = 0
        self.beat_pos = 0
        self.frame = None
        self.driving = []                 # IPv4 addresses (as text) of the lights the app is playing on itself

    def add(self, frame):
        self.frame = frame
        for i, k in enumerate(EVENTS):
            self.pending[i] = max(self.pending[i], getattr(frame, k))
        if frame.beat:
            self.beatseq = (self.beatseq + 1) & 255; self.beat_pos = frame.beat_pos & 3

    def _driving(self):
        out = []
        for a in self.driving[:4]:
            try: out.append(socket.inet_aton(a))
            except OSError: pass
        return bytes((len(out),)) + b"".join(out)

    def pack(self):
        f = self.frame
        if f is None: return None
        if any(v > 0 for v in self.pending):
            self.evseq = (self.evseq + 1) & 255
            self.last_event = [max(1, _b(v)) if v > 0 else 0 for v in self.pending]
            self.pending = [0.0] * 5
        self.seq = (self.seq + 1) & 255
        swell = max(0, min(255, int(round(128 + f.swell * 127))))
        bpm = max(0, min(255, int(round(f.bpm))))
        return MAGIC + struct.pack("<BBB5B4BBB3B6B", VERSION, self.seq, self.evseq, *self.last_event,
                                   _b(f.volume), _b(f.bass), _b(f.mid), _b(f.high), f.hue & 255, swell,
                                   self.beatseq, self.beat_pos | (128 if bpm else 0), bpm, *(_b(v) for v in f.bands)) + self._driving()


def unpack(data):
    """For tests and tools: the packet as a dict, or None if it isn't one of ours."""
    if len(data) < SIZE_V0 or data[:4] != MAGIC or data[4] != VERSION: return None
    v = struct.unpack("<BBB5B4BBB", data[4:SIZE_V0])
    d = {"seq": v[1], "evseq": v[2], "volume": v[8], "bass": v[9], "mid": v[10], "high": v[11], "hue": v[12], "swell": v[13] - 128}
    d.update({k: v[3 + i] for i, k in enumerate(EVENTS)})
    if len(data) >= SIZE_BANDS: d["bands"] = list(data[21:27])
    if len(data) >= SIZE: d["driving"] = [socket.inet_ntoa(data[28 + 4 * i:32 + 4 * i]) for i in range(min(4, data[27])) if len(data) >= 32 + 4 * i]
    if len(data) >= SIZE_BEAT: d.update({"beatseq": data[18], "beat_pos": data[19] & 3, "beat_on": bool(data[19] & 128), "bpm": data[20]})
    return d
