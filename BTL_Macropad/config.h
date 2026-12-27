// BTL Macropad - settings and button actions.
// Pure logic + ArduinoJson only (no Arduino calls) so it can be unit-tested on a PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ArduinoJson.h>
#include <new>

namespace cfg {

// ---------------- Actions ----------------
enum class Act : uint8_t {
  None = 0,
  Preset,      // n = preset id
  SavePreset,  // n = preset id: save the current look there
  Cycle,       // text = "1,2,3": each press steps to the next preset in the list
  AllToggle,   // every WLED light on/off together
  AllOn, AllOff,
  LightToggle, // text = one light's IP
  Brightness,  // n = 1-255
  Color,       // text = "FF8800"
  Effect,      // n = effect id
  EffectNext, EffectPrev,
  Palette,     // n = palette id
  Toy,         // n = toy mode number (see toy::Mode in toy_logic.h)
  ToyNext, ToyStop,
  ToyLight,    // step which light the toy plays on: light 1, 2, ..., all (same picture), all (one long strip)
  Sleep,       // n = minutes: every WLED light fades out and turns off (WLED nightlight); press again to cancel
  Pause,       // freeze all motion: the light toy and every WLED light's effect; press again to resume
  Url,         // text = URL, text2 = "GET"/"POST", body = POST body
  Json,        // body = raw WLED JSON, text2 = "main" or "all"
  Note,        // notepad: remember what the main light (or the toy) is showing right now, to look up later
  Music,       // n = a WLED sound-reactive effect id: lights dance to sound sent over the network; press again to go back
  Mirror,      // the other lights take on the main light's look and keep following it (WLED sync); press again to stop following
  Aim,         // "which light": step what the keys and dials act on: all my lights -> light 1 -> light 2 ... -> all. Held, it shows which; held + a key = that light
  AimLight,    // n = a light's number (0 = all my lights): the keys and dials act on that one from now on
  PatNext,     // play the next pattern stored on the pad (round and round); a key for another look stops it
  Keys,        // USB keyboard (ESP32-S3 pads): text = a shortcut such as "ctrl+shift+m"
  Type,        // USB keyboard: body = text to type (US keyboard layout)
  Media,       // USB keyboard: text = "volup", "voldown", "mute", "play", "next", "prev", "stop"
  BtlMusic,    // n = toy::Mode::Music or MusicBars: the lights follow the BTL Music app (on a computer on this Wi-Fi); press again to go back
  PatPlay,     // text = a stored pattern's id: plays that one (Next stored pattern steps through them in order)
  Count
};

struct ActInfo { Act a; const char* id; const char* label; };
static const ActInfo ACTS[] = {
  {Act::None,        "none",     "Nothing"},
  {Act::Preset,      "preset",   "WLED preset"},
  {Act::SavePreset,  "save",     "Save current look to preset"},
  {Act::Cycle,       "cycle",    "Cycle through presets"},
  {Act::AllToggle,   "all",      "All WLED lights on/off"},
  {Act::AllOn,       "allon",    "All WLED lights on"},
  {Act::AllOff,      "alloff",   "All WLED lights off"},
  {Act::LightToggle, "light",    "One light on/off"},
  {Act::Brightness,  "bri",      "Set brightness"},
  {Act::Color,       "color",    "Set color"},
  {Act::Effect,      "fx",       "Set effect"},
  {Act::EffectNext,  "fxnext",   "Next effect"},
  {Act::EffectPrev,  "fxprev",   "Previous effect"},
  {Act::Palette,     "pal",      "Set palette"},
  {Act::Toy,         "toy",      "Start light toy"},
  {Act::ToyNext,     "toynext",  "Next toy mode"},
  {Act::ToyStop,     "toystop",  "Stop light toy"},
  {Act::PatNext,     "patnext",  "Next stored pattern"},
  {Act::ToyLight,    "toylight", "Toy: next light (or all)"},
  {Act::Sleep,       "sleep",    "Sleep timer: all lights off after a set time"},
  {Act::Pause,       "pause",    "Pause / resume motion (toy and all lights)"},
  {Act::Note,        "note",     "Notepad: remember this look"},
  {Act::Music,       "music",    "WLED music effect on/off"},
  {Act::BtlMusic,    "btlmusic", "BTL Music on/off"},
  {Act::PatPlay,     "patplay",  "Play a stored pattern"},
  {Act::Mirror,      "mirror",   "Other lights copy the main light (on/off)"},
  {Act::Aim,         "aim",      "Which light: step to the next (hold + key 1-9 = jump to it)"},
  {Act::AimLight,    "aimlight", "Which light: pick one"},
  {Act::Url,         "url",      "Call web addresses (Shelly, etc.)"},
  {Act::Json,        "json",     "Custom WLED command"},
  {Act::Keys,        "keys",     "Keyboard: press a shortcut"},
  {Act::Type,        "type",     "Keyboard: type text"},
  {Act::Media,       "media",    "Keyboard: volume / media key"},
};
const int ACT_COUNT = sizeof(ACTS) / sizeof(ACTS[0]);

inline const char* actId(Act a) {
  for (int i = 0; i < ACT_COUNT; i++) if (ACTS[i].a == a) return ACTS[i].id;
  return "none";
}
inline Act actFromId(const char* id) {
  if (!id) return Act::None;
  for (int i = 0; i < ACT_COUNT; i++) if (strcmp(ACTS[i].id, id) == 0) return ACTS[i].a;
  return Act::None;
}

struct Action {
  Act a = Act::None;
  int n = 1;
  char text[96] = "";    // light IP, color hex, preset list, URL
  char text2[8] = "";    // URL method, JSON target
  char body[192] = "";   // POST body / custom JSON
};

inline void copyStr(char* dst, size_t cap, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, cap - 1);
  dst[cap - 1] = 0;
}

inline Action makeAction(Act a, int n = 1, const char* text = "", const char* text2 = "", const char* body = "") {
  Action x; x.a = a; x.n = n;
  copyStr(x.text, sizeof(x.text), text);
  copyStr(x.text2, sizeof(x.text2), text2);
  copyStr(x.body, sizeof(x.body), body);
  return x;
}

inline void actionFromJson(JsonVariantConst v, Action& x) {
  x = Action();
  if (v.isNull()) return;
  x.a = actFromId(v["t"] | "none");
  x.n = v["n"] | 1;
  copyStr(x.text, sizeof(x.text), v["s"] | "");
  copyStr(x.text2, sizeof(x.text2), v["s2"] | "");
  copyStr(x.body, sizeof(x.body), v["b"] | "");
}

inline void actionToJson(const Action& x, JsonObject o) {
  o["t"] = actId(x.a);
  o["n"] = x.n;
  if (x.text[0])  o["s"] = x.text;
  if (x.text2[0]) o["s2"] = x.text2;
  if (x.body[0])  o["b"] = x.body;
}

