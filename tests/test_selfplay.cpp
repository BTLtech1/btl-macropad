// Self-play: every game plays itself, and a turned dial or a pressed key takes over.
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
    // The other ten: half an hour each. They go on by themselves, get somewhere, and don't always win
    for (int g = (int)Mode::Drop; g < (int)Mode::Egg; g++) {
      Mode m = (Mode)g; if (m == Mode::Breakout) continue;
      { Toy o; o.begin(len); o.setSeed(3); o.setMode(m); run(o, 60); CHECK(o.canSelfPlay() && !o.bot(0)); bool stops = false; for (int f = 0; f < 50 * 10; f++) { o.step(0.02f); stops = stops || !o.moving(); } CHECK(stops); }   // off: it waits for you, then the toy ends
      Toy t; t.selfPlay = true; t.begin(len); t.setSeed(11); t.setMode(m);
      int ends = 0, wins = 0, best = 0; bool was = false, ok = true;
      for (int f = 0; f < 50 * 1800; f++) {
        t.step(0.02f);
        int p = 0; bool e = false, w = false;
        switch (m) {
          case Mode::Drop: p = t.dropScore; e = t.dropOver > 0; break;
          case Mode::Stacker: p = t.stkLevel; e = t.stkEnd > 0; w = t.stkWon; break;
          case Mode::Simon: p = t.simLen; e = t.simState == 3 || t.simState == 4; w = t.simState == 4; break;
          case Mode::Rhythm: p = t.rhyHits; e = t.rhyEnd > 0; w = t.rhyWon; break;
          case Mode::Invaders: p = t.invWave; e = t.invEnd > 0; w = t.invWon; break;
          case Mode::Missile: p = t.mcWave; e = t.mcEnd > 0; w = t.mcWon; break;
          case Mode::Jump: p = t.jmpCleared; e = t.jmpEnd > 0; w = t.jmpWon; break;
          case Mode::Tug: p = t.tugScore[0] + t.tugScore[1]; e = t.tugEnd > 0; w = t.tugWho == 0; break;
          case Mode::Lander: p = t.lanScore; e = t.lanEnd > 0; w = t.lanWon; break;
          case Mode::Kaboom: p = t.kbCaught; e = t.kbEnd > 0; w = t.kbWon; break;
          default: break;
        }
        if (e && !was) { ends++; wins += w; }
        was = e; if (p > best) best = p;
        ok = ok && t.moving() && std::isfinite(t.pos) && t.pos >= -0.01f && t.pos <= len && t.mcAim[0] >= -0.01f && t.mcAim[0] <= len && !t.two;
      }
      CHECK(ok);
      int least = m == Mode::Drop ? 3 : m == Mode::Stacker ? 9 : m == Mode::Simon ? 8 : m == Mode::Rhythm ? 50 : m == Mode::Invaders || m == Mode::Missile ? 3 : m == Mode::Tug ? 5 : 25;
      if (len == 10 && m == Mode::Jump) continue;                       // (ten LEDs: too few for anyone to clear a barrel)
      if (best < least) printf("toy %d: best %d\n", g, best);
      CHECK(best >= least);
      if (len >= 30 && len <= 300) { CHECK(ends > (m == Mode::Drop ? 0 : 3)); if (ends <= wins) printf("toy %d won all %d\n", g, ends); CHECK(wins < ends); }
    }
    // A key takes a game over at once, and 15 seconds later it's the computer's again
    for (Mode m : {Mode::Stacker, Mode::Simon, Mode::Rhythm, Mode::Invaders, Mode::Jump, Mode::Lander}) {
      Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(m); run(t, 10);
      t.key(1); CHECK(!t.bot(0)); run(t, 14); CHECK(!t.bot(0)); run(t, 2); CHECK(t.bot(0) && t.bot(1));
    }
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Kaboom); run(t, 10);      // the bucket is yours: nothing else moves it
      t.input(1); float was = t.target; run(t, 1); CHECK(t.target == was || t.kbEnd > 0); }
    // Tug of war: you against the computer, on either side
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Tug); run(t, 1.6f);
      CHECK(t.tugPull[0] > 0 || t.tugPull[1] > 0);
      t.input(1); run(t, 5); CHECK(t.tugPull[0] < 0.1f && !t.two);                                    // blue is yours, and you've stopped pulling
      t.hands[0] = 99; t.input2(1); CHECK(t.two && t.bot(0) && !t.bot(1)); run(t, 16); CHECK(!t.two && t.bot(1)); }
    // Missile command: a second player gets the right side, the computer keeps the left
    { Toy t; t.selfPlay = true; t.begin(len); t.setSeed(5); t.setMode(Mode::Missile); t.input2(1); CHECK(t.two && t.bot(0));
      bool left = true; for (int f = 0; f < 50 * 14; f++) { t.step(0.02f); left = left && t.mcAimTo[0] <= t.mcMid() + 0.01f; } CHECK(left);
      t.key(1); CHECK(t.bot(0) && !t.bot(1)); t.key(0); CHECK(!t.bot(0)); run(t, 16); CHECK(t.bot(0) && t.bot(1) && !t.two); }
  }
  printf(fails ? "test_selfplay: %d FAILED\n" : "all self-play tests passed\n", fails);
  return fails != 0;
}
