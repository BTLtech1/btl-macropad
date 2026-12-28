// BTL Dial Panel - pure logic (no Arduino calls), so it can be unit-tested on a PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

namespace panel {

// ---------- Quadrature decoding ----------
// state = (A << 1) | B. With INPUT_PULLUP an EC11 (20 detents / 20 pulses)
// rests at state 3 (both high) between clicks and runs one full gray-code
// cycle per click.
inline int8_t quadStep(uint8_t prev, uint8_t next) {
  // index = prev*4 + next ; +1 = clockwise, -1 = counter-clockwise, 0 = none/invalid
  static const int8_t table[16] = {
     0, +1, -1,  0,
    -1,  0,  0, +1,
    +1,  0,  0, -1,
     0, -1, +1,  0 };
  return table[((prev & 3) << 2) | (next & 3)];
}

// Turns raw transitions into whole clicks. Only emits when the encoder is back
// at its rest state, so contact bounce mid-click can't produce extra steps.
struct DetentCounter {
  uint8_t state = 3;
  int8_t acc = 0;
  // Most EC11 dials rest with both contacts open (state 3) and make 4 changes per click.
  // "Half-step" ones make 2 and rest at 0 every other click; with half = true those count too.
  bool half = false;
  // returns +1, -1, or 0 (no completed click)
  int8_t feed(uint8_t next) {
    int8_t s = quadStep(state, next);
    state = next & 3;
    acc += s;
    if (state == 3 || (half && state == 0)) {
      int8_t out = 0;
      if (acc >= 2) out = 1;
      else if (acc <= -2) out = -1;
      acc = 0;
      return out;
    }
    if (acc > 8) acc = 8;
    if (acc < -8) acc = -8;
    return 0;
  }
};

// ---------- Helpers ----------
inline int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Faster turning = bigger steps. msSinceLast = time since the previous click.
inline int accelSteps(int clicks, uint32_t msSinceLast) {
  int mult = 1;
  if (msSinceLast < 40) mult = 4;
  else if (msSinceLast < 100) mult = 2;
  return clicks * mult;
}

// ---------- Minimal JSON reading (WLED /json/state) ----------
// Finds "key": after position `from`; returns pointer to the value or nullptr.
inline const char* findKey(const char* json, const char* key, const char* from = nullptr) {
  if (!json || !key) return nullptr;
  char pat[32];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char* p = strstr(from ? from : json, pat);
  return p ? p + strlen(pat) : nullptr;
}

inline bool readInt(const char* json, const char* key, int& out, const char* from = nullptr) {
  const char* v = findKey(json, key, from);
  if (!v) return false;
  while (*v == ' ') v++;
  if ((*v < '0' || *v > '9') && *v != '-') return false;
  out = atoi(v);
  return true;
}

inline bool readBool(const char* json, const char* key, bool& out, const char* from = nullptr) {
  const char* v = findKey(json, key, from);
  if (!v) return false;
  while (*v == ' ') v++;
  if (strncmp(v, "true", 4) == 0) { out = true; return true; }
  if (strncmp(v, "false", 5) == 0) { out = false; return true; }
  return false;
}

// Everything that makes an effect look the way it does: the effect, its palette, its five sliders and three
// switches. WLED's own sync passes on only the first four, so a copied PS Hourglass had its Start switch off and
// never dropped a grain. (Colours travel by WLED's sync; they aren't in here.)
struct FxLook {
  int fx = -1, sx = 128, ix = 128, pal = 0, c1 = 128, c2 = 128, c3 = 16;
  bool o1 = false, o2 = false, o3 = false;
  bool ok() const { return fx >= 0; }
  bool same(const FxLook& b) const {
    return fx == b.fx && sx == b.sx && ix == b.ix && pal == b.pal && c1 == b.c1 && c2 == b.c2 && c3 == b.c3 &&
           o1 == b.o1 && o2 == b.o2 && o3 == b.o3;
  }
};
// From /json/state (or the live link's push): the first segment's. False, and not ok(), if it isn't all there.
inline bool parseLook(const char* json, FxLook& out) {
  out = FxLook();
  const char* seg = json ? strstr(json, "\"seg\":") : nullptr;
  if (!seg) return false;
  FxLook l;
  if (!readInt(json, "fx", l.fx, seg) || !readInt(json, "sx", l.sx, seg) || !readInt(json, "ix", l.ix, seg) ||
      !readInt(json, "pal", l.pal, seg) || !readInt(json, "c1", l.c1, seg) || !readInt(json, "c2", l.c2, seg) ||
      !readInt(json, "c3", l.c3, seg) || !readBool(json, "o1", l.o1, seg) || !readBool(json, "o2", l.o2, seg) ||
      !readBool(json, "o3", l.o3, seg)) return false;
  out = l;
  return true;
}
inline void payloadLook(char* out, size_t n, const FxLook& l) {
  snprintf(out, n, "{\"seg\":{\"fx\":%d,\"sx\":%d,\"ix\":%d,\"pal\":%d,\"c1\":%d,\"c2\":%d,\"c3\":%d,\"o1\":%s,\"o2\":%s,\"o3\":%s}}",
           l.fx, l.sx, l.ix, l.pal, l.c1, l.c2, l.c3, l.o1 ? "true" : "false", l.o2 ? "true" : "false", l.o3 ? "true" : "false");
}
// The same, but the effect starts afresh: away from it and back in one message, so nothing else shows in between.
// Not announced to other lights. `ps`: the preset it came from, kept (-1 = none).
inline void payloadRestart(char* out, size_t n, const FxLook& l, int ps) {
  char pd[16] = ""; if (ps > 0) snprintf(pd, sizeof(pd), "\"pd\":%d,", ps);
  snprintf(out, n, "{\"tt\":0,%s\"udpn\":{\"nn\":true},\"seg\":[{\"id\":0,\"fx\":%d},{\"id\":0,\"fx\":%d,\"sx\":%d,\"ix\":%d,\"pal\":%d,"
           "\"c1\":%d,\"c2\":%d,\"c3\":%d,\"o1\":%s,\"o2\":%s,\"o3\":%s}]}", pd, l.fx ? 0 : 1,
           l.fx, l.sx, l.ix, l.pal, l.c1, l.c2, l.c3, l.o1 ? "true" : "false", l.o2 ? "true" : "false", l.o3 ? "true" : "false");
}

struct LightState {
  bool on = true;
  int bri = 128;
  int speed = 128;
  bool reverse = false;
  bool mirror = false;
  int fx = 0;            // effect id of segment 0
  int segStart = 0;      // segment 0 range (stop is exclusive)
  int segStop = 0;
  int offset = 0;        // segment 0 "of"
  int playlist = -1;     // id of the running playlist, -1 = none
  int liveOverride = 0;  // WLED "lor": 1/2 = ignore live data (blocks the toy)
};

// Top-level "on"/"bri" come before "seg" in WLED's state JSON; segment values
// are read from the first segment.
inline bool parseState(const char* json, LightState& st) {
  if (!json) return false;
  const char* seg = strstr(json, "\"seg\":");
  bool ok = readBool(json, "on", st.on);
  ok = readInt(json, "bri", st.bri) && ok;
  st.playlist = -1;
  { int lo; const char* v = findKey(json, "lor"); if (v && (!seg || v < seg) && readInt(json, "lor", lo)) st.liveOverride = lo; }
  { int pl; const char* v = findKey(json, "pl"); if (v && (!seg || v < seg) && readInt(json, "pl", pl)) st.playlist = pl; }
  if (seg) {
    readInt(json, "sx", st.speed, seg);
    readBool(json, "rev", st.reverse, seg);
    readBool(json, "mi", st.mirror, seg);
    readInt(json, "fx", st.fx, seg);
    readInt(json, "start", st.segStart, seg);
    readInt(json, "stop", st.segStop, seg);
    readInt(json, "of", st.offset, seg);
  }
  return ok;
}

// ---------- Next / previous effect, without the flashing ones ----------
// WLED's own "next effect" walks its effects in number order, so the second one is Blink, a strobe. The pad
// reads the light's effect names (/json/eff, a JSON list of names, index = effect number) once and steps over
// the ones that flash hard (Blink, Strobe, Flash, Lightning) and the unused numbers WLED marks "RSVD" or "-".
// A light's own "Set effect" still sets any effect: picking one by number is a choice.
inline bool fxSkipName(const char* n, size_t len) {
  if (len == 0 || (len == 4 && !strncmp(n, "RSVD", 4)) || n[0] == '-') return true;
  static const char* const WORDS[] = {"blink", "strobe", "flash", "lightning"};
  for (const char* w : WORDS) {
    size_t wl = strlen(w);
    for (size_t i = 0; i + wl <= len; i++) {
      size_t k = 0;
      while (k < wl && (n[i + k] | 0x20) == w[k]) k++;
      if (k == wl) return true;
    }
  }
  return false;
}
// Reads the names list: sets bit i of skip (FX_MAX bits) for each effect to step over. Returns how many
// effects there are (0 if it isn't a list). Names are plain WLED effect names; an escaped character just
// counts as part of the name.
const int FX_MAX = 256;
inline int fxReadNames(const char* json, uint8_t* skip) {
  memset(skip, 0, FX_MAX / 8);
  const char* p = json ? strchr(json, '[') : nullptr;
  if (!p) return 0;
  int n = 0;
  for (p++; *p && *p != ']'; ) {
    if (*p != '"') { p++; continue; }
    const char* b = ++p;
    while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
    if (!*p) break;
    if (n < FX_MAX && fxSkipName(b, (size_t)(p - b))) skip[n / 8] |= (uint8_t)(1 << (n % 8));
    n++;
    p++;
  }
  return n > FX_MAX ? FX_MAX : n;
}
// The next effect from `cur` in direction dir (+1 / -1), going round, that isn't skipped. If every other one
// is skipped (or there's no list), returns cur.
inline int fxStep(int cur, int dir, const uint8_t* skip, int count) {
  if (count <= 1) return cur;
  int f = cur < 0 || cur >= count ? 0 : cur;
  for (int k = 0; k < count; k++) {
    f = (f + (dir < 0 ? count - 1 : 1)) % count;
    if (!(skip[f / 8] & (1 << (f % 8)))) return f;
  }
  return cur;
}

// ---------- Move dial modes ----------
// Push the dial to step through these; each changes what turning it does.
enum class MoveMode : uint8_t { Direction, Slide, Fill, Shift, Count };
inline MoveMode nextMode(MoveMode m) {
  return (MoveMode)(((uint8_t)m + 1) % (uint8_t)MoveMode::Count);
}

const int FX_PERCENT = 98;   // WLED "Percent" effect: intensity 0-100 = % of segment lit

// Keeps a block of `width` LEDs inside [lo, hi). Returns the block's start.
inline int slideClamp(int pos, int width, int lo, int hi) {
  if (width > hi - lo) width = hi - lo;
  return clampInt(pos, lo, hi - width);
}
// Wraps v into 0..m-1 (works for negatives).
inline int wrapMod(int v, int m) { return m <= 0 ? 0 : ((v % m) + m) % m; }

// ---------- Command payloads (WLED JSON API, POST /json/state) ----------
// segAll=true sends "seg" as an object, which WLED applies to every selected
// segment. segAll=false targets segment 0 only.
inline void segWrap(char* out, size_t n, bool segAll, const char* body) {
  if (segAll) snprintf(out, n, "{\"seg\":{%s}}", body);
  else snprintf(out, n, "{\"seg\":[{\"id\":0,%s}]}", body);
}

inline void payloadBrightness(char* out, size_t n, int bri) {
  snprintf(out, n, "{\"on\":true,\"bri\":%d}", clampInt(bri, 1, 255));
}
inline void payloadToggle(char* out, size_t n) { snprintf(out, n, "{\"on\":\"t\"}"); }
inline void payloadSpeed(char* out, size_t n, bool segAll, int sx) {
  char b[24]; snprintf(b, sizeof(b), "\"sx\":%d", clampInt(sx, 0, 255)); segWrap(out, n, segAll, b);
}
inline void payloadReverse(char* out, size_t n, bool segAll, bool rev) {
  segWrap(out, n, segAll, rev ? "\"rev\":true" : "\"rev\":false");
}
inline void payloadMirror(char* out, size_t n, bool segAll, bool mi) {
  segWrap(out, n, segAll, mi ? "\"mi\":true" : "\"mi\":false");
}
inline void payloadEffect(char* out, size_t n, bool segAll, bool next) {
  segWrap(out, n, segAll, next ? "\"fx\":\"~\"" : "\"fx\":\"~-\"");
}
// Slide: move segment 0 so only LEDs start..stop-1 are lit.
inline void payloadWindow(char* out, size_t n, int start, int stop) {
  snprintf(out, n, "{\"seg\":[{\"id\":0,\"start\":%d,\"stop\":%d}]}", start, stop);
}
// Fill: Percent effect, pct 0-100.
inline void payloadFill(char* out, size_t n, bool segAll, int pct) {
  char b[32]; snprintf(b, sizeof(b), "\"fx\":%d,\"ix\":%d", FX_PERCENT, clampInt(pct, 0, 100));
  segWrap(out, n, segAll, b);
}
// ---------- Music mode ----------
// A WLED light only reacts to sound sent over the network (from a PC app, or another light with a mic)
// when its AudioReactive usermod is enabled and its sync mode has the "receive" bit set. Both live in
// the light's settings (/json/cfg, under um.AudioReactive), are off out of the box, and survive reboots.
// sync.mode is a bit field: 1 = send, 2 = receive.
struct MusicCfg { bool supported = false, enabled = false; int mode = 0; };
inline MusicCfg parseMusicCfg(const char* json) {
  MusicCfg m;
  const char* ar = json ? strstr(json, "\"AudioReactive\":") : nullptr;
  if (!ar) return m;                                   // this build of WLED has no audio support
  m.supported = true;
  readBool(json, "enabled", m.enabled, ar);
  const char* sync = strstr(ar, "\"sync\":");
  if (sync) readInt(json, "mode", m.mode, sync);
  return m;
}
inline bool musicReady(const MusicCfg& m) { return m.supported && m.enabled && (m.mode & 2); }
// The settings change that makes a light listen. Keeps the "send" bit if the light has a mic and shares it.
inline void payloadMusicCfg(char* out, size_t n, int oldMode) {
  snprintf(out, n, "{\"um\":{\"AudioReactive\":{\"enabled\":true,\"sync\":{\"mode\":%d}}}}", (oldMode & 1) | 2);
}
inline void payloadFx(char* out, size_t n, bool segAll, int fx) {
  char b[24]; snprintf(b, sizeof(b), "\"fx\":%d", fx < 0 ? 0 : fx); segWrap(out, n, segAll, b);
}
// Shift: rotate where the pattern starts.
inline void payloadOffset(char* out, size_t n, bool segAll, int of) {
  char b[24]; snprintf(b, sizeof(b), "\"of\":%d", of); segWrap(out, n, segAll, b);
}

// Presets: apply / save current look (with brightness and segment bounds)
inline void payloadPreset(char* out, size_t n, int id) { snprintf(out, n, "{\"ps\":%d}", id); }
inline void payloadPresetSave(char* out, size_t n, int id) {
  snprintf(out, n, "{\"psave\":%d,\"ib\":true,\"sb\":true}", id);
}

// /json/info -> "leds":{"count":300,...}
inline bool parseLedCount(const char* json, int& count) {
  if (!json) return false;
  const char* leds = strstr(json, "\"leds\":");
  if (!leds) return false;
  int c = 0;
  if (!readInt(json, "count", c, leds) || c <= 0) return false;
  count = c;
  return true;
}

// ---------- Button debounce ----------
enum class Press : uint8_t { None, Short, Long };
// ---- Which light the keys and dials act on: -1 = all my lights, else a light's index ----
inline int nextAim(int aim, int count) {              // all -> 0 -> 1 ... -> all
  if (count < 2) return -1;
  if (aim < 0) return 0;
  return aim + 1 >= count ? -1 : aim + 1;
}
// held "which light" + key number k (0 = the first key): that light, or all for a key past the last light
inline int aimForKey(int k, int count) { return (k >= 0 && k < count && count > 1) ? k : -1; }
inline int cleanAim(int aim, int count) { return (aim >= 0 && aim < count && count > 1) ? aim : -1; }

struct Button {
  bool stable = true;       // true = released (pull-up)
  bool lastRaw = true;
  uint32_t changedAt = 0, downAt = 0;
  bool longFired = false;
  // raw: true = released. Long press fires while still held.
  Press update(bool raw, uint32_t now, uint32_t longMs = 700, uint32_t debounceMs = 30) {
    if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
    Press out = Press::None;
    if ((now - changedAt) >= debounceMs && raw != stable) {
      stable = raw;
      if (!stable) { downAt = now; longFired = false; }
      else if (!longFired) out = Press::Short;
    }
    if (!stable && !longFired && (now - downAt) >= longMs) { longFired = true; out = Press::Long; }
    return out;
  }
};

// Counts quick presses of one key, for keys with extra click actions (2 to 5 presses).
// click() is called when a press is let go; it returns how many presses to act on now, or 0 to wait for
// another. A key with no extra clicks (most = 1) acts on every press at once, so it never waits; one that
// has them acts at once when it reaches its highest count. poll() runs every pass and ends the wait when
// `windowMs` pass after the last release without the key going down again (down = held at this moment), so
// a slow, deliberate press still counts as part of the run.
struct Clicker {
  uint8_t count = 0;
  uint32_t lastMs = 0;
  uint8_t click(uint32_t now, int most) {
    if (count < 255) count++;
    lastMs = now;
    if (most <= 1 || count >= most) { uint8_t c = count; count = 0; return c; }
    return 0;
  }
  uint8_t poll(uint32_t now, bool down, uint32_t windowMs) {
    if (!count || down || now - lastMs < windowMs) return 0;
    uint8_t c = count; count = 0; return c;
  }
  void cancel() { count = 0; }
};

// Deeper colours, like WLED's own effects. WLED gamma-corrects its effects (each channel to the power 2.2)
// before they reach the LEDs, which pushes in-between colours away from white; live frames from the pad skip
// that, so the same colours looked pale. This gives each pixel WLED's colour (the same ratios between its
// channels) but keeps its brightest channel as it was, so nothing gets darker and dim fades keep their steps.
// (255,128,0) becomes (255,56,0); greys, pure colours and black stay as they are.
inline void deepenPixels(uint8_t* px, int n) {
  static uint8_t lut[256];
  static bool ready = false;
  if (!ready) { for (int k = 0; k < 256; k++) lut[k] = (uint8_t)(255.0f * powf(k / 255.0f, 2.2f) + 0.5f); ready = true; }
  for (int i = 0; i < n; i++) {
    uint8_t* c = px + i * 3;
    int m = c[0] > c[1] ? c[0] : c[1]; if (c[2] > m) m = c[2];
    if (m == 0) continue;
    for (int k = 0; k < 3; k++) if (c[k] != m) c[k] = (uint8_t)((lut[(c[k] * 255 + m / 2) / m] * m + 127) / 255);
  }
}

}  // namespace panel
