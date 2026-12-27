// Self-play: Pong, Pinball, Breakout and Egg catch play themselves, and a turned dial takes over.
#include <cstdio>
#include <cmath>
#include <initializer_list>
#include "../BTL_Macropad/toy_logic.h"
using namespace toy;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL line %d (len %d): %s\n", __LINE__, len, #c); } } while (0)
static void run(Toy& t, float sec) { for (int f = 0; f < sec * 50; f++) t.step(0.02f); }

int main() {
  for (int len : {10, 30, 75, 150, 300, 1200}) {
    // off: exactly as before, the game waits for you and then the toy ends
    for (Mode m : {Mode::Pong, Mode::Pinball, Mode::Breakout, Mode::Egg}) {
      Toy t; t.begin(len); t.setSeed(3); t.setMode(m); CHECK(t.canSelfPlay() == (m != Mode::Pinball || len >= 60) && !t.bot(0));
      run(t, 60);
      if (m == Mode::Breakout) CHECK(t.brkServe && !t.moving());
      if (m == Mode::Pong) CHECK(t.pos == 0);
      // on: it never ends by itself, and everything stays on the strip
      if (!t.canSelfPlay()) continue;                       // Pinball on a strip under 60 LEDs waits for a player
      Toy s; s.selfPlay = true; s.begin(len); s.setSeed(3); s.setMode(m);
      for (int f = 0; f < 50 * 200; f++) { s.step(0.02f); if (!(s.moving() && s.pos >= -1.01f && s.pos <= len && s.pos2 >= -0.01f && s.pos2 <= len + 0.01f && std::isfinite(s.pos))) { CHECK(!"left the strip or stopped"); break; } }
    }
    { Toy o; o.begin(len); o.selfPlay = true; o.setMode(Mode::Ball); run(o, 5); CHECK(!o.canSelfPlay() && !o.moving()); }   // other toys: no change

    // Pong: the near paddle returns balls and also misses
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Pong);
      int back = 0, pts = 0; for (int f = 0; f < 50 * 300; f++) { float v = t.pongV; int p = t.pongScore[1]; t.step(0.02f); back += v < 0 && t.pongV > 0; pts += t.pongScore[1] > p; }
      CHECK(back > 15 && pts > 2);
      // a turn of the near dial: yours at once, the computer keeps the far end; after 15 s alone it's the computer's again
      t.input(3); CHECK(!t.bot(0) && !t.two); run(t, 14); CHECK(!t.bot(0)); run(t, 2); CHECK(t.bot(0));
      t.input2(3); CHECK(t.two && t.bot(0) && !t.bot(1)); run(t, 16); CHECK(!t.two); }
    // Breakout: it serves, breaks bricks and loses a ball now and then
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Breakout);
      int bricks = 0; for (int f = 0; f < 50 * 200; f++) { uint16_t m = t.brkMask; t.step(0.02f); bricks += t.brkMask != m; }
      CHECK(bricks > 10);
      while (t.brkServe || t.brkEnd > 0 || t.brkClear > 0) t.step(0.02f);
      t.input(-1); float was = t.target; run(t, 1); CHECK(t.target == was || t.brkServe);                       // it's yours: nothing else moves the paddle
      t.input2(-1); run(t, 14); CHECK(!t.bot(1) && t.brkServe); bool again = false; for (int f = 0; f < 200; f++) { t.step(0.02f); again |= !t.brkServe; }
      CHECK(t.bot(0) && t.bot(1) && again); }                                       // left alone: it lost that ball, then the computer serves the next
    // Egg catch: most eggs get home, some smash
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Egg);
      int home = 0, smash = 0; for (int f = 0; f < 50 * 400; f++) { float h = t.egHome, s = t.egSmash; t.step(0.02f); home += t.egHome > h; smash += t.egSmash > s; }
      CHECK(home > 30 && smash > 0 && home > smash * 2);
      t.input(-1); float was = t.target; run(t, 1); CHECK(t.target == was || t.egEnd > 0); }
    // Pinball: launches, more balls, and an explosion once the strip is full; a person's paddle is left alone
    if (len >= 60) { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Pinball);
      int boom = 0, launch = 0; for (int f = 0; f < 50 * 400; f++) { float g = t.pinGrow, l = t.pinLaunch[0] + t.pinLaunch[1]; t.step(0.02f); boom += g <= 0 && t.pinGrow > 0; launch += l <= 0 && t.pinLaunch[0] + t.pinLaunch[1] > 0; }
      if (len <= 600) CHECK(boom >= 1 && boom < 60);                       // (a very long strip takes longer to fill)
      CHECK(launch > 3); if (len == 1200) printf("1200 LEDs: %d launches, %d explosions in 400 s\n", launch, boom);
      while (t.pinLock > 0 || t.pinGrow > 0 || t.pinLaunch[0] > 0) t.step(0.02f);
      t.input(1); float was = t.target; int far = 0; for (int f = 0; f < 50 * 10; f++) { float p2 = t.target2; t.step(0.02f); far += t.target2 != p2; }
      CHECK(t.target == was && far > 3 && !t.bot(0) && t.bot(1)); }                                              // you against the computer
  }
  printf(fails ? "test_selfplay: %d FAILED\n" : "all self-play tests passed\n", fails);
  return fails != 0;
}