// ---------------- Keyboard (pads that can be a USB keyboard: ESP32-S3) ----------------
// Plain look-ups from names to USB key numbers, kept here so they can be tested on a PC.
const uint8_t MOD_CTRL = 1, MOD_SHIFT = 2, MOD_ALT = 4, MOD_GUI = 8;
struct KeyCombo { uint8_t mods = 0; uint8_t keys[6] = {0, 0, 0, 0, 0, 0}; uint8_t count = 0; };

// One key by name (lower case) -> its USB number; 0 = not a key I know.
inline uint8_t keyUsage(const char* n) {
  size_t len = strlen(n);
  if (len == 1) {
    char c = n[0];
    if (c >= 'a' && c <= 'z') return (uint8_t)(0x04 + c - 'a');
    if (c >= '1' && c <= '9') return (uint8_t)(0x1E + c - '1');
    static const char sym[] = "0\x27-\x2D=\x2E[\x2F]\x30\\\x31;\x33'\x34`\x35,\x36.\x37/\x38";
    for (const char* q = sym; *q; q += 2) if (q[0] == c) return (uint8_t)q[1];
    return 0;
  }
  if (n[0] == 'f' && len <= 3 && n[1] >= '0' && n[1] <= '9') {
    int f = atoi(n + 1);
    if (f >= 1 && f <= 12) return (uint8_t)(0x3A + f - 1);
    if (f >= 13 && f <= 24) return (uint8_t)(0x68 + f - 13);
    return 0;
  }
  struct N { const char* n; uint8_t u; };
  static const N names[] = {
    {"enter", 0x28}, {"return", 0x28}, {"esc", 0x29}, {"escape", 0x29}, {"backspace", 0x2A}, {"tab", 0x2B},
    {"space", 0x2C}, {"minus", 0x2D}, {"plus", 0x2E}, {"equals", 0x2E}, {"capslock", 0x39},
    {"printscreen", 0x46}, {"prtsc", 0x46}, {"scrolllock", 0x47}, {"pause", 0x48}, {"insert", 0x49}, {"ins", 0x49},
    {"home", 0x4A}, {"pageup", 0x4B}, {"pgup", 0x4B}, {"delete", 0x4C}, {"del", 0x4C}, {"end", 0x4D},
    {"pagedown", 0x4E}, {"pgdn", 0x4E}, {"right", 0x4F}, {"left", 0x50}, {"down", 0x51}, {"up", 0x52}, {"menu", 0x65},
  };
  for (const N& x : names) if (strcmp(x.n, n) == 0) return x.u;
  return 0;
}

