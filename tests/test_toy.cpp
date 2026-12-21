#include "../BTL_Macropad/panel_logic.h"
#include "../BTL_Macropad/toy_logic.h"
#include <cstdio>
#include <vector>
using namespace toy;

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main() {
  // ---- Ball: stays on the strip, bounces, eventually stops ----
  Toy t; t.begin(300);
  CHECK(t.pos > 149 && t.pos < 150);
  t.input(10);                         // big flick right
  CHECK(t.vel > 0);
  bool bounced = false; float minPos = 1e9, maxPos = -1e9;
  for (int i = 0; i < 50 * 30; i++) {  // 30 s at 50 fps
    float before = t.vel;
    t.step(0.02f);
    if (before > 0 && t.vel < 0) bounced = true;
    if (t.pos < minPos) minPos = t.pos;
    if (t.pos > maxPos) maxPos = t.pos;
  }
  CHECK(bounced);
  CHECK(minPos >= 0 && maxPos <= 299);
  CHECK(!t.moving());                  // friction stopped it

  // Max-speed flick on a tiny strip never leaves it
  Toy s; s.begin(10); s.input(1000);
  CHECK(s.vel <= s.p.maxSpeed);
  for (int i = 0; i < 500; i++) { s.step(0.02f); CHECK(s.pos >= 0 && s.pos <= 9); }
  // Long stall is capped (no teleport through walls)
  Toy u; u.begin(300); u.input(10); u.step(5.0f); CHECK(u.pos >= 0 && u.pos <= 299);

  // ---- Follow: moves to target and stops, clamps at ends ----
  Toy f; f.begin(300); f.setMode(Mode::Follow);
  float start = f.pos;
  f.input(5);                          // 5 clicks * 4 LEDs (300 LEDs / 75)
  CHECK(fabsf(f.target - (start + 20)) < 0.01f);
  for (int i = 0; i < 100; i++) f.step(0.02f);
  CHECK(fabsf(f.pos - (start + 20)) < 0.05f);
  { Toy sh; sh.begin(60); sh.setMode(Mode::Follow); float s0 = sh.pos; sh.input(5); CHECK(fabsf(sh.target - (s0 + 10)) < 0.01f); }  // short strip: 2 per click
  CHECK(!f.moving());
  f.input(-100000); CHECK(f.target == 0);
  f.input(100000);  CHECK(f.target == 299);

  // Mode cycle
  Mode m = Mode::Ball; m = next(m); CHECK(m == Mode::Follow);
  m = next(m); CHECK(m == Mode::Paint);
  m = next(m); CHECK(m == Mode::Fireworks);   // Wander (moves on its own) is skipped
  CHECK(usable(Mode::Wander) == Mode::Ball && usable(Mode::Swing) == Mode::Swing && !offered(Mode::Swing));   // Wander is retired (becomes Ball); Swing is an extra: playable, not on the dial
  CHECK(next(Mode::Fireworks) == Mode::Spring);                                                                              // the dial skips Swing
  CHECK(place(Mode::Ball) == 1 && place(Mode::Paint) == 3 && place(Mode::Fireworks) == 4 && place(Mode::Spring) == 5 && place(Mode::Toggle) == 11 && place(Mode::Laser) == 12 && place(Mode::Pacman) == 13 && place(Mode::Beams) == 14 && place(Mode::Fusion) == 15 && place(Mode::Pinball) == 16 && place(Mode::Pong) == 17 && place(Mode::Music) == 18);
  CHECK(next(Mode::Toggle) == Mode::Laser && next(Mode::Laser) == Mode::Pacman && next(Mode::Pacman) == Mode::Beams && next(Mode::Beams) == Mode::Fusion && next(Mode::Fusion) == Mode::Pinball && next(Mode::Pinball) == Mode::Pong && next(Mode::Pong) == Mode::Music && next(Mode::Music) == Mode::MusicBars && next(Mode::MusicBars) == Mode::Matrix && next(Mode::Matrix) == Mode::Finder && next(Mode::Finder) == Mode::Drop && next(Mode::Drop) == Mode::Stacker && next(Mode::Stacker) == Mode::Simon && next(Mode::Simon) == Mode::Rhythm && next(Mode::Rhythm) == Mode::Breakout && next(Mode::Breakout) == Mode::Invaders && next(Mode::Invaders) == Mode::Missile && next(Mode::Missile) == Mode::Jump && next(Mode::Jump) == Mode::Tug && next(Mode::Tug) == Mode::Lander && next(Mode::Lander) == Mode::Kaboom && next(Mode::Kaboom) == Mode::Egg && next(Mode::Egg) == Mode::Ball);   // (Colour drop was added after the LED finder, Stacker after it)
  for (int i = 0; i < 6; i++) m = next(m);      // Spring ... Rain vs Fire
  CHECK(m == Mode::RainVsFire); m = next(m); CHECK(m == Mode::Toggle); m = next(m); CHECK(m == Mode::Laser); m = next(m); CHECK(m == Mode::Pacman); m = next(m); CHECK(m == Mode::Beams); m = next(m); CHECK(m == Mode::Fusion); m = next(m); CHECK(m == Mode::Pinball); m = next(m); CHECK(m == Mode::Pong); m = next(m); CHECK(m == Mode::Music); m = next(m); CHECK(m == Mode::MusicBars); m = next(m); CHECK(m == Mode::Matrix); m = next(m); CHECK(m == Mode::Finder); m = next(m); CHECK(m == Mode::Drop); m = next(m); CHECK(m == Mode::Stacker); m = next(m); CHECK(m == Mode::Simon); m = next(m); CHECK(m == Mode::Rhythm); m = next(m); CHECK(m == Mode::Breakout); m = next(m); CHECK(m == Mode::Invaders); m = next(m); CHECK(m == Mode::Missile); m = next(m); CHECK(m == Mode::Jump); m = next(m); CHECK(m == Mode::Tug); m = next(m); CHECK(m == Mode::Lander); m = next(m); CHECK(m == Mode::Kaboom); m = next(m); CHECK(m == Mode::Egg); m = next(m); CHECK(m == Mode::Ball);

  // ---- Render ----
  std::vector<uint8_t> px(300 * 3, 0);
  Toy r; r.begin(300); r.place(100.0f);
  render(r, px.data(), 0.02f);
  int lit = 0; for (int i = 0; i < 300; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) lit++;
  CHECK(lit >= 1 && lit <= 4);                         // small dot
  CHECK((px[300] | px[301] | px[302]) != 0);           // LED 100 lit
  CHECK((px[0] | px[1] | px[2]) == 0);                 // far LEDs dark
  // Trail fades in Ball mode once the dot moves on
  r.place(200.0f);
  for (int i = 0; i < 50; i++) render(r, px.data(), 0.02f);  // 1 s
  CHECK((px[300] | px[301] | px[302]) == 0);
  // Paint keeps its trail
  std::vector<uint8_t> pp(300 * 3, 0);
  Toy p; p.begin(300); p.setMode(Mode::Paint); p.place(50.0f);
  render(p, pp.data(), 0.02f);
  p.place(250.0f);
  for (int i = 0; i < 50; i++) render(p, pp.data(), 0.02f);
  CHECK((pp[150] | pp[151] | pp[152]) != 0);
  // Edge dot doesn't write outside the buffer (canary)
  std::vector<uint8_t> e(10 * 3 + 3, 0xAB);
  Toy q; q.begin(10); q.place(9.0f);
  for (int i = 0; i < 30; i++) e[i] = 0;
  render(q, e.data(), 0.02f);
  CHECK(e[30] == 0xAB && e[31] == 0xAB && e[32] == 0xAB);

  // HSV basics
  RGB c = hsv(0, 255);   CHECK(c.r == 255 && c.g == 0 && c.b == 0);
  c = hsv(85, 255);      CHECK(c.g == 255 && c.b <= 10);
  c = hsv(170, 255);     CHECK(c.b == 255 && c.r <= 10);
  c = hsv(0, 0);         CHECK(c.r == 0 && c.g == 0 && c.b == 0);

  // ---- DNRGB packets ----
  std::vector<uint8_t> big(600 * 3);
  for (size_t i = 0; i < big.size(); i++) big[i] = (uint8_t)i;
  uint8_t pkt[DNRGB_PACKET];
  int nbytes = buildDnrgb(pkt, 1, 0, big.data(), 600);
  CHECK(nbytes == 4 + 489 * 3);
  CHECK(pkt[0] == 4 && pkt[1] == 1 && pkt[2] == 0 && pkt[3] == 0);
  CHECK(pkt[4] == big[0] && pkt[4 + 488*3 + 2] == big[488*3 + 2]);
  nbytes = buildDnrgb(pkt, 1, 489, big.data(), 600 - 489);
  CHECK(nbytes == 4 + 111 * 3);
  CHECK(pkt[2] == 1 && pkt[3] == (489 & 0xFF));         // 489 = 0x01E9
  CHECK(pkt[4] == big[489 * 3]);

  // ---- Panel helpers added for the macropad ----
  char b[96];
  panel::payloadPreset(b, sizeof b, 3);     CHECK(strcmp(b, "{\"ps\":3}") == 0);
  panel::payloadPresetSave(b, sizeof b, 9); CHECK(strcmp(b, "{\"psave\":9,\"ib\":true,\"sb\":true}") == 0);
  int cnt = 0;
  CHECK(panel::parseLedCount("{\"ver\":\"16.0.1\",\"leds\":{\"count\":300,\"pwr\":0,\"fps\":42},\"str\":false}", cnt));
  CHECK(cnt == 300);
  CHECK(!panel::parseLedCount("{\"ver\":\"x\"}", cnt));

  // Streak: a fast move lights every LED it passed, no gaps
  std::vector<uint8_t> sk(300 * 3, 0);
  Toy z; z.begin(300); z.place(100.0f);
  z.prevPos = 100.0f; z.pos = 110.0f;
  render(z, sk.data(), 0.02f);
  bool gap = false; for (int i = 100; i <= 110; i++) if ((sk[i*3] | sk[i*3+1] | sk[i*3+2]) == 0) gap = true;
  CHECK(!gap);
  // Bounce streak starts at the wall, not across the strip
  Toy wb; wb.begin(300); wb.place(295.0f); wb.vel = 400; wb.step(0.02f);
  CHECK(wb.prevPos == 299.0f && wb.pos < 299.0f && wb.vel < 0);
  // Paint over paint replaces the color at the dot's center
  std::vector<uint8_t> pv(300 * 3, 0);
  Toy pt; pt.begin(300); pt.setMode(Mode::Paint); pt.place(20.0f);
  pt.hueDrift = 0; render(pt, pv.data(), 0.02f);               // red
  pt.hueDrift = 170.0f / 4.0f; render(pt, pv.data(), 0.02f);   // blue on top
  CHECK(pv[60] < 20 && pv[62] > 230);

  // Playlist id: top-level "pl" only (not one inside a segment), -1 when absent
  panel::LightState ps;
  CHECK(panel::parseState("{\"on\":true,\"bri\":90,\"transition\":7,\"ps\":4,\"pl\":3,\"nl\":{\"on\":false},\"seg\":[{\"id\":0,\"start\":0,\"stop\":300,\"fx\":12}]}", ps));
  CHECK(ps.playlist == 3 && ps.fx == 12);
  CHECK(panel::parseState("{\"on\":true,\"bri\":90,\"ps\":4,\"pl\":-1,\"seg\":[{\"id\":0,\"fx\":12}]}", ps));
  CHECK(ps.playlist == -1);
  CHECK(panel::parseState("{\"on\":true,\"bri\":90,\"seg\":[{\"id\":0,\"pl\":5,\"fx\":12}]}", ps));
  CHECK(ps.playlist == -1);
  panel::payloadFx(b, sizeof b, false, 12); CHECK(strcmp(b, "{\"seg\":[{\"id\":0,\"fx\":12}]}") == 0);
  // Paint hue never overflows (hueDrift up to 255.9 * 4)
  std::vector<uint8_t> ph(30 * 3, 0); Toy pz; pz.begin(30); pz.setMode(Mode::Paint); pz.place(10); pz.hueDrift = 255.9f;
  render(pz, ph.data(), 0.02f); CHECK((ph[30] | ph[31] | ph[32]) != 0);

  // Live override read from top level
  panel::LightState lo;
  CHECK(panel::parseState("{\"on\":true,\"bri\":127,\"pl\":-1,\"lor\":2,\"mainseg\":0,\"seg\":[{\"id\":0,\"fx\":6}]}", lo));
  CHECK(lo.liveOverride == 2);
  CHECK(panel::parseState("{\"on\":true,\"bri\":127,\"lor\":0,\"seg\":[{\"id\":0,\"fx\":6}]}", lo));
  CHECK(lo.liveOverride == 0);

  // Same picture on a shorter / longer strip
  { uint8_t src[10 * 3]; for (int i = 0; i < 10; i++) { src[i*3] = (uint8_t)(i * 20); src[i*3+1] = 0; src[i*3+2] = 0; }
    uint8_t half[5 * 3], dbl[20 * 3 + 3]; dbl[60] = 0xAB;
    scaleStrip(src, 10, half, 5);
    CHECK(half[0] == src[3 * 0 + 0] || half[0] == src[3]);                     // first LED from the start
    CHECK(half[12] >= src[24]);                                                // last LED from the end
    scaleStrip(src, 10, dbl, 20);
    CHECK(dbl[0] == src[0] && dbl[57] == src[27] && dbl[60] == 0xAB);           // ends match, no overrun
    for (int i = 1; i < 20; i++) CHECK(dbl[i*3] >= dbl[(i-1)*3]);              // order kept
    // one lit LED on 300 shrunk to 50 always shows, full brightness, moving one LED per 6
    uint8_t big[300 * 3], small[50 * 3];
    for (int at = 0; at < 300; at++) {
      memset(big, 0, sizeof(big)); big[at * 3] = 255;
      scaleStrip(big, 300, small, 50);
      int lit = 0, where = -1; for (int i = 0; i < 50; i++) if (small[i * 3]) { lit++; where = i; }
      if (lit != 1 || small[where * 3] != 255 || where != at / 6) { CHECK(!"dot lost when shrinking"); break; }
    } }

  printf(fails ? "%d FAILED\n" : "all toy tests passed\n", fails);
  return fails != 0;
}
