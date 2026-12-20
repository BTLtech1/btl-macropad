#include "../BTL_Macropad/panel_logic.h"
#include <cassert>
#include <cstdio>
using namespace panel;

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int feedSeq(DetentCounter& d, const uint8_t* s, int n) { int t = 0; for (int i = 0; i < n; i++) t += d.feed(s[i]); return t; }

int main() {
  // One clockwise click: 3 -> 2 -> 0 -> 1 -> 3 (A leads)
  const uint8_t cw[] = {2, 0, 1, 3};
  const uint8_t ccw[] = {1, 0, 2, 3};
  DetentCounter d;
  CHECK(feedSeq(d, cw, 4) == 1);
  CHECK(feedSeq(d, ccw, 4) == -1);
  // 5 clicks each way
  int t = 0; for (int i = 0; i < 5; i++) t += feedSeq(d, cw, 4); CHECK(t == 5);
  t = 0; for (int i = 0; i < 5; i++) t += feedSeq(d, ccw, 4); CHECK(t == -5);
  // Bounce mid-click (2->0->2->0) still one click
  const uint8_t bouncy[] = {2, 0, 2, 0, 1, 3};
  CHECK(feedSeq(d, bouncy, 6) == 1);
  // Half turn then back: no click
  const uint8_t wobble[] = {2, 0, 2, 3};
  CHECK(feedSeq(d, wobble, 4) == 0);
  // Bounce at rest position: no click
  const uint8_t restBounce[] = {2, 3, 2, 3};
  CHECK(feedSeq(d, restBounce, 4) == 0);
  // Half-step dial: each click is only half the cycle (3 -> 2 -> 0, then 0 -> 1 -> 3)
  const uint8_t h1[] = {2, 0}, h2[] = {1, 3};
  DetentCounter hs;                                  // not yet known as half-step: every other click is lost
  CHECK(feedSeq(hs, h1, 2) == 0 && feedSeq(hs, h2, 2) == 1);
  hs.half = true;                                    // once known: every click counts, both ways
  t = 0; for (int i = 0; i < 4; i++) { t += feedSeq(hs, h1, 2); t += feedSeq(hs, h2, 2); } CHECK(t == 8);
  hs.state = 3; t = 0;
  { const uint8_t back[] = {1, 0, 2, 3}; t = feedSeq(hs, back, 4); } CHECK(t == -2);
  // a full-step dial marked half by mistake would count 2 per click, so the firmware only sets half
  // after seeing the dial come to rest in both places
  // Missed transition (3 -> 0 skips) does not create a click by itself
  const uint8_t skip[] = {0, 3};
  CHECK(feedSeq(d, skip, 2) == 0);

  // Acceleration
  CHECK(accelSteps(1, 500) == 1);
  CHECK(accelSteps(1, 60) == 2);
  CHECK(accelSteps(-1, 10) == -4);

  // State parsing (trimmed real WLED /json/state shape)
  const char* js = "{\"on\":false,\"bri\":77,\"transition\":7,\"ps\":-1,\"seg\":[{\"id\":0,\"start\":0,\"stop\":50,"
                   "\"bri\":255,\"fx\":28,\"sx\":201,\"ix\":128,\"rev\":true,\"mi\":false,\"on\":true}]}";
  LightState st;
  CHECK(parseState(js, st));
  CHECK(st.on == false);
  CHECK(st.bri == 77);
  CHECK(st.speed == 201);
  CHECK(st.reverse == true);
  CHECK(st.mirror == false);
  CHECK(!parseState("garbage", st));

  // A light's whole look, for the lights that copy the main one: sliders and switches too (a real state from WLED 16.0.1)
  { const char* main = "{\"on\":true,\"bri\":117,\"ps\":2,\"udpn\":{\"send\":true,\"recv\":true},\"lor\":0,\"mainseg\":0,\"seg\":[{\"id\":0,\"start\":0,\"stop\":300,\"on\":true,"
      "\"col\":[[255,160,0],[0,0,0],[0,0,0]],\"fx\":207,\"sx\":9,\"ix\":200,\"pal\":34,\"c1\":140,\"c2\":80,\"c3\":4,\"sel\":true,\"rev\":false,\"mi\":false,\"o1\":true,\"o2\":true,\"o3\":true,\"si\":0},"
      "{\"id\":1,\"fx\":3,\"sx\":1,\"o2\":false}]}";
    FxLook l, m; char j[160];
    CHECK(!l.ok() && parseLook(main, l) && l.ok());
    CHECK(l.fx == 207 && l.sx == 9 && l.ix == 200 && l.pal == 34 && l.c1 == 140 && l.c2 == 80 && l.c3 == 4 && l.o1 && l.o2 && l.o3);
    payloadLook(j, sizeof j, l);
    CHECK(strcmp(j, "{\"seg\":{\"fx\":207,\"sx\":9,\"ix\":200,\"pal\":34,\"c1\":140,\"c2\":80,\"c3\":4,\"o1\":true,\"o2\":true,\"o3\":true}}") == 0);
    CHECK(parseLook(j, m) && m.same(l));                                        // what's sent reads back the same
    m.o2 = false; CHECK(!m.same(l)); m = l; m.c3 = 5; CHECK(!m.same(l));
    FxLook big; big.fx = 255; big.sx = big.ix = big.pal = big.c1 = big.c2 = 255; big.c3 = 31;
    payloadLook(j, sizeof j, big); CHECK(j[strlen(j) - 1] == '}' && strlen(j) < sizeof j - 1);   // the longest one fits
    char rs[280]; payloadRestart(rs, sizeof rs, big, 250); CHECK(rs[strlen(rs) - 1] == '}' && strlen(rs) < sizeof rs - 1 && strstr(rs, "\"pd\":250,"));
    payloadRestart(rs, sizeof rs, l, -1); CHECK(!strstr(rs, "\"pd\"") && strstr(rs, "[{\"id\":0,\"fx\":0},{\"id\":0,\"fx\":"));
    FxLook solid; solid.fx = 0; payloadRestart(rs, sizeof rs, solid, -1); CHECK(strstr(rs, "\"fx\":1},{\"id\":0,\"fx\":0,"));   // (Solid: away to something else)
    CHECK(!parseLook("{\"on\":true}", m) && !m.ok());
    CHECK(!parseLook("{\"seg\":[{\"fx\":1,\"sx\":2}]}", m) && !m.ok() && !parseLook(nullptr, m)); }

  // Payloads
  char b[96];
  payloadBrightness(b, sizeof b, 300); CHECK(strcmp(b, "{\"on\":true,\"bri\":255}") == 0);
  payloadBrightness(b, sizeof b, -4);  CHECK(strcmp(b, "{\"on\":true,\"bri\":1}") == 0);
  // Music mode: reading a light's AudioReactive settings out of /json/cfg, and the change that makes it listen
  { const char* off = "{\"rev\":[1,0],\"light\":{\"nl\":{\"mode\":1}},\"if\":{\"sync\":{\"port0\":21324}},\"um\":{\"AudioReactive\":{\"enabled\":false,\"add-palettes\":false,\"digitalmic\":{\"type\":1,\"pin\":[32,15,14,-1]},\"config\":{\"squelch\":10,\"gain\":60,\"AGC\":0},\"sync\":{\"port\":11988,\"mode\":0}}}}";
    MusicCfg m = parseMusicCfg(off); CHECK(m.supported && !m.enabled && m.mode == 0 && !musicReady(m));
    const char* on = "{\"light\":{\"nl\":{\"mode\":1}},\"um\":{\"AudioReactive\":{\"enabled\":true,\"sync\":{\"port\":11988,\"mode\":2}}}}";
    m = parseMusicCfg(on); CHECK(m.supported && m.enabled && m.mode == 2 && musicReady(m));
    const char* sendOnly = "{\"um\":{\"AudioReactive\":{\"enabled\":true,\"sync\":{\"port\":11988,\"mode\":1}}}}";
    m = parseMusicCfg(sendOnly); CHECK(m.enabled && m.mode == 1 && !musicReady(m));      // has a mic and sends, but doesn't listen
    const char* halfOn = "{\"um\":{\"AudioReactive\":{\"enabled\":false,\"sync\":{\"port\":11988,\"mode\":2}}}}";
    CHECK(!musicReady(parseMusicCfg(halfOn)));                                             // receive set, but the usermod is switched off
    m = parseMusicCfg("{\"light\":{\"nl\":{\"mode\":1}},\"um\":{}}"); CHECK(!m.supported && !musicReady(m));   // WLED without audio
    CHECK(!parseMusicCfg(nullptr).supported && !parseMusicCfg("").supported);
    payloadMusicCfg(b, sizeof b, 0); CHECK(strcmp(b, "{\"um\":{\"AudioReactive\":{\"enabled\":true,\"sync\":{\"mode\":2}}}}") == 0);
    payloadMusicCfg(b, sizeof b, 1); CHECK(strstr(b, "\"mode\":3") != nullptr);            // keeps "send" for a light with a mic
    payloadMusicCfg(b, sizeof b, 2); CHECK(strstr(b, "\"mode\":2") != nullptr); }
  payloadSpeed(b, sizeof b, true, 140); CHECK(strcmp(b, "{\"seg\":{\"sx\":140}}") == 0);
  payloadSpeed(b, sizeof b, false, 140); CHECK(strcmp(b, "{\"seg\":[{\"id\":0,\"sx\":140}]}") == 0);
  payloadReverse(b, sizeof b, true, true); CHECK(strcmp(b, "{\"seg\":{\"rev\":true}}") == 0);
  payloadMirror(b, sizeof b, true, false); CHECK(strcmp(b, "{\"seg\":{\"mi\":false}}") == 0);
  payloadEffect(b, sizeof b, true, false); CHECK(strcmp(b, "{\"seg\":{\"fx\":\"~-\"}}") == 0);
  payloadToggle(b, sizeof b); CHECK(strcmp(b, "{\"on\":\"t\"}") == 0);

  // Buttons: bounce, short, long
  Button btn; uint32_t t0 = 1000; Press p; int shorts = 0, longs = 0;
  bool seq[] = {false, true, false, true, false}; // bouncy press
  for (int i = 0; i < 5; i++) { p = btn.update(seq[i], t0 + i); if (p == Press::Short) shorts++; }
  for (uint32_t ms = 10; ms < 200; ms++) { p = btn.update(false, t0 + ms); if (p == Press::Short) shorts++; if (p == Press::Long) longs++; }
  for (uint32_t ms = 200; ms < 300; ms++) { p = btn.update(true, t0 + ms); if (p == Press::Short) shorts++; if (p == Press::Long) longs++; }
  CHECK(shorts == 1 && longs == 0);
  shorts = longs = 0;
  for (uint32_t ms = 300; ms < 1500; ms++) { p = btn.update(false, t0 + ms); if (p == Press::Short) shorts++; if (p == Press::Long) longs++; }
  for (uint32_t ms = 1500; ms < 1600; ms++) { p = btn.update(true, t0 + ms); if (p == Press::Short) shorts++; if (p == Press::Long) longs++; }
  CHECK(shorts == 0 && longs == 1);

  // Quick presses (keys with extra click actions)
  { Clicker k;                                              // a key with no extra clicks acts on every press at once
    CHECK(k.click(1000, 1) == 1 && k.click(1100, 1) == 1 && k.poll(5000, false, 350) == 0); }
  { Clicker k;                                              // up to 3 presses: 1 press waits, then acts when the time runs out
    CHECK(k.click(1000, 3) == 0);
    CHECK(k.poll(1200, false, 350) == 0);                   // still inside the wait
    CHECK(k.poll(1350, false, 350) == 1);                   // nothing more came: one press
    CHECK(k.poll(2000, false, 350) == 0); }                 // and only once
  { Clicker k;                                              // 2 presses, then nothing: 2
    CHECK(k.click(1000, 3) == 0 && k.click(1200, 3) == 0 && k.poll(1500, false, 350) == 0 && k.poll(1550, false, 350) == 2); }
  { Clicker k;                                              // reaching the highest count acts at once, no wait
    CHECK(k.click(1000, 3) == 0 && k.click(1200, 3) == 0 && k.click(1400, 3) == 3 && k.poll(9000, false, 350) == 0); }
  { Clicker k;                                              // a slow press: held down past the wait still counts as part of the run
    CHECK(k.click(1000, 2) == 0 && k.poll(1500, true, 350) == 0 && k.click(1600, 2) == 2); }
  { Clicker k;                                              // cancelled (the key was held for its hold action): nothing fires
    CHECK(k.click(1000, 4) == 0); k.cancel(); CHECK(k.poll(5000, false, 350) == 0); }

  // ---- Move dial ----
  // Parse fx / segment range / offset
  const char* js2 = "{\"on\":true,\"bri\":128,\"seg\":[{\"id\":0,\"start\":50,\"stop\":150,\"len\":100,"
                    "\"of\":7,\"fx\":38,\"sx\":128,\"rev\":false,\"mi\":false},"
                    "{\"id\":1,\"start\":150,\"stop\":300,\"of\":0,\"fx\":0}]}";
  LightState s2;
  CHECK(parseState(js2, s2));
  CHECK(s2.fx == 38);
  CHECK(s2.segStart == 50 && s2.segStop == 150);   // first segment, not the second
  CHECK(s2.offset == 7);

  // Mode cycling wraps
  MoveMode m = MoveMode::Direction;
  m = nextMode(m); CHECK(m == MoveMode::Slide);
  m = nextMode(m); CHECK(m == MoveMode::Fill);
  m = nextMode(m); CHECK(m == MoveMode::Shift);
  m = nextMode(m); CHECK(m == MoveMode::Direction);

  // Slide stays inside the segment
  CHECK(slideClamp(-10, 20, 0, 300) == 0);
  CHECK(slideClamp(290, 20, 0, 300) == 280);
  CHECK(slideClamp(100, 20, 50, 150) == 100);
  CHECK(slideClamp(10, 20, 50, 150) == 50);
  CHECK(slideClamp(500, 200, 50, 150) == 50);     // block wider than segment
  // Wrap for Shift
  CHECK(wrapMod(-3, 300) == 297);
  CHECK(wrapMod(305, 300) == 5);
  CHECK(wrapMod(4, 0) == 0);

  // Payloads
  payloadWindow(b, sizeof b, 120, 140);
  CHECK(strcmp(b, "{\"seg\":[{\"id\":0,\"start\":120,\"stop\":140}]}") == 0);
  payloadFill(b, sizeof b, true, 150);
  CHECK(strcmp(b, "{\"seg\":{\"fx\":98,\"ix\":100}}") == 0);
  payloadFill(b, sizeof b, false, -5);
  CHECK(strcmp(b, "{\"seg\":[{\"id\":0,\"fx\":98,\"ix\":0}]}") == 0);
  payloadFx(b, sizeof b, true, 38);
  CHECK(strcmp(b, "{\"seg\":{\"fx\":38}}") == 0);
  payloadOffset(b, sizeof b, true, 45);
  CHECK(strcmp(b, "{\"seg\":{\"of\":45}}") == 0);

  // Which light: all -> light 1 -> light 2 ... -> all; with one light (or none) there's nothing to pick
  CHECK(nextAim(-1, 3) == 0 && nextAim(0, 3) == 1 && nextAim(1, 3) == 2 && nextAim(2, 3) == -1);
  CHECK(nextAim(-1, 2) == 0 && nextAim(0, 2) == 1 && nextAim(1, 2) == -1);
  CHECK(nextAim(-1, 1) == -1 && nextAim(0, 1) == -1 && nextAim(-1, 0) == -1 && nextAim(7, 3) == -1);
  // held + a key: key 1 = light 1; a key past the last light = all
  CHECK(aimForKey(0, 3) == 0 && aimForKey(2, 3) == 2 && aimForKey(3, 3) == -1 && aimForKey(8, 2) == -1 && aimForKey(0, 1) == -1 && aimForKey(-1, 3) == -1);
  // a light that's been removed from the settings can't stay picked
  CHECK(cleanAim(2, 3) == 2 && cleanAim(2, 2) == -1 && cleanAim(-1, 3) == -1 && cleanAim(0, 1) == -1 && cleanAim(-5, 3) == -1);

  // deeper colours: WLED's colour mix (each channel to the power 2.2), brightest channel kept
  { uint8_t px[] = {255,128,0,  38,140,117,  128,128,128,  255,0,0,  0,0,0,  80,40,0};
    deepenPixels(px, 6);
    CHECK(px[0] == 255 && px[1] == 56 && px[2] == 0);                      // orange: exactly as WLED shows it
    CHECK(px[3] == 8 && px[4] == 140 && px[5] == 94);                      // teal: WLED's mix, same brightness
    CHECK(px[6] == 128 && px[7] == 128 && px[8] == 128);                   // grey stays grey, no darker
    CHECK(px[9] == 255 && px[10] == 0 && px[11] == 0);                     // pure colours unchanged
    CHECK(px[12] == 0 && px[13] == 0 && px[14] == 0);                      // black stays black
    CHECK(px[15] == 80 && px[16] == 18 && px[17] == 0); }                  // a dim fade keeps its brightness

  // Next / Previous effect step over the flashing ones (and WLED's unused numbers)
  { uint8_t skip[FX_MAX / 8];
    const char* eff = "[\"Solid\",\"Blink\",\"Breathe\",\"Wipe\",\"Strobe\",\"Strobe Rainbow\",\"Strobe Mega\",\"Blink Rainbow\",\"Android\",\"Chase Flash\",\"RSVD\",\"Lightning\",\"Say \\\"hi\\\"\",\"-\",\"Candle\"]";
    int n = fxReadNames(eff, skip);
    CHECK(n == 15);
    auto sk = [&](int i) { return (skip[i / 8] >> (i % 8)) & 1; };
    CHECK(!sk(0) && sk(1) && !sk(2) && !sk(3) && sk(4) && sk(5) && sk(6) && sk(7) && !sk(8) && sk(9) && sk(10) && sk(11) && !sk(12) && sk(13) && !sk(14));
    CHECK(fxStep(0, 1, skip, n) == 2 && fxStep(3, 1, skip, n) == 8 && fxStep(8, 1, skip, n) == 12 && fxStep(12, 1, skip, n) == 14);
    CHECK(fxStep(14, 1, skip, n) == 0 && fxStep(0, -1, skip, n) == 14 && fxStep(8, -1, skip, n) == 3);   // round the ends
    CHECK(fxStep(1, 1, skip, n) == 2 && fxStep(99, 1, skip, n) == 2);                                     // from a flashing one, or a number past the list
    uint8_t all[FX_MAX / 8]; CHECK(fxReadNames("[\"Solid\",\"Strobe\"]", all) == 2 && fxStep(0, 1, all, 2) == 0);   // nothing else: stays
    CHECK(fxReadNames("{\"error\":1}", skip) == 0 && fxReadNames(nullptr, skip) == 0); }

  printf(fails ? "%d FAILED\n" : "all tests passed\n", fails);
  return fails != 0;
}