// "ctrl+shift+m" -> the keys to hold together. Spaces and capitals don't matter. False if any part
// isn't a key I know, or there's nothing in it.
inline bool parseKeys(const char* s, KeyCombo& out) {
  out = KeyCombo();
  if (!s) return false;
  char tok[16]; int tl = 0; bool any = false, open = false;
  for (const char* p = s;; p++) {
    char c = *p;
    // a "+" right after another "+" (or at the start) is the plus key itself: "ctrl++"
    bool sep = (c == '+' && tl > 0) || c == 0;
    if (!sep) {
      if (c == ' ' || c == '\t') continue;
      if (tl >= (int)sizeof(tok) - 1) return false;
      tok[tl++] = (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
      continue;
    }
    if (tl == 0) { if (c == 0 && !open) break; return false; }   // "ctrl+" is missing its key
    tok[tl] = 0; tl = 0; any = true; open = (c == '+');
    if (!strcmp(tok, "ctrl") || !strcmp(tok, "control")) out.mods |= MOD_CTRL;
    else if (!strcmp(tok, "shift")) out.mods |= MOD_SHIFT;
    else if (!strcmp(tok, "alt") || !strcmp(tok, "option")) out.mods |= MOD_ALT;
    else if (!strcmp(tok, "win") || !strcmp(tok, "cmd") || !strcmp(tok, "gui") || !strcmp(tok, "super")) out.mods |= MOD_GUI;
    else {
      uint8_t u = !strcmp(tok, "+") ? 0x2E : keyUsage(tok);
      if (!u || out.count >= 6) return false;
      out.keys[out.count++] = u;
    }
    if (c == 0) break;
  }
  return any && (out.mods || out.count);
}

// One typed character on a US keyboard -> its key and whether Shift is held. False for anything a
// US keyboard can't type (accents, emoji).
inline bool asciiKey(char c, uint8_t& usage, bool& shift) {
  shift = false;
  if (c == '\n') { usage = 0x28; return true; }
  if (c == '\t') { usage = 0x2B; return true; }
  if (c == ' ')  { usage = 0x2C; return true; }
  if (c >= 'A' && c <= 'Z') { usage = (uint8_t)(0x04 + c - 'A'); shift = true; return true; }
  static const char plain[] = "!1@2#3$4%5^6&7*8(9)0_-+={[}]|\\:;\"'~`<,>.?/";
  for (const char* q = plain; *q; q += 2) if (q[0] == c) { char k[2] = {q[1], 0}; usage = keyUsage(k); shift = true; return usage != 0; }
  if ((unsigned char)c < 0x20 || (unsigned char)c > 0x7E) return false;
  char k[2] = {c, 0}; usage = keyUsage(k);
  return usage != 0;
}

// A volume / media key by name -> its USB "consumer" number; 0 = not one I know.
inline uint16_t mediaUsage(const char* id) {
  struct N { const char* n; uint16_t u; };
  static const N names[] = {{"volup", 0xE9}, {"voldown", 0xEA}, {"mute", 0xE2}, {"play", 0xCD}, {"next", 0xB5}, {"prev", 0xB6}, {"stop", 0xB7}};
  for (const N& x : names) if (id && strcmp(x.n, id) == 0) return x.u;
  return 0;
}
inline bool actIsKeyboard(Act a) { return a == Act::Keys || a == Act::Type || a == Act::Media; }

// Next preset in a "1,2,3" list after `current` (wraps). Returns -1 if the list is empty.
inline int cycleNext(const char* list, int current) {
  int vals[32], n = 0;
  const char* p = list;
  while (*p && n < 32) {
    while (*p == ' ' || *p == ',') p++;
    if (!*p) break;
    int v = atoi(p);
    if (v > 0 && v <= 250) vals[n++] = v;
    while (*p && *p != ',') p++;
  }
  if (n == 0) return -1;
  for (int i = 0; i < n; i++) if (vals[i] == current) return vals[(i + 1) % n];
  return vals[0];
}

// Valid 6-digit hex color -> r,g,b
inline bool parseHex(const char* s, uint8_t& r, uint8_t& g, uint8_t& b) {
  if (!s) return false;
  if (*s == '#') s++;
  if (strlen(s) != 6) return false;
  for (int i = 0; i < 6; i++) {
    char c = s[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
  }
  unsigned long v = strtoul(s, nullptr, 16);
  r = (v >> 16) & 0xFF; g = (v >> 8) & 0xFF; b = v & 0xFF;
  return true;
}

// Who a WLED command goes to
enum class Target : uint8_t { Mine, Everywhere, One };

// For actions that are a plain WLED JSON command: fills `out` and the target.
// Returns false for actions that need special handling (toy, URL, cycle, one-light toggle, none).
inline bool wledBody(const Action& x, char* out, size_t cap, Target& to) {
  to = Target::Mine;
  uint8_t r, g, b;
  switch (x.a) {
    case Act::Preset:     snprintf(out, cap, "{\"ps\":%d}", x.n < 1 ? 1 : (x.n > 250 ? 250 : x.n)); return true;
    case Act::SavePreset: snprintf(out, cap, "{\"psave\":%d,\"ib\":true,\"sb\":true}", x.n < 1 ? 1 : (x.n > 250 ? 250 : x.n)); return true;
    case Act::AllOn:      to = Target::Everywhere; snprintf(out, cap, "{\"on\":true}"); return true;
    case Act::AllOff:     to = Target::Everywhere; snprintf(out, cap, "{\"on\":false}"); return true;
    case Act::Brightness: snprintf(out, cap, "{\"on\":true,\"bri\":%d}", x.n < 1 ? 1 : (x.n > 255 ? 255 : x.n)); return true;
    case Act::Color:
      if (!parseHex(x.text, r, g, b)) return false;
      snprintf(out, cap, "{\"on\":true,\"seg\":{\"col\":[[%d,%d,%d]]}}", r, g, b); return true;
    case Act::Effect:     snprintf(out, cap, "{\"on\":true,\"seg\":{\"fx\":%d}}", x.n < 0 ? 0 : x.n); return true;
    case Act::EffectNext: snprintf(out, cap, "{\"seg\":{\"fx\":\"~\"}}"); return true;
    case Act::EffectPrev: snprintf(out, cap, "{\"seg\":{\"fx\":\"~-\"}}"); return true;
    case Act::Palette:    snprintf(out, cap, "{\"seg\":{\"pal\":%d}}", x.n < 0 ? 0 : x.n); return true;
    case Act::Json:
      if (!x.body[0]) return false;
      to = (strcmp(x.text2, "all") == 0) ? Target::Everywhere : Target::Mine;
      copyStr(out, cap, x.body); return true;
    default: return false;
  }
}

// ---------------- Sleep timer (WLED nightlight) ----------------
// on: fade every light to off over `minutes` (1-255); off: cancel.
inline void sleepBody(char* out, size_t cap, int minutes, bool on) {
  if (minutes < 1) minutes = 1;
  if (minutes > 255) minutes = 255;
  if (on) snprintf(out, cap, "{\"nl\":{\"on\":true,\"dur\":%d,\"mode\":1,\"tbri\":0}}", minutes);
  else snprintf(out, cap, "{\"nl\":{\"on\":false}}");
}

// ---------------- Toy target ----------------
const int TARGET_ALL_SAME = -1, TARGET_ALL_CHAIN = -2;
// Makes a stored target usable with the lights that exist now.
inline int validTarget(int t, int lights) {
  if (lights <= 1) return 0;                   // "all" means nothing with one light
  if (t >= lights || t < TARGET_ALL_CHAIN) return 0;
  return t;
}
// Light 1 -> 2 -> ... -> all (same picture) -> all (one long strip) -> light 1
inline int nextTarget(int cur, int lights) {
  if (lights <= 1) return 0;
  cur = validTarget(cur, lights);
  if (cur >= 0 && cur < lights - 1) return cur + 1;
  if (cur == lights - 1) return TARGET_ALL_SAME;
  if (cur == TARGET_ALL_SAME) return TARGET_ALL_CHAIN;
  return 0;
}

// ---------------- Dials ----------------
// Saved by name ("ix" etc.), so new roles go at the end. Intensity and Custom1-3 turn the WLED
// effect's other sliders: for PS Hourglass, Custom1 is its colour mode (32 per mode).
enum class Role : uint8_t { None = 0, Brightness, Toy, Speed, Effect, Palette, Intensity, Custom1, Custom2, Custom3, Volume, Count };
static const char* ROLE_IDS[]    = {"none", "bri", "toy", "speed", "fx", "pal", "ix", "c1", "c2", "c3", "vol"};
inline bool roleIsSlider(Role r) { return r == Role::Intensity || r == Role::Custom1 || r == Role::Custom2 || r == Role::Custom3; }
// How far one click moves a slider when the dial's step is "auto" (0). Custom 3 only goes 0-31.
inline int sliderAutoStep(Role r) { return r == Role::Custom3 ? 2 : r == Role::Custom1 ? 16 : 8; }
inline const char* roleId(Role r) { return ROLE_IDS[(int)r < (int)Role::Count ? (int)r : 0]; }
inline Role roleFromId(const char* id) {
  for (int i = 0; i < (int)Role::Count; i++) if (id && strcmp(ROLE_IDS[i], id) == 0) return (Role)i;
  return Role::None;
}

const int MAX_KEYS = 15;      // an ESP32 DevKit with no dials has 15 safe pins
const int MAX_LIGHTS = 4;
const int TOY_MODES = 35;     // toy::Mode::Count
const int TOY_WANDER = 3;     // toy::Mode::Wander: retired (moved on its own), never in the order
const int TOY_SWING = 5;      // toy::Mode::Swing: an extra (too much like Spring), never in the order

struct Dial {
  int8_t a = -1, b = -1, sw = -1;
  bool rev = false;
  Role role = Role::None;
  uint8_t step = 0;             // effect-setting roles: change per click (0 = auto, see sliderAutoStep)
  Action push, hold;
};

struct Key {
  int8_t pin = -1;
  char name[20] = "";
  Action press, hold;
};

// Extra click actions: 2 to 5 quick presses of a key, each its own action. They live in one shared list for the
// whole pad (at most MAX_CLICKS), not in every Key: an Action is ~300 bytes and the Config is kept twice, so four
// more per key would cost ~36 KB of RAM, too much for the classic ESP32. In the settings file they sit under
// their key ("clicks": [{"c": 2, "do": {...}}]), so deleting or moving keys on the page can't mix them up.
const int MAX_CLICKS = 15;
const int MIN_CLICK_N = 2, MAX_CLICK_N = 5;
struct Clicks {
  int8_t key = -1;              // which key (index into Config::key)
  uint8_t n = 2;                // how many quick presses (2-5); 1 = "and also" on a press, 0 = "and also" on a hold
  Action act;
};

struct Config {
  int8_t led = 2;
  bool ledInv = false;          // C3 SuperMini LED is on when LOW
  Dial dial[2];
  uint8_t keyCount = 0;
  Key key[MAX_KEYS];
  uint8_t clickCount = 0;       // extra click actions in use (see Clicks)
  Clicks clicks[MAX_CLICKS];
  uint8_t toyMode = 0;
  int8_t toyTarget = 0;         // 0-3 = that light only, -1 = all lights (same picture), -2 = all as one long strip
  bool toyFlip = false;         // draw the toy end for end (LED 0 and the last LED swap places)
  uint8_t briMin = 5;           // the brightness dial stops here going down (raise it if WLED's brightness factor makes low levels go black)
  bool selfPlay = true;         // Pong, Pinball, Breakout and Egg catch play themselves until a dial is turned (battery pads start with it off)
  bool toyDual = true;          // while the toy plays, the other dial plays too (double-click it for its normal job)
  uint8_t toyOrder[TOY_MODES];  // the modes the toy dial's push steps through, in order
  uint8_t toyOrderCount = 0;    // 0 = every mode, in the standard order
  uint8_t toyResetClicks = 3;   // 0 = off; 2 or 3 quick pushes of the toy dial = back to the first mode, fresh
  uint8_t toyLightClicks = 2;   // 0 = off; 2 or 3 quick pushes of the toy dial = play on the next light (or all)
  uint8_t presetSave = 1;       // "Save to preset" by holding a key: 0 = never, 1 = only while Dial 1 is pushed in, 2 = always
  uint8_t wifiPower = 0;        // Wi-Fi transmit power: 0 = full, 1 = automatic (as low as the signal allows), 2 = medium, 3 = low, 4 = lowest
  int8_t batPin = -1;           // battery pads: the pin that measures power through two equal resistors (-1 = none)
  uint8_t batMode = 0;          // what that pin measures: 0 = the board's 5V pin (USB or battery), 1 = the battery itself
  // Other lights (Shelly plugs and the like), switched by web address. With otherWithAll on, the "All WLED
  // lights" on / off / on-off actions call these too. Off by default. One address per line in each.
  bool otherWithAll = false;
  bool deep = true;              // deeper colours on everything the pad streams, like WLED's own effects (panel::deepenPixels)
  char otherOff[300] = "";
  char otherOn[300] = "";
  uint8_t sleepMin = 0;         // battery pads: sleep after this many minutes without a press (0 = never); a press wakes it
  uint8_t model = 0;            // which S3 board it is, picked on the settings page: 0 = another or not said, 1 = S3 SuperMini, 2 = LILYGO T-Energy-S3 (wiring diagram, pins offered)
  uint8_t padCols = 3;          // settings page diagram: keys per row, as seen from the front
  bool dial1Right = false;      // settings page diagram: Dial 1 sits on the right
  char pagePass[33] = "";       // optional password for the settings page
  char lights[MAX_LIGHTS][40];  // WLED light IPs this pad controls (first = main)
  // Per light, for the toy: the part of the strip it plays on (from..to, LED numbers as WLED counts them, from 0;
  // to = -1 means the last LED), and the LED numbers where the strip turns a corner ("120, 240"), which Music bars
  // treat as walls. Saved by light address, so they follow the light if the list is reordered.
  int16_t toyFrom[MAX_LIGHTS] = {}; int16_t toyTo[MAX_LIGHTS] = {-1, -1, -1, -1};
  char walls[MAX_LIGHTS][48];
  bool barRepeat = false;       // Music bars: every wall shows all the bars (else they're shared out across the walls)
  uint8_t lightCount = 0;
  Config() { for (auto& l : lights) l[0] = 0; for (auto& w : walls) w[0] = 0; memset(toyOrder, 0, sizeof(toyOrder)); }
};

// The most quick presses key `k` has an action for: 1 when it has no extra clicks (then a press acts at once).
inline int maxClicksFor(const Config& c, int k) {
  int m = 1;
  for (int i = 0; i < c.clickCount; i++) if (c.clicks[i].key == k && c.clicks[i].n > m) m = c.clicks[i].n;
  return m;
}
// Key `k`'s action for `n` quick presses (n >= 2), or nullptr if it has none.
inline const Clicks* clicksFor(const Config& c, int k, int n) {
  for (int i = 0; i < c.clickCount; i++) if (c.clicks[i].key == k && c.clicks[i].n == n) return &c.clicks[i];
  return nullptr;
}

// "120, 240" -> {120, 240}: the LED numbers in a light's corner list, at most `max` of them; returns how many
inline int parseWalls(const char* s, int* out, int max) {
  int n = 0;
  while (*s && n < max) {
    while (*s && (*s < '0' || *s > '9')) s++;
    if (!*s) break;
    long v = 0; while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); if (v > 100000) v = 100000; s++; }
    out[n++] = (int)v;
  }
  return n;
}

