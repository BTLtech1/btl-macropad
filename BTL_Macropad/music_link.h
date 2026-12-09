// The message the BTL Music app (pc-app/) broadcasts on the network about 47 times a second, describing
// the music the computer is playing. Pure parsing, no Arduino: tested on a PC (tests/test_music.cpp).
// The format is documented in pc-app/btl_music/link.py: keep the two in step.
#pragma once
#include <stdint.h>
#include <string.h>

namespace music {

const uint16_t PORT = 21555;
const int SIZE = 18;        // the part every version of the app sends
const int SIZE_BEAT = 21;   // with the beat fields (app 0.2.0 on)
const int SIZE_BANDS = 27;  // with six level bands, bass to treble (app 0.4.0 on)
const int MAX_DRIVING = 4;  // from byte 27 (app 0.6.0 on): a count, then that many IPv4 addresses of lights the app is playing on itself

struct Msg {
  uint8_t seq = 0, evseq = 0;
  float kick = 0, clap = 0, hat = 0, note = 0, change = 0;   // the latest event: strength 0-1 of each kind (0 = not in it)
  float volume = 0, bass = 0, mid = 0, high = 0;             // levels 0-1
  uint8_t hue = 0;                                            // a colour for the current chord
  float swell = 0;                                            // -1..1: getting quieter / louder
  bool hasBeat = false;                                       // this app version sends the beat fields
  uint8_t beatSeq = 0, beatPos = 0;                           // counts the beats; the latest one's place in the bar (0 = the "one")
  bool beatOn = false;                                        // a steady beat is being followed right now
  uint8_t bpm = 0;
  uint8_t drivingCount = 0;                                   // lights the app is playing on by itself right now...
  uint8_t driving[MAX_DRIVING][4] = {};                       // ...and their addresses: a pad's toy on one of them steps aside
  float bands[6] = {0, 0, 0, 0, 0, 0};                        // six levels 0-1, bass to treble (made up from bass/mid/high for an older app)
};

inline bool parse(const uint8_t* d, int len, Msg& m) {
  if (!d || len < SIZE || memcmp(d, "BTLM", 4) != 0 || d[4] != 1) return false;
  m.seq = d[5]; m.evseq = d[6];
  m.kick = d[7] / 255.0f; m.clap = d[8] / 255.0f; m.hat = d[9] / 255.0f; m.note = d[10] / 255.0f; m.change = d[11] / 255.0f;
  m.volume = d[12] / 255.0f; m.bass = d[13] / 255.0f; m.mid = d[14] / 255.0f; m.high = d[15] / 255.0f;
  m.hue = d[16];
  m.swell = ((int)d[17] - 128) / 127.0f;
  if (m.swell < -1) m.swell = -1;
  m.hasBeat = len >= SIZE_BEAT;
  if (m.hasBeat) { m.beatSeq = d[18]; m.beatPos = d[19] & 3; m.beatOn = (d[19] & 128) != 0; m.bpm = d[20]; }
  else { m.beatSeq = 0; m.beatPos = 0; m.beatOn = false; m.bpm = 0; }
  if (len >= SIZE_BANDS) for (int i = 0; i < 6; i++) m.bands[i] = d[21 + i] / 255.0f;
  else { m.bands[0] = m.bass; m.bands[1] = (m.bass + m.mid) / 2; m.bands[2] = m.bands[3] = m.mid; m.bands[4] = (m.mid + m.high) / 2; m.bands[5] = m.high; }
  m.drivingCount = 0;
  if (len > SIZE_BANDS) {
    int n = d[27]; if (n > MAX_DRIVING) n = MAX_DRIVING;
    while (m.drivingCount < n && len >= 28 + 4 * (m.drivingCount + 1)) { memcpy(m.driving[m.drivingCount], d + 28 + 4 * m.drivingCount, 4); m.drivingCount++; }
  }
  return true;
}
// is this address (4 bytes) one the app says it's playing on?
inline bool drives(const Msg& m, const uint8_t* ip4) {
  for (int i = 0; i < m.drivingCount; i++) if (memcmp(m.driving[i], ip4, 4) == 0) return true;
  return false;
}

// Events are repeated in every packet until the next one; act only when the counter moves.
struct Link {
  bool seen = false;
  uint8_t lastEv = 0;
  // true if m carries an event that hasn't been acted on yet
  bool fresh(const Msg& m) {
    if (!seen) { seen = true; lastEv = m.evseq; return false; }   // joined mid-stream: that event is already old
    if (m.evseq == lastEv) return false;
    lastEv = m.evseq;
    return true;
  }
  // the same for beats
  bool seenBeat = false;
  uint8_t lastBeat = 0;
  bool freshBeat(const Msg& m) {
    if (!m.hasBeat) return false;
    if (!seenBeat) { seenBeat = true; lastBeat = m.beatSeq; return false; }
    if (m.beatSeq == lastBeat) return false;
    lastBeat = m.beatSeq;
    return true;
  }
  void reset() { seen = false; seenBeat = false; }
};

}  // namespace music
