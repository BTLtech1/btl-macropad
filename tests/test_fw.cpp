#include "../BTL_Macropad/toy_logic.h"
#include <cstdio>
#include <vector>
using namespace toy;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
float apex(int flickClicks) {
  Toy t; t.begin(300); t.setMode(Mode::Fireworks); t.setSeed(7);
  for (int i = 0; i < flickClicks; i++) { t.input(1); t.step(0.01f); }
  float top = 0;
  for (int f = 0; f < 400; f++) { t.step(0.02f); for (auto& r : t.rockets) if (r.live && r.pos > top) top = r.pos; }
  return top;
}
int main() {
  Toy t; t.begin(300); t.setMode(Mode::Fireworks); t.setSeed(3);
  CHECK(!t.moving());
  t.input(1);
  CHECK(t.moving());
  int liveR = 0; for (auto& r : t.rockets) liveR += r.live; CHECK(liveR == 1);
  // rocket climbs, bursts, sparks fade out
  bool burst = false; std::vector<uint8_t> px(900, 0);
  for (int f = 0; f < 50 * 8; f++) {
    t.step(0.02f); render(t, px.data(), 0.02f);
    int s = 0; for (auto& k : t.sparks) s += k.live; if (s > 10) burst = true;
    for (auto& k : t.sparks) if (k.live) CHECK(k.pos >= 0 && k.pos <= 299);
  }
  CHECK(burst);
  CHECK(!t.moving());                    // everything burned out
  // harder flick (more clicks quickly) = higher; a huge flick never leaves the strip
  float a1 = apex(1), a6 = apex(6), a99 = apex(99);
  CHECK(a6 > a1 + 20);
  CHECK(a99 <= 299.0f);
  printf("apex 1 click %.0f, 6 clicks %.0f, 99 clicks %.0f\n", a1, a6, a99);
  // steering down makes it burst lower
  Toy u; u.begin(300); u.setMode(Mode::Fireworks); u.input(1);
  for (int i = 0; i < 5; i++) { u.step(0.02f); u.input(-1); }
  float top = 0; for (int f = 0; f < 300; f++) { u.step(0.02f); for (auto& r : u.rockets) if (r.live && r.pos > top) top = r.pos; }
  CHECK(top < a1);
  // several rockets at once (flicks spaced > 0.6 s apart)
  Toy m; m.begin(300); m.setMode(Mode::Fireworks);
  for (int k = 0; k < 3; k++) { m.input(2); for (int f = 0; f < 35; f++) m.step(0.02f); }
  int lr = 0, ls = 0; for (auto& r : m.rockets) lr += r.live; for (auto& s : m.sparks) ls += s.live;
  CHECK(lr + (ls > 0) >= 2);
  // tiny strip doesn't break
  Toy s; s.begin(5); s.setMode(Mode::Fireworks); s.input(50); std::vector<uint8_t> p5(15, 0);
  for (int f = 0; f < 200; f++) { s.step(0.02f); render(s, p5.data(), 0.02f); }
  printf(fails ? "%d FAILED\n" : "all fireworks tests passed\n", fails);
  // picture: 12 s, flicks of different strength
  Toy v; v.begin(300); v.setMode(Mode::Fireworks); v.setSeed(11);
  std::vector<uint8_t> fr(900, 0), img;
  int flicks[][2] = {{20, 2}, {140, 6}, {200, 1}, {330, 9}, {420, 4}};
  for (int f = 0; f < 600; f++) {
    for (auto& fl : flicks) if (f >= fl[0] && f < fl[0] + fl[1]) v.input(1);
    v.step(0.02f); render(v, fr.data(), 0.02f);
    img.insert(img.end(), fr.begin(), fr.end());
  }
  FILE* o = fopen("fw.ppm", "wb"); fprintf(o, "P6\n300 600\n255\n"); fwrite(img.data(), 1, img.size(), o); fclose(o);
  return fails != 0;
}