// ---------------- Wi-Fi transmit power ----------------
// Power steps in quarter-dBm (the unit the ESP32 uses): 2, 5, 8.5, 11, 15, 19.5 dBm.
static const int8_t TX_STEPS[] = {8, 20, 34, 44, 60, 78};
const int TX_STEP_COUNT = 6;
// The step for a fixed setting (0 full, 2 medium, 3 low, 4 lowest), never above the board's limit.
inline int txFixedStep(uint8_t setting, int maxStep) {
  int s = setting == 2 ? 3 : setting == 3 ? 1 : setting == 4 ? 0 : TX_STEP_COUNT - 1;
  return s > maxStep ? maxStep : s;
}
// Automatic: one step down while the signal is strong, one step up when it gets weak.
// rssi is the router's signal as the pad hears it (dBm, e.g. -40 strong, -75 weak).
inline int txAutoStep(int step, int rssi, int maxStep) {
  if (rssi < -68 && step < maxStep) step++;
  else if (rssi > -55 && step > 0) step--;
  return step > maxStep ? maxStep : step;
}

// ---------------- Boards ----------------
struct Board {
  const char* id;
  const char* name;
  const int8_t* okPins; int okCount;      // pins allowed for buttons/dials
  const int8_t* warnPins; int warnCount;  // allowed but risky (boot pins)
  int8_t led; bool ledInv;
};
// ESP32 DevKit: 15 pins with built-in pull-ups that don't affect booting
static const int8_t ESP32_OK[]   = {4, 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
static const int8_t ESP32_WARN[] = {5, 15};                 // boot-strapping pins: work, but avoid
// ESP32-C3 SuperMini
static const int8_t C3_OK[]   = {0, 1, 3, 4, 5, 6, 7, 10, 20, 21};
static const int8_t C3_WARN[] = {2, 9};                     // 9 = BOOT button; 8 = LED (not offered)
// ESP32-S3 boards (SuperMini, Zero, DevKitC): pins that are free on all of them. 0 = BOOT and 3 = a
// strapping pin; 19/20 are USB, 43/44 serial, 26-37 the flash and PSRAM; the LED differs per board (some
// have an RGB LED that isn't a plain on/off one), so none is used.
static const int8_t S3_OK[]   = {1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21};
static const int8_t S3_WARN[] = {0, 3};
static const Board BOARDS[] = {
  {"esp32", "ESP32 DevKit",       ESP32_OK, sizeof(ESP32_OK), ESP32_WARN, sizeof(ESP32_WARN), 2, false},
  {"c3",    "ESP32-C3 SuperMini", C3_OK,    sizeof(C3_OK),    C3_WARN,    sizeof(C3_WARN),    8, true},
  {"s3",    "ESP32-S3",           S3_OK,    sizeof(S3_OK),    S3_WARN,    sizeof(S3_WARN),    -1, false},
};
inline const Board& board(const char* id) {
  for (auto& b : BOARDS) if (strcmp(b.id, id) == 0) return b;
  return BOARDS[0];
}
inline bool pinAllowed(const Board& b, int pin) {
  for (int i = 0; i < b.okCount; i++) if (b.okPins[i] == pin) return true;
  for (int i = 0; i < b.warnCount; i++) if (b.warnPins[i] == pin) return true;
  return false;
}

// Factory settings for each board (the ESP32 layout matches the BTL wiring diagram).
// Fills `c` in place: a Config is ~9 KB, too big to build on the ESP32's 8 KB loop stack.
inline void defaults(Config& c, const char* boardId) {
  new (&c) Config();                 // reset in place (no 9 KB temporary)
  const Board& b = board(boardId);
  c.led = b.led; c.ledInv = b.ledInv;
  bool c3 = strcmp(b.id, "c3") == 0, s3 = strcmp(b.id, "s3") == 0;
  // Dial 1: brightness, push = all lights, Dial 2: toy
  c.dial[0].a = c3 ? 0 : s3 ? 4 : 32;  c.dial[0].b = c3 ? 1 : s3 ? 5 : 33;  c.dial[0].sw = c3 ? 3 : s3 ? 6 : 25;
  c.dial[0].role = Role::Brightness;
  c.dial[0].push = makeAction(Act::AllToggle);
  c.dial[0].hold = makeAction(Act::Pause);
  c.dial[1].a = c3 ? 4 : s3 ? 7 : 26;  c.dial[1].b = c3 ? 5 : s3 ? 8 : 27;  c.dial[1].sw = c3 ? 6 : s3 ? 9 : 14;
  c.dial[1].role = Role::Toy;
  c.dial[1].push = makeAction(Act::ToyNext);
  c.dial[1].hold = makeAction(Act::ToyStop);
  static const int8_t esp32Keys[] = {23, 22, 21, 19, 18, 17, 16, 4, 13};
  static const int8_t c3Keys[]    = {7, 10, 20, 21};
  static const int8_t s3Keys[]    = {10, 11, 12, 13, 14, 15, 16, 17, 18};
  c.keyCount = c3 ? 4 : 9;
  for (int i = 0; i < c.keyCount; i++) {
    c.key[i].pin = c3 ? c3Keys[i] : s3 ? s3Keys[i] : esp32Keys[i];
    snprintf(c.key[i].name, sizeof(c.key[i].name), "Key %d", i + 1);
    c.key[i].press = makeAction(Act::Preset, i + 1);
    c.key[i].hold  = Action();                 // no hold action out of the box (add "Save current look to preset" yourself if wanted)
  }
  // The board's own BOOT button, so a new pad does something before anything is wired: press = lights on/off,
  // double press = next stored pattern, hold = stop. Not on the classic ESP32: its USB chip can pull that pin
  // when a computer opens the port, which would look like a press.
  if (c3 || s3) {
    Key& k = c.key[c.keyCount];
    k.pin = c3 ? 9 : 0;
    copyStr(k.name, sizeof(k.name), "BOOT button");
    k.press = makeAction(Act::AllToggle);
    k.hold = makeAction(Act::ToyStop);
    c.clicks[0].key = c.keyCount; c.clicks[0].n = 2; c.clicks[0].act = makeAction(Act::PatNext);
    c.clickCount = 1;
    c.keyCount++;
  }
}

// ---------------- JSON ----------------
inline void toJson(const Config& c, JsonDocument& doc) {
  doc.clear();
  doc["v"] = 1;
  doc["led"] = c.led;
  doc["ledInv"] = c.ledInv;
  doc["toyMode"] = c.toyMode;
  doc["toyTarget"] = c.toyTarget;
  doc["briMin"] = c.briMin;
  doc["toyDual"] = c.toyDual; doc["selfPlay"] = c.selfPlay;
  doc["toyFlip"] = c.toyFlip;
  doc["toyResetClicks"] = c.toyResetClicks;
  doc["toyLightClicks"] = c.toyLightClicks;
  doc["batPin"] = c.batPin; doc["batMode"] = c.batMode;
  doc["otherAll"] = c.otherWithAll;
  doc["deep"] = c.deep;
  if (c.otherOff[0]) doc["otherOff"] = c.otherOff;
  if (c.otherOn[0]) doc["otherOn"] = c.otherOn;
  doc["sleepMin"] = c.sleepMin;
  doc["padCols"] = c.padCols;
  doc["model"] = c.model;
  doc["wifiPower"] = c.wifiPower;
  doc["presetSave"] = c.presetSave;
  doc["dial1Right"] = c.dial1Right;
  if (c.toyOrderCount) { JsonArray o = doc["toyOrder"].to<JsonArray>(); for (int i = 0; i < c.toyOrderCount; i++) o.add(c.toyOrder[i]); }
  doc["pagePass"] = c.pagePass;
  JsonArray L = doc["lights"].to<JsonArray>();
  for (int i = 0; i < c.lightCount; i++) L.add(c.lights[i]);
  JsonObject S = doc["strips"].to<JsonObject>();
  for (int i = 0; i < c.lightCount; i++) {
    if (!c.toyFrom[i] && c.toyTo[i] < 0 && !c.walls[i][0]) continue;
    JsonObject o = S[c.lights[i]].to<JsonObject>();
    o["from"] = c.toyFrom[i]; o["to"] = c.toyTo[i]; o["walls"] = c.walls[i];
  }
  doc["barRepeat"] = c.barRepeat;
  JsonArray D = doc["dials"].to<JsonArray>();
  for (int i = 0; i < 2; i++) {
    JsonObject d = D.add<JsonObject>();
    d["a"] = c.dial[i].a; d["b"] = c.dial[i].b; d["sw"] = c.dial[i].sw;
    d["rev"] = c.dial[i].rev;
    d["role"] = roleId(c.dial[i].role);
    d["step"] = c.dial[i].step;
    actionToJson(c.dial[i].push, d["push"].to<JsonObject>());
    actionToJson(c.dial[i].hold, d["hold"].to<JsonObject>());
  }
  JsonArray K = doc["keys"].to<JsonArray>();
  for (int i = 0; i < c.keyCount; i++) {
    JsonObject k = K.add<JsonObject>();
    k["pin"] = c.key[i].pin;
    k["name"] = c.key[i].name;
    actionToJson(c.key[i].press, k["press"].to<JsonObject>());
    actionToJson(c.key[i].hold, k["hold"].to<JsonObject>());
    JsonArray X, A;                            // only keys that have them get a "clicks" or "also" list
    for (int j = 0; j < c.clickCount; j++) {
      if (c.clicks[j].key != i) continue;
      if (c.clicks[j].n >= MIN_CLICK_N) {
        if (X.isNull()) X = k["clicks"].to<JsonArray>();
        JsonObject o = X.add<JsonObject>();
        o["c"] = c.clicks[j].n;
        actionToJson(c.clicks[j].act, o["do"].to<JsonObject>());
      } else {                                 // "and also": another action after the press (or hold)
        if (A.isNull()) A = k["also"].to<JsonArray>();
        JsonObject o = A.add<JsonObject>();
        o["h"] = c.clicks[j].n == 0;
        actionToJson(c.clicks[j].act, o["do"].to<JsonObject>());
      }
    }
  }
}

// Reads settings over `base` (missing fields keep base values).
inline void fromJson(JsonVariantConst doc, Config& c) {
  c.led = doc["led"] | c.led;
  c.ledInv = doc["ledInv"] | c.ledInv;
  c.toyMode = doc["toyMode"] | c.toyMode;
  if (c.toyMode >= TOY_MODES) c.toyMode = 0;
  c.toyTarget = doc["toyTarget"] | c.toyTarget;
  { int b = doc["briMin"] | (int)c.briMin; c.briMin = (uint8_t)(b < 1 ? 1 : b > 128 ? 128 : b); }
  c.toyDual = doc["toyDual"] | c.toyDual; c.selfPlay = doc["selfPlay"] | c.selfPlay;
  c.toyFlip = doc["toyFlip"] | c.toyFlip;
  c.toyResetClicks = doc["toyResetClicks"] | c.toyResetClicks;
  if (c.toyResetClicks != 0 && c.toyResetClicks != 2 && c.toyResetClicks != 3) c.toyResetClicks = 3;
  c.toyLightClicks = doc["toyLightClicks"] | c.toyLightClicks;
  if (c.toyLightClicks != 0 && c.toyLightClicks != 2 && c.toyLightClicks != 3) c.toyLightClicks = 2;
  if (c.toyLightClicks == c.toyResetClicks) c.toyLightClicks = 0;   // one job per click count
  { int b = doc["batPin"] | (int)c.batPin; c.batPin = (int8_t)(b < -1 || b > 48 ? -1 : b); c.batMode = (doc["batMode"] | (int)c.batMode) == 1 ? 1 : 0; }
  c.otherWithAll = doc["otherAll"] | c.otherWithAll;
  c.deep = doc["deep"] | c.deep;
  if (doc["otherOff"].is<const char*>()) copyStr(c.otherOff, sizeof(c.otherOff), doc["otherOff"]);
  if (doc["otherOn"].is<const char*>()) copyStr(c.otherOn, sizeof(c.otherOn), doc["otherOn"]);
  { int m = doc["sleepMin"] | (int)c.sleepMin; c.sleepMin = (uint8_t)(m < 0 ? 0 : m > 240 ? 240 : m); }
  c.padCols = doc["padCols"] | c.padCols;
  { int m = doc["model"] | (int)c.model; c.model = (uint8_t)(m < 0 || m > 2 ? 0 : m); }
  c.wifiPower = doc["wifiPower"] | c.wifiPower;
  if (c.wifiPower > 4) c.wifiPower = 0;
  c.presetSave = doc["presetSave"] | c.presetSave;
  if (c.presetSave > 2) c.presetSave = 1;
  if (c.padCols < 1 || c.padCols > 8) c.padCols = 3;
  c.dial1Right = doc["dial1Right"] | c.dial1Right;
  if (doc["toyOrder"].is<JsonArrayConst>()) {   // known modes only, each once; empty = all of them
    c.toyOrderCount = 0;
    for (JsonVariantConst v : doc["toyOrder"].as<JsonArrayConst>()) {
      int m = v | -1;
      if (m < 0 || m >= TOY_MODES || m == TOY_WANDER || m == TOY_SWING || c.toyOrderCount >= TOY_MODES) continue;
      bool dup = false; for (int i = 0; i < c.toyOrderCount; i++) if (c.toyOrder[i] == m) dup = true;
      if (!dup) c.toyOrder[c.toyOrderCount++] = (uint8_t)m;
    }
  }
  if (c.toyTarget < -2 || c.toyTarget >= MAX_LIGHTS) c.toyTarget = 0;
  if (doc["pagePass"].is<const char*>()) copyStr(c.pagePass, sizeof(c.pagePass), doc["pagePass"]);
  if (doc["lights"].is<JsonArrayConst>()) {
    c.lightCount = 0;
    for (JsonVariantConst v : doc["lights"].as<JsonArrayConst>()) {
      const char* s = v | "";
      if (s[0] && c.lightCount < MAX_LIGHTS) copyStr(c.lights[c.lightCount++], sizeof(c.lights[0]), s);
    }
  }
  if (doc["strips"].is<JsonObjectConst>() || doc["lights"].is<JsonArrayConst>()) {
    JsonObjectConst S = doc["strips"];
    for (int i = 0; i < MAX_LIGHTS; i++) {
      JsonVariantConst o = i < c.lightCount ? S[c.lights[i]] : JsonVariantConst();
      int f = o["from"] | 0, t = o["to"] | -1;
      if (f < 0) f = 0; if (f > 5000) f = 5000;
      if (t < f) t = -1; if (t > 5000) t = 5000;
      c.toyFrom[i] = (int16_t)f; c.toyTo[i] = (int16_t)t;
      copyStr(c.walls[i], sizeof(c.walls[0]), o["walls"] | "");
    }
  }
  c.barRepeat = doc["barRepeat"] | c.barRepeat;
  if (doc["dials"].is<JsonArrayConst>()) {
    int i = 0;
    for (JsonVariantConst d : doc["dials"].as<JsonArrayConst>()) {
      if (i >= 2) break;
      Dial& x = c.dial[i++];
      x.a = d["a"] | x.a; x.b = d["b"] | x.b; x.sw = d["sw"] | x.sw;
      x.rev = d["rev"] | x.rev;
      if (d["role"].is<const char*>()) x.role = roleFromId(d["role"]);
      { int s = d["step"] | (int)x.step; x.step = (uint8_t)(s < 0 ? 0 : s > 64 ? 64 : s); }
      if (!d["push"].isNull()) actionFromJson(d["push"], x.push);
      if (!d["hold"].isNull()) actionFromJson(d["hold"], x.hold);
    }
  }
  if (doc["keys"].is<JsonArrayConst>()) {
    c.keyCount = 0;
    c.clickCount = 0;                          // a keys list carries its keys' extra clicks: start them afresh too
    for (JsonVariantConst k : doc["keys"].as<JsonArrayConst>()) {
      if (c.keyCount >= MAX_KEYS) break;
      int ki = c.keyCount;
      Key& x = c.key[c.keyCount++];
      x = Key();
      x.pin = k["pin"] | -1;
      copyStr(x.name, sizeof(x.name), k["name"] | "");
      actionFromJson(k["press"], x.press);
      actionFromJson(k["hold"], x.hold);
      // Extra clicks: 2-5 presses only, one action per count per key, an empty action skipped, and never more
      // than MAX_CLICKS in all (a hand-edited or older file can't overflow the list).
      if (k["clicks"].is<JsonArrayConst>())
        for (JsonVariantConst o : k["clicks"].as<JsonArrayConst>()) {
          if (c.clickCount >= MAX_CLICKS) break;
          int n = o["c"] | 0;
          if (n < MIN_CLICK_N || n > MAX_CLICK_N || clicksFor(c, ki, n)) continue;
          Clicks& e = c.clicks[c.clickCount];
          e = Clicks();
          e.key = (int8_t)ki; e.n = (uint8_t)n;
          actionFromJson(o["do"], e.act);
          if (e.act.a == Act::None) continue;
          c.clickCount++;
        }
      // "And also": more actions that run after the key's press (or hold), from the same list of MAX_CLICKS.
      // A key can have several; an empty one is skipped.
      if (k["also"].is<JsonArrayConst>())
        for (JsonVariantConst o : k["also"].as<JsonArrayConst>()) {
          if (c.clickCount >= MAX_CLICKS) break;
          Clicks& e = c.clicks[c.clickCount];
          e = Clicks();
          e.key = (int8_t)ki; e.n = (o["h"] | false) ? 0 : 1;
          actionFromJson(o["do"], e.act);
          if (e.act.a == Act::None) continue;
          c.clickCount++;
        }
    }
  }
}

// ---------------- Web addresses ----------------
// A list of web addresses, one per line (spaces and line breaks both separate them). Calls fn(start, length)
// for each web address (see isUrlWord) and returns how many there were. Anything else in the
// text (a leftover POST body, stray words) is skipped. The "Call web addresses" action keeps its list in the
// address field and, for GET, carries on into the body field.
// A web address in a list: http:// or https:// and the rest, or the short form without the http:// (the page
// writes Shelly addresses that way so more fit): an address or name with a dot (or a :port) before the first
// "/", like 192.168.1.104/relay/0?turn=off. The pad puts http:// back in front when it calls it.
inline bool hasScheme(const char* b, size_t len) { return len >= 8 && (!strncmp(b, "http://", 7) || !strncmp(b, "https://", 8)); }
inline bool isUrlWord(const char* b, size_t len) {
  if (hasScheme(b, len)) return true;
  size_t slash = 0; bool dot = false;
  while (slash < len && b[slash] != '/') {
    char c = b[slash];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':')) return false;
    if (c == '.' || c == ':') dot = true;
    slash++;
  }
  return slash > 0 && slash < len && dot && ((b[0] >= '0' && b[0] <= '9') || (b[0] >= 'a' && b[0] <= 'z') || (b[0] >= 'A' && b[0] <= 'Z'));
}
template <typename F> inline int eachUrl(const char* s, F fn) {
  int n = 0;
  while (s && *s) {
    while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    const char* b = s;
    while (*s && *s != ' ' && *s != '\n' && *s != '\r' && *s != '\t') s++;
    size_t len = (size_t)(s - b);
    if (isUrlWord(b, len)) { fn(b, len); n++; }
  }
  return n;
}
// Every word in a list must be a web address: says which one isn't, for the Save message.
inline bool urlsOk(const char* s, char* bad, size_t cap) {
  while (s && *s) {
    while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    const char* b = s;
    while (*s && *s != ' ' && *s != '\n' && *s != '\r' && *s != '\t') s++;
    size_t len = (size_t)(s - b);
    if (len && !isUrlWord(b, len)) {
      size_t k = len < cap - 1 ? len : cap - 1; memcpy(bad, b, k); bad[k] = 0; return false;
    }
  }
  return true;
}

// ---------------- Battery ----------------
// Pins that can measure a voltage while Wi-Fi is on (ADC1): ESP32-S3 GPIO 1-10, ESP32-C3 GPIO 0-4,
// classic ESP32 GPIO 32-39.
inline bool batPinOk(const Board& b, int pin) {
  if (!strcmp(b.id, "s3")) return pin >= 1 && pin <= 10;
  if (!strcmp(b.id, "c3")) return pin >= 0 && pin <= 4;
  return pin >= 32 && pin <= 39;
}
// How full a lithium cell is from its resting voltage (millivolts): 4.2 V = 100, 3.3 V = 0. Rough by
// nature: the voltage sags under load and the middle of the curve is flat.
inline int batPercent(int mv) {
  static const int V[] = {3300, 3500, 3600, 3700, 3800, 4000, 4200};
  static const int P[] = {0,    12,   25,   40,   55,   80,   100};
  if (mv <= V[0]) return 0;
  for (int i = 1; i < 7; i++) if (mv <= V[i]) return P[i - 1] + (P[i] - P[i - 1]) * (mv - V[i - 1]) / (V[i] - V[i - 1]);
  return 100;
}
// What the pad makes of one reading. pinMv = millivolts at the pin, which sits at half the measured line
// (two equal resistors). mode 0: the line is the board's 5V pin, which carries USB's 5 V when plugged in and
// the battery minus a diode's 0.3 V when not. mode 1: the line is the battery itself.
struct BatState { bool usb; int mv; int pct; };
inline BatState batRead(int pinMv, int mode) {
  BatState s; int line = pinMv * 2;
  if (mode == 0) { s.usb = line > 4500; s.mv = s.usb ? 0 : line + 300; }
  else { s.usb = false; s.mv = line; }
  s.pct = s.usb ? -1 : batPercent(s.mv);
  return s;
}

// Checks pins: allowed on this board and not used twice. Writes a reason into err.
inline bool validate(const Config& c, const Board& b, char* err, size_t cap) {
  int used[64]; int n = 0;
  auto check = [&](int pin, const char* what) -> bool {
    if (pin < 0) return true;                         // unused
    if (!pinAllowed(b, pin)) { snprintf(err, cap, "%s: GPIO %d can't be used on the %s", what, pin, b.name); return false; }
    for (int i = 0; i < n; i++) if (used[i] == pin) { snprintf(err, cap, "%s: GPIO %d is already used by another control", what, pin); return false; }
    used[n++] = pin;
    return true;
  };
  char what[40];
  for (int i = 0; i < 2; i++) {
    snprintf(what, sizeof(what), "Dial %d A", i + 1);    if (!check(c.dial[i].a, what)) return false;
    snprintf(what, sizeof(what), "Dial %d B", i + 1);    if (!check(c.dial[i].b, what)) return false;
    snprintf(what, sizeof(what), "Dial %d push", i + 1); if (!check(c.dial[i].sw, what)) return false;
    if ((c.dial[i].a < 0) != (c.dial[i].b < 0)) { snprintf(err, cap, "Dial %d needs both A and B pins (or neither)", i + 1); return false; }
  }
  for (int i = 0; i < c.keyCount; i++) {
    snprintf(what, sizeof(what), "%s", c.key[i].name[0] ? c.key[i].name : "Key");
    if (!check(c.key[i].pin, what)) return false;
  }
  // keyboard actions: say so on Save if a shortcut or media key isn't one I know
  auto kbOk = [&](const Action& a, const char* who) -> bool {
    KeyCombo k;
    if (a.a == Act::Keys && !parseKeys(a.text, k)) { snprintf(err, cap, "%s: \"%s\" isn't a shortcut I know (try ctrl+shift+m)", who, a.text); return false; }
    if (a.a == Act::Media && !mediaUsage(a.text)) { snprintf(err, cap, "%s: pick a volume or media key", who); return false; }
    return true;
  };
  for (int i = 0; i < 2; i++) {
    snprintf(what, sizeof(what), "Dial %d", i + 1);
    if (!kbOk(c.dial[i].push, what) || !kbOk(c.dial[i].hold, what)) return false;
  }
  for (int i = 0; i < c.keyCount; i++) {
    snprintf(what, sizeof(what), "%s", c.key[i].name[0] ? c.key[i].name : "Key");
    if (!kbOk(c.key[i].press, what) || !kbOk(c.key[i].hold, what)) return false;
  }
  char bad[40];
  auto urlOk = [&](const Action& a, const char* who) -> bool {
    if (a.a != Act::Url) return true;
    if (!urlsOk(a.text, bad, sizeof bad) || (strcmp(a.text2, "POST") != 0 && !urlsOk(a.body, bad, sizeof bad))) { snprintf(err, cap, "%s: \"%s\" isn't a web address (start it with http://)", who, bad); return false; }
    if (!eachUrl(a.text, [](const char*, size_t) {})) { snprintf(err, cap, "%s: add a web address, starting with http://", who); return false; }
    return true;
  };
  for (int i = 0; i < 2; i++) {
    snprintf(what, sizeof(what), "Dial %d", i + 1);
    if (!urlOk(c.dial[i].push, what) || !urlOk(c.dial[i].hold, what)) return false;
  }
  for (int i = 0; i < c.keyCount; i++) {
    snprintf(what, sizeof(what), "%s", c.key[i].name[0] ? c.key[i].name : "Key");
    if (!urlOk(c.key[i].press, what) || !urlOk(c.key[i].hold, what)) return false;
  }
  if (!urlsOk(c.otherOff, bad, sizeof bad) || !urlsOk(c.otherOn, bad, sizeof bad)) { snprintf(err, cap, "Other lights: \"%s\" isn't a web address (start it with http://)", bad); return false; }
  for (int i = 0; i < c.clickCount; i++) {
    const Clicks& e = c.clicks[i];
    if (e.key < 0 || e.key >= c.keyCount) continue;
    if (e.n >= MIN_CLICK_N) snprintf(what, sizeof(what), "%.24s, %d clicks", c.key[e.key].name[0] ? c.key[e.key].name : "Key", e.n);
    else snprintf(what, sizeof(what), "%.24s, and also", c.key[e.key].name[0] ? c.key[e.key].name : "Key");
    if (!kbOk(e.act, what) || !urlOk(e.act, what)) return false;
  }
  if (c.batPin >= 0) {                       // the battery pin: one that can measure while Wi-Fi is on, and free
    if (!batPinOk(b, c.batPin)) { snprintf(err, cap, "Battery level: GPIO %d can't measure a voltage on the %s", c.batPin, b.name); return false; }
    if (c.batPin == c.led) { snprintf(err, cap, "Battery level: GPIO %d is the LED", c.batPin); return false; }
    for (int i = 0; i < n; i++) if (used[i] == c.batPin) { snprintf(err, cap, "Battery level: GPIO %d is already used by a key or dial", c.batPin); return false; }
  }
  err[0] = 0;
  return true;
}

// Checked when settings are saved, not when they're loaded (so settings saved before this still load): the pad
// only calls plain http:// addresses (no room to check a secure site's certificate), and it used to take an
// https:// one and then fail without a word. Says where one is.
inline bool hasHttps(const char* s) {
  for (const char* p0 = s; s && *s; s++) {
    if (s != p0 && s[-1] != ' ' && s[-1] != '\n' && s[-1] != '\r' && s[-1] != '\t') continue;   // an address's start only
    int k = 0;
    while (k < 8 && s[k] && ((s[k] | (k < 5 ? 0x20 : 0)) == "https://"[k])) k++;
    if (k == 8) return true;
  }
  return false;
}
inline bool noHttps(const Config& c, char* err, size_t cap) {
  const char* where = nullptr;
  auto check = [&](const Action& a, const char* who) { if (!where && a.a == Act::Url && (hasHttps(a.text) || hasHttps(a.body))) where = who; };
  for (int i = 0; i < 2; i++) { check(c.dial[i].push, i ? "Dial 2" : "Dial 1"); check(c.dial[i].hold, i ? "Dial 2" : "Dial 1"); }
  for (int i = 0; i < c.keyCount && !where; i++) {
    check(c.key[i].press, c.key[i].name[0] ? c.key[i].name : "A key"); check(c.key[i].hold, c.key[i].name[0] ? c.key[i].name : "A key");
  }
  for (int i = 0; i < c.clickCount && !where; i++)
    if (c.clicks[i].key >= 0 && c.clicks[i].key < c.keyCount) check(c.clicks[i].act, c.key[c.clicks[i].key].name[0] ? c.key[c.clicks[i].key].name : "A key");
  if (!where && (hasHttps(c.otherOff) || hasHttps(c.otherOn))) where = "Other lights";
  if (!where) return true;
  snprintf(err, cap, "%.24s: the pad can't call https:// addresses. Use http:// instead", where);
  return false;
}

// True if anything that needs a restart (pins, LED) changed.// True if anything that needs a restart (pins, LED) changed.
inline bool pinsChanged(const Config& x, const Config& y) {
  if (x.led != y.led || x.ledInv != y.ledInv || x.keyCount != y.keyCount || x.batPin != y.batPin) return true;
  for (int i = 0; i < 2; i++)
    if (x.dial[i].a != y.dial[i].a || x.dial[i].b != y.dial[i].b || x.dial[i].sw != y.dial[i].sw) return true;
  for (int i = 0; i < x.keyCount; i++) if (x.key[i].pin != y.key[i].pin) return true;
  return false;
}

}  // namespace cfg
