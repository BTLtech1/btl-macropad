// The second dial (Toy::input2): a second player from the far end, or an extra setting.
#include "../BTL_Macropad/toy_logic.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace toy;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static std::vector<uint8_t> px;
static int litIn(int a, int b) { int n = 0; for (int i = a; i <= b; i++) n += (px[i*3] | px[i*3+1] | px[i*3+2]) != 0; return n; }
static void run(Toy& t, int frames) { for (int f = 0; f < frames; f++) { t.step(0.02f); render(t, px.data(), 0.02f); } }

int main() {
  const int N = 300;
  px.assign(N * 3, 0);

  // Follow: the second dot starts at the far end and walks toward the middle
  { Toy t; t.begin(N); t.setMode(Mode::Follow); std::fill(px.begin(), px.end(), 0);
    for (int i = 0; i < 10; i++) t.input(-1);              // first dot toward LED 0
    for (int i = 0; i < 10; i++) t.input2(1);              // second dot from the far end, inward
    run(t, 60);
    CHECK(t.two && fabsf(t.pos - (149.5f - 40)) < 0.1f && fabsf(t.pos2 - (299 - 40)) < 0.1f);
    CHECK(litIn(100, 120) > 0 && litIn(250, 270) > 0);     // both dots drawn
    CHECK(!t.moving()); }

  // Paint: the second dial sets how long the paint lasts (default forever)
  { auto paintLeft = [](int clicks2) { Toy t; t.begin(N); t.setMode(Mode::Paint); std::fill(px.begin(), px.end(), 0);
      if (clicks2) t.input2(clicks2);
      for (int i = 0; i < 20; i++) { t.input(1); run(t, 2); }
      run(t, 150);                                             // 3 s later
      int n = 0; for (int i = 0; i < N; i++) n += (px[i*3] | px[i*3+1] | px[i*3+2]) > 20; return n; };
    int forever = paintLeft(0), tail = paintLeft(-12), backUp = paintLeft(-1);
    printf("Paint after 3 s: forever %d, short tail %d, 30 s tail %d LEDs\n", forever, tail, backUp);
    CHECK(forever > 70 && tail < forever / 3 && backUp > forever * 0.8f);
    Toy t; t.begin(N); t.setMode(Mode::Paint); t.input2(-5); CHECK(!t.two && t.fadeSec > 0);   // no second brush
    t.input2(30); CHECK(t.fadeSec == 0); }                   // all the way up = forever again

  // Draw & erase: the second dial drives an eraser head from the far end
  { Toy t; t.begin(75); t.setMode(Mode::Toggle);
    for (int i = 0; i < 30; i++) { t.input(1); t.step(0.02f); }   // draw 30 LEDs: 38..67
    for (int f = 0; f < 30; f++) t.step(0.02f);
    int n = 0; for (int i = 0; i < 75; i++) n += t.heat[i] > 0;
    CHECK(n == 30);
    for (int i = 0; i < 17; i++) { t.input2(1); t.step(0.02f); }  // eraser from 74 in to 57: wipes 57..67
    for (int f = 0; f < 30; f++) t.step(0.02f);
    n = 0; for (int i = 0; i < 75; i++) n += t.heat[i] > 0;
    CHECK(t.two && fabsf(t.pos2 - 57) < 0.1f && n == 19);
    for (int i = 57; i <= 74; i++) CHECK(t.heat[i] == 0);
    std::vector<uint8_t> small(225, 0); render(t, small.data(), 0.02f);
    CHECK(small[57 * 3] > 100 && small[57 * 3 + 1] < 30); }      // the eraser shows as a red glow
  // Draw & erase, switched (one click): the second dial sets the trail length instead
  { Toy t; t.begin(75); t.setMode(Mode::Toggle); CHECK(t.hasAlt() && !t.alt2);
    t.alt2 = true; t.input2(-10);
    CHECK(!t.two && t.fadeSec > 0 && t.fadeSec < 6);
    for (int i = 0; i < 10; i++) { t.input(1); t.step(0.02f); }
    for (int f = 0; f < 20; f++) t.step(0.02f);
    int n = 0; for (int i = 0; i < 75; i++) n += t.heat[i] > 0;
    CHECK(n == 10);
    for (int f = 0; f < 50 * 8; f++) t.step(0.02f);
    n = 0; for (int i = 0; i < 75; i++) n += t.heat[i] > 0;
    CHECK(n == 0);                                             // faded away by itself
    t.alt2 = false; t.input2(3); CHECK(t.two); }               // and back to the eraser

  // Swarm: half the fireflies follow the second dial
  { Toy t; t.begin(N); t.setMode(Mode::Swarm);
    for (int i = 0; i < 20; i++) t.input(-1);              // swarm 1 toward 70
    t.input2(0); for (int i = 0; i < 15; i++) t.input2(1);   // swarm 2 from the far end to ~239
    run(t, 200);
    float a = 0, b = 0; int na = 0, nb = 0;
    for (int i = 0; i < Toy::MAX_PARTS; i++) if (t.parts[i].live) { if (i & 1) { b += t.parts[i].pos; nb++; } else { a += t.parts[i].pos; na++; } }
    a /= na; b /= nb;
    CHECK(fabsf(a - t.target) < 30 && fabsf(b - t.target2) < 30 && b - a > 100); }

  // Fireworks: the second launcher fires from the far end, downward, and bursts
  { Toy t; t.begin(N); t.setMode(Mode::Fireworks); std::fill(px.begin(), px.end(), 0);
    t.input2(3);
    float start = 0; for (auto& r : t.rockets) if (r.live) { CHECK(r.top && r.vel < 0); start = r.pos; }
    CHECK(start == 299);
    run(t, 10);
    bool fell = false; for (auto& r : t.rockets) if (r.live && r.pos < 280) fell = true;
    CHECK(fell);
    run(t, 150);
    CHECK(t.anySpark() || !t.moving()); }

  // Campfire: the second dial douses the fire (with steam), it doesn't come back by itself
  { auto lit = [](Toy& t) { std::fill(px.begin(), px.end(), 0); render(t, px.data(), 0.02f); int n = 0; for (int i = 0; i < 300; i++) n += px[i*3] > 40; return n; };
    Toy t; t.begin(N); t.setMode(Mode::Campfire);
    for (int i = 0; i < 14; i++) t.input(1);                // stoke it up
    run(t, 50); int big = lit(t);
    for (int i = 0; i < 5; i++) t.input2(1);                // douse it
    bool steam = false; for (auto& s : t.sparks) if (s.live && s.hue >= 125 && s.hue <= 155) steam = true;
    run(t, 50); int doused = lit(t);
    printf("Campfire: %d LEDs burning, %d after dousing\n", big, doused);
    CHECK(steam && doused < big / 2);
    for (int i = 0; i < 20; i++) t.input2(-1);              // either direction douses; all the way out
    run(t, 200);
    CHECK(t.fuel == 0 && !t.moving()); }

  // Spring: the second dial moves where the band is tied; it snaps back to there
  { Toy t; t.begin(N); t.setMode(Mode::Spring);
    for (int i = 0; i < 10; i++) t.input2(1);              // anchor 40 LEDs toward LED 0: it glides there
    CHECK(fabsf(t.anchorTo - 109.5f) < 0.1f && t.anchor > 140);
    { float lag = 0, over = 0; bool still = true;           // and the band keeps its bounce: it trails behind, then swings past
      for (int f = 0; f < 150; f++) { t.step(0.02f); lag = std::max(lag, t.pos - t.anchor); over = std::max(over, t.anchorTo - t.pos); }
      CHECK(lag > 2 && over > 1);
      run(t, 400); CHECK(fabsf(t.anchor - 109.5f) < 0.1f && fabsf(t.pos - t.anchor) < 0.5f && !t.moving()); (void)still; }
    for (int i = 0; i < 5; i++) t.input(1);                // stretch
    run(t, 10);
    run(t, 700);                                           // let go: it wobbles, then settles
    CHECK(fabsf(t.pos - t.anchor) < 0.5f && !t.moving()); }

  // Ball: the second dial sets the tail length
  { auto tailAfterFlick = [](int clicks2) {
      Toy t; t.begin(N); t.setMode(Mode::Ball); std::fill(px.begin(), px.end(), 0);
      if (clicks2) t.input2(clicks2);
      t.input(8);
      for (int f = 0; f < 40; f++) { t.step(0.02f); render(t, px.data(), 0.02f); }
      int n = 0; for (int i = 0; i < N; i++) n += (px[i*3] | px[i*3+1] | px[i*3+2]) > 8; return n; };
    int shortT = tailAfterFlick(-5), normal = tailAfterFlick(0), longT = tailAfterFlick(8);
    printf("Ball tail: short %d, normal %d, long %d LEDs\n", shortT, normal, longT);
    CHECK(longT > normal * 2 && shortT < normal); }

  // Bounce: lighter gravity, higher throw
  { auto apex = [](int clicks2) { Toy t; t.begin(N); t.setMode(Mode::Bounce); if (clicks2) t.input2(clicks2); t.input(4);
      float top = 0; for (int f = 0; f < 300; f++) { t.step(0.02f); if (t.pos > top) top = t.pos; } return top; };
    float moon = apex(8), normal = apex(0), heavy = apex(-6);
    printf("Bounce apex: moon %.0f, normal %.0f, heavy %.0f\n", moon, normal, heavy);
    CHECK(moon > normal * 1.8f && heavy < normal * 0.7f); }

  // Rain and Rain vs Fire: more or less of it
  { auto drops = [](Mode m, int clicks2) { Toy t; t.begin(N); t.setSeed(3); t.setMode(m); if (clicks2) t.input2(clicks2);
      for (int f = 0; f < 100; f++) t.step(0.02f);
      int n = 0; for (auto& q : t.parts) n += q.live; return n; };
    CHECK(drops(Mode::Rain, 6) > drops(Mode::Rain, 0) * 2);
    CHECK(drops(Mode::Rain, -6) < drops(Mode::Rain, 0));
    CHECK(drops(Mode::RainVsFire, 6) > drops(Mode::RainVsFire, 0)); }

  // Laser pointer: exactly one red LED, no trail; the toy dial darts it, the second dial creeps it 1 LED per click
  { Toy t; t.begin(N); t.setMode(Mode::Laser); std::fill(px.begin(), px.end(), 0);
    for (int i = 0; i < 10; i++) { t.input(1); run(t, 1); }
    run(t, 30);
    int lit = 0, at = -1; for (int i = 0; i < N; i++) if (px[i*3] | px[i*3+1] | px[i*3+2]) { lit++; at = i; }
    CHECK(lit == 1 && px[at*3] == 255 && px[at*3+1] == 0 && px[at*3+2] == 0);
    CHECK(at == (int)(149.5f + 10 + 0.5f));                  // 1 LED per click (no 4-LED jumps)
    float before = t.target; t.input2(3); CHECK(fabsf(t.target - (before + 3)) < 0.01f);
    run(t, 30); CHECK(!t.moving()); }

  // Pac-Man: plays by itself. He runs up the strip from LED 0 with four ghosts in a row behind; a power dot turns
  // them blue and everything runs back; the dial only gives him a little extra speed.
  { auto ghostsIn = [](Toy& t, int state) { int n = 0; for (auto& g : t.ghosts) n += g.used && g.state == state; return n; };
    Toy t; t.begin(N); t.setMode(Mode::Pacman);
    CHECK(t.pos == 0 && t.pmDir == 1 && t.pmDot[0] == N - 1 && t.pmDot[1] > 0 && t.pmDot[1] < N - 1);
    CHECK(ghostsIn(t, 0) == 4);                                                  // four ghosts from the start
    CHECK(t.ghosts[0].pos < 0 && fabsf(t.ghosts[0].pos + t.pmGap()) < 0.01f && fabsf(t.ghosts[0].pos - t.ghosts[1].pos - t.pmSpacing()) < 0.01f);
    // nobody touches the dial: he moves up by himself, eating the dots, and the ghosts keep their distance
    run(t, 50);
    CHECK(t.pos > 20 && fabsf(t.pmTop - t.pos) < 0.5f && t.moving());
    CHECK(fabsf((t.pos - t.ghosts[0].pos) - t.pmGap()) < 0.6f && t.pmDead == 0);
    render(t, px.data(), 0.02f);
    { int c = (int)(t.pos + 0.5f), dot = c + 4 + ((c + 4) % 2 ? 1 : 0);          // dots sit on the even LEDs of a 300 strip
      CHECK(px[c*3] == 255 && px[c*3+1] == 255 && px[c*3+2] == 0);              // Pac-Man is yellow
      CHECK(px[dot*3] > 0 && px[dot*3] == px[dot*3+2]);                          // a white dot ahead of him
      bool dotBehind = false; for (int i = 0; i < c - 1; i++) if (px[i*3] == 56 && px[i*3+1] == 56 && px[i*3+2] == 56) dotBehind = true;
      CHECK(!dotBehind); }                                                       // no dots left behind him (only ghosts)
    // he reaches the first power dot: the ghosts turn blue and everyone turns round
    int firstDot = t.pmDot[1];
    for (int f = 0; f < 50 * 10 && !t.pmBlue; f++) t.step(0.02f);
    CHECK(t.pmBlue && !t.pmFinal && t.pmDir == -1 && fabsf(t.pos - firstDot) < 2 && ghostsIn(t, 1) == 4 && t.pmDot[1] == -1);
    // blue ghosts are plain blue on the way back, on every frame: no flashing yet
    { bool anyWhite = false; float g0 = t.ghosts[0].pos;
      for (int f = 0; f < 12; f++) { t.step(0.02f); render(t, px.data(), 0.02f);
        for (auto& g : t.ghosts) if (g.used && g.state == 1 && g.pos > 40) { int i = (int)floorf(g.pos + 0.5f); if (!(px[i*3] == 0 && px[i*3+1] == 0 && px[i*3+2] == 255)) anyWhite = true; } }
      CHECK(!anyWhite && t.ghosts[0].pos < g0); }
    // they flash white only once the first of them is on the last stretch before LED 0, and then all together
    { bool together = false, early = false, split = false;
      for (int f = 0; f < 50 * 12 && t.pmBlue; f++) { t.step(0.02f); render(t, px.data(), 0.02f);
        float lowest = 1e9f; int blue = 0, white = 0;
        for (auto& g : t.ghosts) if (g.used && g.state == 1 && g.pos >= 0) { if (g.pos < lowest) lowest = g.pos;
          int i = (int)floorf(g.pos + 0.5f); if (px[i*3] == 200 && px[i*3+1] == 200) white++; else blue++; }
        if (white && lowest > 31) early = true;
        if (white && blue) split = true;                                           // some flashing while others aren't
        if (white >= 2 && !blue) together = true; }
      CHECK(together && !early && !split); }
    // left alone he never catches one: all four got away, and at LED 0 they line up again in their colours
    CHECK(!t.pmBlue && t.pmDir == 1 && t.pos < 3 && ghostsIn(t, 0) == 4 && t.pmDead == 0 && t.flashGlow < 0.01f && t.pmLevel == 1);
    CHECK(t.pmTop > firstDot - 2);                                                // the dots he ate stay eaten until the last power dot
    // the dial: a little extra speed while you keep turning, never more than 35%, and it fades
    Toy d; d.begin(N); d.setMode(Mode::Pacman);
    d.input(1); CHECK(d.pmBoost > 0.1f && d.pmBoost < 0.14f);                    // one click is a clear push
    d.input(99); CHECK(fabsf(d.pmBoost - Toy::PM_BOOST_MAX) < 0.001f);          // capped: only a little faster
    { float p0 = d.pos; d.step(0.02f); float fast = d.pos - p0;
      Toy plain; plain.begin(N); plain.setMode(Mode::Pacman); plain.step(0.02f);
      CHECK(fast > plain.pos * 1.28f && fast < plain.pos * 1.36f); }
    for (int f = 0; f < 50; f++) d.step(0.02f); CHECK(d.pmBoost > 0.1f);         // still some of it a second later
    for (int f = 0; f < 300; f++) d.step(0.02f); CHECK(d.pmBoost == 0);
    // turned the other way he slows down (up to 60%); do that while they're chasing and they catch him: the game starts over
    { Toy sl; sl.begin(N); sl.setMode(Mode::Pacman); for (int f = 0; f < 100; f++) sl.step(0.02f);
      // a few clicks back by accident don't get him caught
      { Toy ac; ac.begin(N); ac.setMode(Mode::Pacman); for (int f = 0; f < 100; f++) ac.step(0.02f);
        ac.input(-3); CHECK(ac.pmBoost > -0.13f); bool dead = false; for (int f = 0; f < 50 * 4; f++) { ac.step(0.02f); dead = dead || ac.pmDead > 0; } CHECK(!dead); }
      sl.input(-99); CHECK(fabsf(sl.pmBoost - Toy::PM_SLOW_MAX) < 0.001f);
      float p0 = sl.pos; sl.step(0.02f); Toy plain; plain.begin(N); plain.setMode(Mode::Pacman); plain.step(0.02f);
      CHECK(sl.pos - p0 < plain.pos * 0.56f && sl.pos > p0);                          // much slower, still forwards
      bool caught = false; for (int f = 0; f < 50 * 5 && !caught; f++) { sl.input(-1); sl.step(0.02f); caught = sl.pmDead > 0; }
      CHECK(caught);
      for (int f = 0; f < 50 * 3 && sl.pmDead > 0; f++) sl.step(0.02f);
      CHECK(sl.pmDead == 0 && sl.pos < 2 && sl.pmTop < 2 && ghostsIn(sl, 0) == 4 && sl.ghosts[0].pos < 0); }   // reset
    // slowing down while the ghosts are blue just lets them get away: nobody is caught
    { Toy bl; bl.begin(N); bl.setMode(Mode::Pacman); for (int f = 0; f < 50 * 20 && !bl.pmBlue; f++) bl.step(0.02f);
      for (int f = 0; f < 50 * 20 && bl.pmBlue; f++) { bl.input(-1); bl.step(0.02f); }
      CHECK(bl.pmDead == 0 && bl.flashGlow < 0.01f); }
    // keep turning on the way back from the first power dot: he catches the nearest one or two, not all four
    Toy e; e.begin(N); e.setMode(Mode::Pacman);
    for (int f = 0; f < 50 * 10 && !e.pmBlue; f++) e.step(0.02f);
    int eaten = 0; bool sawFlash = false;
    for (int f = 0; f < 50 * 10 && e.pmBlue; f++) { int before = 0; for (auto& g : e.ghosts) before += g.state == 1;
      e.input(1); e.step(0.02f); if (e.flashGlow > 0.9f) sawFlash = true;
      int after = 0; for (auto& g : e.ghosts) after += g.state == 1;
      if (after < before && e.flashGlow > 0.9f) eaten += before - after; }
    printf("Pac-Man, dial turned all the way back from the first power dot: ate %d of 4\n", eaten);
    // eating one: everything stands still for a second, then the eaten ghost is a pair of eyes that runs home past the others
    { Toy p; p.begin(N); p.setMode(Mode::Pacman); for (int q = 1; q < Toy::MAX_PMDOTS; q++) if (q != 2) p.pmDot[q] = -1;   // run back from the middle
      for (int f = 0; f < 50 * 30 && !p.pmBlue; f++) p.step(0.02f);
      for (int f = 0; f < 50 * 30 && p.pmPause == 0; f++) { p.input(1); p.step(0.02f); }
      CHECK(p.pmPause > 0.9f && ghostsIn(p, 3) == 1 && ghostsIn(p, 1) == 3);
      float pac = p.pos, g1 = p.ghosts[1].pos, eyes = p.ghosts[0].pos; int steps = 0;
      while (p.pmPause > 0 && steps < 200) { p.input(1); p.step(0.02f); steps++;
        if (p.pmPause > 0) CHECK(p.pos == pac && p.ghosts[1].pos == g1 && p.ghosts[0].pos == eyes); }   // nothing moves
      CHECK(steps >= 49 && steps <= 52);                                              // for one second
      render(p, px.data(), 0.02f); { int i = (int)floorf(p.ghosts[0].pos + 0.5f); CHECK(px[i*3] == 110 && px[i*3+2] == 150); }   // pale eyes, not blue
      bool passed = false; for (int f = 0; f < 50 * 4 && p.ghosts[0].state == 3; f++) { p.step(0.02f);
        if (p.ghosts[0].state == 3 && p.ghosts[3].state == 1 && p.ghosts[0].pos < p.ghosts[3].pos) passed = true; }
      CHECK(passed && p.ghosts[0].state == 2); }                                      // it overtook the whole row and left at LED 0
    CHECK(eaten >= 1 && eaten <= 2 && sawFlash && e.pmDead == 0);   // a short run back: one or two, not the lot
    CHECK(ghostsIn(e, 0) == 4);                                                   // eaten or not, all four are back for the next run
    // a longer run back gives him time for more
    Toy lg; lg.begin(N); lg.setMode(Mode::Pacman); for (int q = 1; q < Toy::MAX_PMDOTS; q++) lg.pmDot[q] = -1;   // only the far-end dot
    for (int f = 0; f < 50 * 30 && !lg.pmBlue; f++) lg.step(0.02f);
    CHECK(lg.pmFinal && lg.pos > N - 3);
    int eatenLong = 0;
    for (int f = 0; f < 50 * 30 && lg.pmWin == 0; f++) { int before = 0; for (auto& g : lg.ghosts) before += g.state == 1;
      lg.input(1); lg.step(0.02f); int after = 0; for (auto& g : lg.ghosts) after += g.state == 1;
      if (after < before && lg.flashGlow > 0.9f) eatenLong += before - after; }
    printf("Pac-Man, dial turned the whole length of the strip: ate %d of 4\n", eatenLong);
    CHECK(eatenLong == 4);
    { Toy md; md.begin(N); md.setMode(Mode::Pacman); for (int q = 1; q < Toy::MAX_PMDOTS; q++) if (q != 2) md.pmDot[q] = -1;   // straight to the middle dot
      for (int f = 0; f < 50 * 30 && !md.pmBlue; f++) md.step(0.02f);
      int eatenMid = 0;
      for (int f = 0; f < 50 * 30 && md.pmBlue; f++) { int before = 0; for (auto& g : md.ghosts) before += g.state == 1;
        md.input(1); md.step(0.02f); int after = 0; for (auto& g : md.ghosts) after += g.state == 1;
        if (after < before && md.flashGlow > 0.9f) eatenMid += before - after; }
      printf("Pac-Man, dial turned all the way back from the middle of the strip: ate %d of 4\n", eatenMid);
      CHECK(eatenMid >= 2); }
    // after the last power dot, back at LED 0: a flash, then every dot returns and it starts again
    CHECK(lg.pmWin > 0);
    for (int f = 0; f < 100; f++) lg.step(0.02f);
    CHECK(lg.pmWin == 0 && lg.pmLevel == 2 && lg.pmDot[0] == N - 1 && lg.pmDot[1] > 0 && lg.pmTop < 20 && ghostsIn(lg, 0) == 4);
    // the second dial hurries the ghosts: that is the only way he gets caught, and then it starts over
    Toy z; z.begin(N); z.setMode(Mode::Pacman);
    for (int f = 0; f < 60; f++) z.step(0.02f);
    for (int i = 0; i < 40; i++) z.input2(1);
    bool died = false; for (int f = 0; f < 50 * 5 && !died; f++) { z.step(0.02f); died = z.pmDead > 0; }
    CHECK(died);
    float diedAt = z.pmDeadAt; for (int f = 0; f < 50 * 3 && z.pmDead > 0; f++) z.step(0.02f);
    CHECK(z.pmDead == 0 && diedAt > 20 && z.pos < 2 && z.pmTop < 2 && z.pmLevel == 1 && ghostsIn(z, 0) == 4);   // back at LED 0, everything reset
    // a short strip still works, for minutes on end
    Toy sh; sh.begin(20); sh.setMode(Mode::Pacman); CHECK(sh.pmDot[0] == 19 && sh.pmDot[1] == -1);
    for (int f = 0; f < 6000; f++) { if (f % 7 == 0) sh.input(1); if (f % 301 == 0) sh.input2(2); sh.step(0.02f); render(sh, px.data(), 0.02f); CHECK(sh.pos >= 0 && sh.pos <= 19); if (fails > 3) break; }
    Toy one; one.begin(1); one.setMode(Mode::Pacman); for (int f = 0; f < 500; f++) { one.step(0.02f); render(one, px.data(), 0.02f); } }

  // Beams: a red beam from one end and a green one from the other mix to yellow where they cross
  { Toy t; t.begin(N); t.setMode(Mode::Beams); t.spawnAcc[0] = 99;        // no automatic beams for this check
    RGB red = hsv(0, 255), green = hsv(85, 255);
    t.fireBeam(false, 60, 0); t.fireBeam(true, 60, 85);
    bool sawRed = false, sawGreen = false, sawMix = false;
    for (int f = 0; f < 500; f++) { t.step(0.02f); render(t, px.data(), 0.02f);
      for (int i = 0; i < N; i++) { int r = px[i*3], g = px[i*3+1], bl = px[i*3+2];
        if (r == red.r && g == red.g && bl == red.b) sawRed = true;
        if (r == green.r && g == green.g && bl == green.b) sawGreen = true;
        if (r > 200 && g > 200 && bl < 20) sawMix = true; } }
    CHECK(sawRed && sawGreen && sawMix);
    int live = 0; for (auto& q : t.parts) live += q.live; CHECK(live == 0);   // both left the strip
    // a beam that slows for a crossing eases down while passing through, and is back at full speed once clear
    { Toy c; c.begin(N); c.setMode(Mode::Beams); c.beamSlowOdds = 1; c.spawnAcc[0] = 99; c.fireBeam(false, 60, 0); c.fireBeam(true, 60, 85);
      float most = 0; bool met = false;
      for (int f = 0; f < 600; f++) { c.step(0.02f); int l = 0; for (auto& q : c.parts) if (q.live) { l++; if (q.decay > most) most = q.decay; if (q.decay > 0.3f) met = true; }
        if (met && l == 2) { bool clear = true; for (auto& q : c.parts) if (q.live && q.decay > 0.02f) clear = false; if (clear) { met = false; most = -most; break; } } }
      CHECK(most < -0.5f && most >= -0.61f); }
    // only some slow down: over many crossings, some beams slow and some go straight through
    { int slowed = 0, straight = 0;
      for (int trial = 0; trial < 40; trial++) {
        Toy c; c.begin(N); c.setSeed(100 + trial); c.setMode(Mode::Beams); c.spawnAcc[0] = 99; c.fireBeam(false, 60, 0); c.fireBeam(true, 60, 85);
        float most[2] = {0, 0};
        for (int f = 0; f < 600; f++) { c.step(0.02f); int k = 0; for (auto& q : c.parts) if (q.live && k < 2) { if (q.decay > most[k]) most[k] = q.decay; k++; } }
        for (float m : most) { if (m > 0.3f) slowed++; else if (m < 0.01f) straight++; } }
      printf("Beams: %d slowed, %d went straight through\n", slowed, straight);
      CHECK(slowed >= 15 && straight >= 30); }
    // however many pile up, in any colours, nothing ever goes white or grey: one channel is always (near) off
    { Toy w; w.begin(N); w.setSeed(11); w.setMode(Mode::Beams); for (int i = 0; i < 14; i++) w.input2(1);
      int pale = 0, lit = 0;
      for (int f = 0; f < 50 * 60; f++) { w.step(0.02f); render(w, px.data(), 0.02f);
        for (int i = 0; i < N; i++) { int r = px[i*3], g = px[i*3+1], bl = px[i*3+2]; int lo = std::min(r, std::min(g, bl)), hi = std::max(r, std::max(g, bl));
          if (hi > 60) { lit++; if (lo * 3 > hi) pale++; } } }
      printf("Beams: %d lit, %d pale\n", lit, pale);
      CHECK(lit > 10000 && pale == 0); }
    // the toy dial sets the speed (beams already out change too), the second dial how many there are
    t.fireBeam(false, 60, 0); float v0 = 0; for (auto& q : t.parts) if (q.live) v0 = q.vel;
    t.input(-5); float v1 = 0; for (auto& q : t.parts) if (q.live) v1 = q.vel;
    CHECK(v0 == 60 && v1 < 31 && v1 > 29 && t.beamMul < 0.5f);
    t.input(-99); CHECK(fabsf(t.beamMul - 0.04f) < 0.001f); t.input(99); CHECK(fabsf(t.beamMul - 4.0f) < 0.001f);
    t.input2(-99); CHECK(t.beamWant == 1); t.input2(99); CHECK(t.beamWant == 20); t.input2(-8); CHECK(t.beamWant == 12);
    { Toy sl; sl.begin(N); sl.setMode(Mode::Beams); float fastest = 0;      // out of the box nothing crosses in under 4 s
      for (int f = 0; f < 50 * 20; f++) { sl.step(0.02f); for (auto& q : sl.parts) if (q.live && fabsf(q.vel) > fastest) fastest = fabsf(q.vel); }
      CHECK(fastest > 0 && fastest <= N * 0.23f); }
    // by itself it keeps sending lots of beams both ways, and never ends until stopped
    Toy a; a.begin(N); a.setSeed(5); a.setMode(Mode::Beams); int most = 0; bool both = false;
    for (int f = 0; f < 50 * 20; f++) { a.step(0.02f); int l = 0, u = 0; for (auto& q : a.parts) if (q.live) { l++; u += q.vel > 0; }
      if (l > most) most = l;
      if (u > 0 && u < l) both = true; }
    printf("Beams: up to %d on the strip at once\n", most);
    CHECK(most == 6 && both && a.moving());
    // the second dial sets how many are on the strip: up to 12 it fills to 12, down to 2 it thins out to 2
    for (int i = 0; i < 6; i++) a.input2(1);
    for (int f = 0; f < 50 * 10; f++) a.step(0.02f);
    { int l = 0; for (auto& q : a.parts) l += q.live; CHECK(l == 12); }
    a.input2(-10);
    for (int f = 0; f < 50 * 60; f++) a.step(0.02f);
    { int l = 0; for (auto& q : a.parts) l += q.live; CHECK(l == 2); } }

  // Fusion: different colours bounce and trade colour; similar colours merge; a big ball bursts
  { auto count = [](Toy& t) { int n = 0; for (auto& q : t.parts) n += q.live; return n; };
    Toy t; t.begin(N); t.setMode(Mode::Fusion); for (auto& q : t.parts) q.live = false;
    t.spawnAcc[0] = 999;                                         // no automatic new balls for these checks
    Toy::Part* a = t.fusionAdd(100, 60, 0, 1); Toy::Part* b = t.fusionAdd(140, -60, 120, 1);    // red meets blue-green head-on
    for (int f = 0; f < 30; f++) t.step(0.02f);
    CHECK(count(t) == 2 && a->vel < 0 && b->vel > 0);          // bounced
    CHECK(fabsf(a->phase - 36.0f) < 1 && fabsf(b->phase - 84.0f) < 1);   // each took 30% of the difference
    for (auto& q : t.parts) q.live = false;
    a = t.fusionAdd(100, 60, 10, 1); b = t.fusionAdd(140, -40, 30, 2);   // close in colour: merge
    for (int f = 0; f < 30; f++) t.step(0.02f);
    CHECK(count(t) == 1 && fabsf(a->life - 3) < 0.01f && fabsf(a->phase - 23.3f) < 1);
    for (auto& q : t.parts) q.live = false;
    // A merge that reaches size 5 makes the ball unstable. It doesn't always shatter at once: about a third do, the
    // rest take one or two more hits first, bouncing like a pinball and absorbing nothing more.
    { int atOnce = 0, later = 0, never = 0, hitsHist[4] = {0, 0, 0, 0};
      for (int trial = 0; trial < 60; trial++) {
        Toy u; u.begin(N); u.setSeed(1000 + trial * 7); u.setMode(Mode::Fusion); for (auto& q : u.parts) q.live = false; u.spawnAcc[0] = 999;
        Toy::Part* big = u.fusionAdd(100, 60, 10, 3); u.fusionAdd(140, -40, 20, 2);
        for (int f = 0; f < 15; f++) u.step(0.02f);
        if (count(u) == 5) { atOnce++; int small = 0; for (auto& q : u.parts) if (q.live) small += q.life == 1; CHECK(small == 5); continue; }
        CHECK(count(u) == 1 && big->live && fabsf(big->life - 5) < 0.01f && Toy::fusUnstable(*big));   // it held: one big unstable ball
        int left = Toy::fusHitsLeft(*big); CHECK(left == 1 || left == 2);
        // throw very different-coloured balls at it, one at a time, and count the hits it takes
        // (a fragment of a shattered ball can reuse its slot in memory, so "did it shatter" is judged by the ball count)
        int hits = 0; bool shattered = false;
        for (int k = 0; k < 4 && !shattered; k++) {
          Toy::Part* shot = u.fusionAdd(big->pos + 40, big->vel - 200, big->phase + 128, 1);
          bool bounced = false;
          for (int f = 0; f < 40 && !bounced; f++) { u.step(0.02f); if (shot->vel > 0) bounced = true; }
          CHECK(bounced);
          hits++;
          if (count(u) >= 5) shattered = true;
          else { CHECK(count(u) == 2 && big->life == 5 && Toy::fusUnstable(*big) && shot->life == 1); shot->live = false; }   // it bounced the shot off: no absorbing
        }
        if (shattered) { later++; CHECK(hits == left); hitsHist[hits]++; } else never++;
      }
      printf("Fusion, 60 balls grown to size 5: %d shattered at once, %d after 1-2 more hits (%d after one, %d after two), %d never\n", atOnce, later, hitsHist[1], hitsHist[2], never);
      CHECK(atOnce >= 10 && atOnce <= 32 && later >= 25 && never == 0 && hitsHist[1] >= 8 && hitsHist[2] >= 8); }
    // a close-in-colour ball that would normally merge just bounces off an unstable one
    { Toy u; u.begin(N); u.setMode(Mode::Fusion); for (auto& q : u.parts) q.live = false; u.spawnAcc[0] = 999;
      Toy::Part* big = u.fusionAdd(100, 0.1f, 10, 5); big->hue = (uint8_t)(Toy::FUS_UNSTABLE | (2 << 1));
      Toy::Part* same = u.fusionAdd(150, -150, 12, 1);
      for (int f = 0; f < 30; f++) u.step(0.02f);
      CHECK(count(u) == 2 && big->life == 5 && same->vel > 0 && Toy::fusHitsLeft(*big) == 1);
      // drawn, it flickers: its brightness isn't the same from frame to frame
      int lo = 999, hi2 = 0; for (int f = 0; f < 20; f++) { u.spawnAcc[0] -= 0.02f; render(u, px.data(), 0.02f); int c = (int)(big->pos + 0.5f); int v = px[c*3] + px[c*3+1] + px[c*3+2]; if (v < lo) lo = v; if (v > hi2) hi2 = v; }
      CHECK(hi2 > lo + 40);
      // the ball you steer can be the unstable one too, and stays yours
      big->hue |= 1; CHECK(Toy::fusMine(*big) && Toy::fusUnstable(*big) && u.fusionMine() == big); }
    // bumps and merges throw sparks, so you can see the rule at work
    for (auto& q : t.parts) q.live = false; for (auto& sp : t.sparks) sp.live = false;
    t.fusionAdd(100, 60, 0, 1); t.fusionAdd(140, -60, 120, 1);
    for (int f = 0; f < 30; f++) t.step(0.02f);
    CHECK(count(t) == 2 && t.anySpark());
    // the toy dial takes over the ball nearest the near end: white core, goes where you flick it, rolls to a stop
    { Toy m; m.begin(N); m.setMode(Mode::Fusion); for (auto& q : m.parts) q.live = false; m.spawnAcc[0] = 999;
      Toy::Part* mine = m.fusionAdd(40, 20, 0, 1); Toy::Part* far = m.fusionAdd(200, 0.1f, 100, 1);
      CHECK(m.fusionMine() == nullptr);
      m.input(5); CHECK(m.fusionMine() == mine && mine->vel > 60 && far->hue == 0);
      render(m, px.data(), 0.02f); int c = (int)(mine->pos + 0.5f); CHECK(px[c*3] == 255 && px[c*3+1] == 255 && px[c*3+2] == 255);
      m.input(-10); CHECK(mine->vel < 0);                          // and back the other way
      mine->vel = 0; mine->pos = 40; for (int f = 0; f < 50; f++) m.step(0.02f);
      CHECK(fabsf(mine->vel) < 0.01f && fabsf(mine->pos - 40) < 0.5f);   // yours waits for you; the others keep drifting
      CHECK(fabsf(far->vel) > 5);
      // yours absorbs at a colour gap that makes two ordinary balls bounce (100 apart is too far even for yours: it takes two rams)
      Toy r; r.begin(N); r.setMode(Mode::Fusion); for (auto& q : r.parts) q.live = false; r.spawnAcc[0] = 999;
      Toy::Part* me = r.fusionAdd(40, 0, 0, 1); r.fusionAdd(120, -0.1f, 50, 1);
      r.input(16); for (int f = 0; f < 60 && count(r) == 2; f++) r.step(0.02f);
      CHECK(count(r) == 1 && r.fusionMine() != nullptr && r.fusionMine()->life == 2 && me->live);
      Toy o; o.begin(N); o.setMode(Mode::Fusion); for (auto& q : o.parts) q.live = false; o.spawnAcc[0] = 999;
      o.fusionAdd(40, 150, 0, 1); o.fusionAdd(120, -0.1f, 50, 1);
      for (int f = 0; f < 60; f++) o.step(0.02f); CHECK(count(o) == 2);
      // leave the dial alone for 6 s and your ball is released
      for (int f = 0; f < 50 * 7; f++) r.step(0.02f); CHECK(r.fusionMine() == nullptr && r.fusHold == 0);
      // the second dial sets how fast the rest drift
      Toy v; v.begin(N); v.setMode(Mode::Fusion); v.input2(-99); CHECK(fabsf(v.rate - 0.2f) < 0.001f); v.input2(99); CHECK(fabsf(v.rate - 3.0f) < 0.001f);
      float avg[2];
      for (int fast = 0; fast < 2; fast++) { Toy sl; sl.begin(N); sl.setSeed(4); sl.setMode(Mode::Fusion); sl.input2(fast ? 99 : -99); double sum = 0; int cnt = 0;
        for (int f = 0; f < 50 * 30; f++) { sl.step(0.02f); if (f > 250) for (auto& q : sl.parts) if (q.live) { sum += fabsf(q.vel); cnt++; } }
        avg[fast] = (float)(sum / cnt); }
      printf("Fusion drift speed: slowest %.0f, fastest %.0f LEDs/s\n", avg[0], avg[1]);
      CHECK(avg[0] > 0 && avg[0] < avg[1] * 0.4f); }
    // by itself, over 3 minutes: always some balls, never too many, all on the strip, and things do merge and burst
    Toy z; z.begin(N); z.setSeed(9); z.setMode(Mode::Fusion); int lo = 99, hi2 = 0; bool grew = false, burst = false; int prev = count(z);
    for (int f = 0; f < 50 * 180; f++) { z.step(0.02f); int c = count(z); if (c < lo) lo = c; if (c > hi2) hi2 = c;
      if (c >= prev + 3) burst = true;
      prev = c;
      for (auto& q : z.parts) if (q.live) { if (q.life >= 2) grew = true; if (!(q.pos >= 0 && q.pos <= N - 1) || !std::isfinite(q.vel)) { CHECK(!"ball off the strip"); f = 1e9; break; } } }
    printf("Fusion: between %d and %d balls over 3 minutes, merged %d, burst %d\n", lo, hi2, grew, burst);
    CHECK(lo >= 1 && hi2 <= Toy::FUSION_MAX + 5 && grew && burst && z.moving()); }

  // Laser, fast dart: every LED on the way gets lit at some point (none skipped), and nothing is left behind
  { Toy t; t.begin(N); t.setMode(Mode::Laser); std::vector<bool> seen(N, false);
    int from = (int)(t.pos + 0.5f);
    for (int i = 0; i < 6; i++) t.input(8);                    // a hard spin
    int to = (int)(t.target + 0.5f); CHECK(to - from > 100);
    for (int f = 0; f < 60; f++) { t.step(0.02f); render(t, px.data(), 0.02f); for (int i = 0; i < N; i++) if (px[i*3]) seen[i] = true; }
    bool gap = false; for (int i = from + 1; i <= to; i++) if (!seen[i]) gap = true;
    CHECK(!gap);
    int lit = 0; for (int i = 0; i < N; i++) lit += px[i*3] != 0; CHECK(lit == 1 && px[to*3] == 255); }

  // Pinball: paddles on both dials, hard hits make a ball hot, squeezing explodes
  { auto count = [](Toy& t) { int n = 0; for (auto& q : t.parts) n += q.live; return n; };
    Toy t; t.begin(N); t.setMode(Mode::Pinball);
    CHECK(count(t) == 5 && t.pos == 0 && t.pos2 == 299);
    // left alone, the balls roll to a stop and the toy can end
    for (int f = 0; f < 50 * 40; f++) t.step(0.02f);
    CHECK(count(t) == 5 && !t.moving());
    for (auto& q : t.parts) if (q.live) CHECK(q.pos > t.pos && q.pos < t.pos2);
    // a gentle push moves a ball without making it hot; the paddles follow the dials
    t.input(3); for (int f = 0; f < 60; f++) t.step(0.02f);
    CHECK(fabsf(t.pos - 12) < 0.2f);
    bool hot = false; for (auto& q : t.parts) if (q.live && q.life > 0) hot = true;
    CHECK(!hot);
    // a hard shove alone no longer makes a ball hot
    Toy h; h.begin(N); h.setMode(Mode::Pinball); for (auto& q : h.parts) q.live = false;
    h.fusionAdd(25, 0, 0, 0);                                    // a ball resting near the paddle
    h.input(24); bool gotHot = false;
    for (int f = 0; f < 50; f++) { h.step(0.02f); for (auto& q : h.parts) if (q.live && q.life > 0) gotHot = true; }
    CHECK(!gotHot);
    // the plunger: force the paddle back into its corner to wind it up; it stays wound until the dial is turned
    // back out, and then it fires, and the ball it hits goes hot
    { Toy pl; pl.begin(N); pl.setMode(Mode::Pinball); for (auto& q : pl.parts) q.live = false;
      Toy::Part* ball = pl.fusionAdd(20, 0, 0, 0); Toy::Part* other = pl.fusionAdd(150, 0, 120, 0);
      pl.input(-1); CHECK(pl.pinPlunge[0] > 0 && pl.target == 0);          // one bump against the end: wound a little
      for (int f = 0; f < 30; f++) pl.step(0.02f);
      CHECK(pl.pinPlunge[0] > 0 && pl.pinLaunch[0] == 0 && pl.pos < 0.5f);  // it doesn't let go by itself
      pl.input(1); CHECK(pl.pinPlunge[0] == 0 && pl.pinLaunch[0] == 0);     // turned back out: too little to launch, it just lets go
      for (int f = 0; f < 30; f++) pl.step(0.02f);
      pl.input(-99); for (int f = 0; f < 30; f++) pl.step(0.02f);           // back to the corner (the first move only brings it home)
      for (int i = 0; i < 12; i++) { pl.input(-1); pl.step(0.02f); }       // a proper wind-up
      float wound = pl.pinPlunge[0];
      CHECK(wound > pl.pinPlungeMin() && pl.pinLaunch[0] == 0);
      render(pl, px.data(), 0.02f); CHECK(px[1*3] > px[1*3+1]);            // the paddle reddens as it winds
      for (int f = 0; f < 50 * 10; f++) pl.step(0.02f);                     // ten seconds later: still wound, still in the corner, ball untouched
      CHECK(pl.pinPlunge[0] == wound && pl.pinLaunch[0] == 0 && pl.pos < 0.5f && ball->life == 0 && fabsf(ball->pos - 20) < 3);
      CHECK(!pl.moving());                                                  // ...and a plunger left wound doesn't keep the toy awake
      pl.input(1);                                                          // turn back out of the corner: it fires
      CHECK(pl.pinLaunch[0] > 0 && pl.pinPlunge[0] == 0 && pl.target > 20 && pl.target <= pl.pinReachMax() + 0.01f && pl.moving());
      bool hot = false, through = false, untouched = false; float far = 0;
      for (int f = 0; f < 150; f++) { pl.step(0.02f); if (pl.pos > far) far = pl.pos;
        hot = hot || (ball->life > 0 && ball->kind == 1);
        if (!through && ball->pos > other->pos + 5) { through = true; untouched = fabsf(other->pos - 150) < 0.01f; } }
      CHECK(hot && far > 15 && far <= pl.pinReachMax() + 0.5f && through && untouched);   // launched (a short way), hot, flew straight through the other ball
      CHECK(pl.pos < 1.0f && pl.pinLaunch[0] == 0);                         // the paddle went back to its corner
      CHECK(count(pl) == 3 && ball->life == 0);                             // it reached the far paddle still hot: a new ball popped out
      // turning the dial during a launch does nothing; more winding while wound adds up to the cap
      // the far paddle has a plunger too, and winding stops at the cap
      Toy fp; fp.begin(N); fp.setMode(Mode::Pinball); for (int i = 0; i < 200; i++) fp.input2(-1);
      CHECK(fabsf(fp.pinPlunge[1] - fp.pinPlungeMax()) < 0.01f && fp.target2 == 299);
      for (int f = 0; f < 100; f++) fp.step(0.02f); CHECK(fp.pos2 > 298 && fp.pinPlunge[1] > 0);   // held
      fp.input2(1); float nearest = 299; for (int f = 0; f < 60; f++) { fp.step(0.02f); if (fp.pos2 < nearest) nearest = fp.pos2; }
      CHECK(fabsf(fp.pinReachMax() - 45.0f) < 0.01f);                       // 300 LEDs: 45 at most
      CHECK(nearest < 299 - 35 && nearest >= 299 - 45.5f);                  // a full wind goes the full reach and no further
      { Toy lg; lg.begin(1200); lg.setMode(Mode::Pinball); CHECK(lg.pinReachMax() == 50.0f);     // a long strip: capped at 50 LEDs
        Toy sm; sm.begin(12); sm.setMode(Mode::Pinball); CHECK(sm.pinReachMax() == 4.0f); }
      // never more than PIN_MAX_BALLS
      Toy mx; mx.begin(N); mx.setMode(Mode::Pinball);
      for (int r = 0; r < 30; r++) { for (auto& q : mx.parts) if (q.live) { q.pos = 280; q.vel = 300; q.life = 2; q.kind = 1; break; } for (int f = 0; f < 20; f++) mx.step(0.02f); }
      CHECK(count(mx) == Toy::PIN_MAX_BALLS); }
    // a hot ball flies straight through a resting one; a normal ball knocks it on instead
    for (int hotCase = 0; hotCase < 2; hotCase++) {
      Toy c; c.begin(N); c.setMode(Mode::Pinball); for (auto& q : c.parts) q.live = false;
      Toy::Part* mover = c.fusionAdd(100, 150, 0, hotCase ? 2.5f : 0); Toy::Part* rest = c.fusionAdd(130, 0, 120, 0);
      for (int f = 0; f < 25; f++) c.step(0.02f);
      if (hotCase) CHECK(mover->pos > rest->pos + 5 && rest->vel == 0 && fabsf(rest->pos - 130) < 0.01f);
      else CHECK(mover->pos < rest->pos && rest->vel > 50 && mover->vel == 0);
    }
    // bumps and hits never make white: only the colours of the balls and the paddles show
    { Toy b; b.begin(N); b.setMode(Mode::Pinball); bool anyWhite = false;
      for (int f = 0; f < 300; f++) { if (f % 4 == 0 && f < 240) b.input(f < 120 ? 1 : -1);   // shove them along 120 LEDs and back
        b.step(0.02f); render(b, px.data(), 0.02f);
        int pw = (int)(b.pinPad() + 0.5f), pa = (int)(b.pos + 0.5f), pb = (int)(b.pos2 + 0.5f);
        for (int i = 0; i < N; i++) { if (abs(i - pa) <= pw || abs(i - pb) <= pw) continue;
          if (px[i*3] > 150 && px[i*3+1] > 150 && px[i*3+2] > 150) anyWhite = true; } }
      CHECK(!anyWhite && count(b) == 5 && b.flashGlow == 0);
      // paddles: white with a red LED at each edge
      int pw = (int)(b.pinPad() + 0.5f), pb = (int)(b.pos2 + 0.5f);
      CHECK(px[pb*3] == 220 && px[pb*3+1] == 220 && px[pb*3+2] == 220);
      CHECK(px[(pb-pw)*3] == 255 && px[(pb-pw)*3+1] == 0 && px[(pb-pw)*3+2] == 0); }
    // squeeze: the paddles pack every ball into one block (here: pushed up against the far side) -> after a
    // moment it explodes to white with specks of colour, the paddles are blown back, it dissolves, then a new serve
    Toy z; z.begin(N); z.setMode(Mode::Pinball);
    bool locked = false, charged = false;
    for (int f = 0; f < 900 && !locked; f++) { if (f % 5 == 0) z.input(2); z.step(0.02f); charged = charged || (z.pinCharge > 0.3f && z.pinLock == 0); locked = z.pinLock > 0; }
    CHECK(locked && charged && count(z) == 5 && z.pos > 200 && z.flashGlow == 0);
    // locked in: the dials do nothing now, and the block shakes where it is
    float padWas = z.pos; z.input(-50); z.input2(50); z.step(0.02f); CHECK(z.pos == padWas && z.pinLock > 0 && z.moving());
    { std::vector<uint8_t> p1(N * 3), p2(N * 3); bool shook = false;
      render(z, p1.data(), 0.02f);
      for (int f = 0; f < 10 && z.pinLock > 0; f++) { z.step(0.02f); render(z, p2.data(), 0.02f); shook = shook || p1 != p2; }
      CHECK(shook);
      int lit = 0; for (int i = 0; i < 150; i++) lit += p2[i*3] + p2[i*3+1] + p2[i*3+2] > 0; CHECK(lit == 0); }   // nothing yet outside the block
    // then the balls go and white spreads out from the block to both ends
    bool grew = false; int widthWas = 0; bool wider = true;
    for (int f = 0; f < 100 && z.flashGlow == 0; f++) { z.step(0.02f);
      if (z.pinGrow > 0) { grew = true; render(z, px.data(), 0.02f); int w = 0; for (int i = 0; i < N; i++) w += px[i*3] + px[i*3+1] + px[i*3+2] > 0;
        wider = wider && w >= widthWas; widthWas = w; CHECK(count(z) == 0); } }
    CHECK(grew && wider && widthWas > 60 && widthWas < N);
    CHECK(z.flashGlow > 1 && z.anySpark() && z.target == 0 && z.target2 == 299 && z.pos == 0 && z.pos2 == 299);
    std::fill(px.begin(), px.end(), 0); render(z, px.data(), 0.02f);
    int white = 0, colour = 0;
    for (int i = 0; i < N; i++) { bool w = px[i*3] > 200 && px[i*3+1] > 200 && px[i*3+2] > 200; white += w; colour += !w && (px[i*3] > 200 || px[i*3+1] > 200 || px[i*3+2] > 200); }
    CHECK(white > N * 0.7 && colour > N * 0.05);                 // now the whole bar
    int lit1 = 0; for (int f = 0; f < 40; f++) z.step(0.02f);
    render(z, px.data(), 0.02f); for (int i = 0; i < N; i++) lit1 += px[i*3] + px[i*3+1] + px[i*3+2] > 60;
    CHECK(lit1 > N * 0.1 && lit1 < N * 0.8);                     // partly dissolved: some LEDs out, some still lit
    // a ball left touching a paddle buds off a new one after PIN_WALL_SEC; one that isn't touching never does
    { Toy wl; wl.begin(N); wl.setMode(Mode::Pinball); for (auto& q : wl.parts) q.live = false;
      float touch = wl.pos + wl.pinPad() + wl.pinR();
      wl.fusionAdd(touch, 0, 0, 0); wl.fusionAdd(150, 0, 100, 0);
      for (int f = 0; f < 140; f++) wl.step(0.02f); CHECK(count(wl) == 2 && wl.moving());
      for (int f = 0; f < 20; f++) wl.step(0.02f); CHECK(count(wl) == 3);
      for (int f = 0; f < 50 * 60; f++) wl.step(0.02f); CHECK(count(wl) <= Toy::PIN_MAX_BALLS);
      // a ball that keeps getting knocked a little way off the paddle still buds: the wait isn't started over each time
      { Toy jo; jo.begin(N); jo.setMode(Mode::Pinball); for (auto& q : jo.parts) q.live = false;
        Toy::Part* b = jo.fusionAdd(touch, 0, 0, 0);
        for (int f = 0; f < 50 * 8 && count(jo) == 1; f++) { if (f % 50 == 49) b->pos = touch + 2; if (f % 50 == 9) b->pos = touch; jo.step(0.02f); }
        CHECK(count(jo) == 2); }
      // with the strip full, a ball on a paddle doesn't pulse (nothing is coming) and doesn't keep the toy awake
      { Toy fu; fu.begin(N); fu.setMode(Mode::Pinball); for (auto& q : fu.parts) q.live = false;
        Toy::Part* b = fu.fusionAdd(touch, 0, 0, 0); for (int i = 1; i < Toy::PIN_MAX_BALLS; i++) fu.fusionAdd(40 + i * 20, 0, 0, 0);
        for (int f = 0; f < 50 * 5; f++) fu.step(0.02f);
        CHECK(count(fu) == Toy::PIN_MAX_BALLS && b->decay == 0 && !fu.moving()); }
      Toy fr; fr.begin(N); fr.setMode(Mode::Pinball); for (auto& q : fr.parts) q.live = false;
      fr.fusionAdd(100, 0, 0, 0); for (int f = 0; f < 50 * 20; f++) fr.step(0.02f); CHECK(count(fr) == 1 && !fr.moving()); }
    for (int f = 0; f < 50 * 6; f++) z.step(0.02f);
    CHECK(count(z) == 5 && z.pos < 1 && z.pos2 > 298); }

  // Matrix: green rain. Heads fall from the far end to LED 0 leaving green trails; it's green and nothing else
  { Toy t; t.begin(N); t.setSeed(4); t.setMode(Mode::Matrix); CHECK(t.matWant == 10 && t.moving());
    int most = 0, notGreen = 0, lit = 0, headsSeen = 0; bool fell = true, reached = false; float lowest = N;
    for (int f = 0; f < 50 * 30; f++) { t.step(0.02f); render(t, px.data(), 0.02f);
      int l = 0; for (auto& q : t.parts) if (q.live) { l++; if (q.vel >= 0) fell = false; if (q.pos < lowest) lowest = q.pos; }
      if (l > most) most = l;
      for (int i = 0; i < N; i++) { int r = px[i*3], g = px[i*3+1], b = px[i*3+2]; if (r + g + b == 0) continue; lit++;
        if (g < r || g < b) notGreen++;
        if (r > 120 && g > 200) headsSeen++; } }
    reached = lowest < 1;
    printf("Matrix: up to %d drops, %d lit LED-frames, %d heads\n", most, lit, headsSeen);
    CHECK(most >= 6 && most <= 10 && fell && reached && notGreen == 0 && lit > N * 50 * 30 / 8 && headsSeen > 1000);
    CHECK(px[(N - 1) * 3 + 1] >= 0);
    // a trail fades to nothing once the drops stop coming
    t.input2(-99); CHECK(t.matWant == 1); t.matWant = 0; for (auto& q : t.parts) q.live = false;
    for (int f = 0; f < 50 * 12; f++) t.step(0.02f);
    render(t, px.data(), 0.02f); { int on = 0; for (int i = 0; i < N * 3; i++) on += px[i] > 0; CHECK(on == 0); }
    // the dials: speed (drops already falling change too) and how many
    Toy d; d.begin(N); d.setMode(Mode::Matrix); for (int f = 0; f < 100; f++) d.step(0.02f);
    float v0 = 0; for (auto& q : d.parts) if (q.live) { v0 = q.vel; break; }
    d.input(5); float v1 = 0; for (auto& q : d.parts) if (q.live) { v1 = q.vel; break; }
    CHECK(v0 < 0 && v1 < v0 * 1.9f && d.matMul > 2.0f);
    d.input(99); CHECK(fabsf(d.matMul - 4.0f) < 0.001f); d.input(-99); CHECK(fabsf(d.matMul - 0.15f) < 0.001f);
    d.input2(99); CHECK(d.matWant == 24);
    for (int len : {1, 2, 5, 1200}) { Toy s; s.begin(len); s.setMode(Mode::Matrix); std::vector<uint8_t> p(len * 3 + 3, 0); p[len*3] = 0xAB;
      for (int f = 0; f < 300; f++) { s.step(0.02f); render(s, p.data(), 0.02f); } CHECK(p[len*3] == 0xAB && s.matWant >= 2); } }

  // Pong: swing to return, harder swing = faster ball, a resting paddle is an open goal
  { Toy t; t.begin(N); t.setSeed(3); t.setMode(Mode::Pong);
    CHECK(t.pos == 0 && t.pos2 == 299 && t.pongScore[0] == 0 && t.pongScore[1] == 0);
    run(t, 60); CHECK(t.pongPause == 0 && t.pongV < 0);         // first serve comes at the near player
    // never swing: it rolls past the resting paddle and the far side scores
    bool pt = false; for (int f = 0; f < 50 * 20 && !pt; f++) { t.step(0.02f); pt = t.pongScore[1] == 1; }
    CHECK(pt && t.pongPause > 0 && t.pongScore[0] == 0);
    render(t, px.data(), 0.02f); CHECK(px[(299-2)*3] > 0);      // a score pip at the far end
    // a swing meets the ball and sends it back; a hard swing sends it back faster than a soft one
    float out[2];
    for (int hard = 0; hard < 2; hard++) {
      Toy h; h.begin(N); h.setMode(Mode::Pong); h.pongPause = 0; h.pongX = 40; h.pongV = -80;
      bool hit = false;
      for (int f = 0; f < 100 && !hit; f++) { if (hard) h.input(4); else if (f % 3 == 0) h.input(1); h.step(0.02f); hit = h.pongV > 0; }
      CHECK(hit && h.pongScore[1] == 0); out[hard] = h.pongV; }
    printf("Pong return speed: soft %.0f, hard %.0f LEDs/s\n", out[0], out[1]);
    CHECK(out[1] > out[0] * 1.5f && out[0] >= 40);
    // the ball slows as it rolls, but never stops
    { Toy d; d.begin(N); d.setMode(Mode::Pong); d.pongPause = 0; d.pongX = 10; d.pongV = 500; d.two = true;
      d.step(0.02f); float v1 = d.pongV; for (int f = 0; f < 20; f++) d.step(0.02f);
      CHECK(d.pongV < v1 && d.pongV > 0);
      d.pongX = 10; d.pongV = 1; d.step(0.02f); CHECK(d.pongV >= d.pongSlow()); }
    // the paddle falls back to its end by itself
    { Toy b; b.begin(N); b.setMode(Mode::Pong); b.input(5); run(b, 5); CHECK(b.pos > 5); run(b, 60); CHECK(b.pos < 0.1f);
      b.input(999); CHECK(b.target <= b.pongZone() + 0.01f); }
    // the computer returns most balls until a second player takes the far paddle; with a human who never swings it always scores
    { Toy a; a.begin(N); a.setSeed(11); a.setMode(Mode::Pong); int hits = 0, tries = 0;
      for (int r = 0; r < 40; r++) { a.pongPause = 0; a.pongWin = 0; a.pongScore[0] = a.pongScore[1] = 0; a.pongX = 150; a.pongV = 120; a.pongAi[1] = 0;
        bool done = false; for (int f = 0; f < 400 && !done; f++) { a.step(0.02f); if (a.pongV < 0) { hits++; done = true; } else if (a.pongScore[0]) done = true; }
        tries++; }
      printf("Pong computer returned %d of %d\n", hits, tries); CHECK(hits > tries * 0.6 && hits < tries);
      Toy u; u.begin(N); u.setMode(Mode::Pong); u.input2(1); CHECK(u.two); u.pongPause = 0; u.pongX = 150; u.pongV = 120;
      for (int f = 0; f < 400; f++) u.step(0.02f); CHECK(u.pongScore[0] >= 1 && u.pongScore[1] == 0); }
    // first to 5 wins: celebration, then a fresh game
    { Toy w; w.begin(N); w.setMode(Mode::Pong); w.pongScore[0] = 4; w.two = true; w.pongPause = 0; w.pongX = 290; w.pongV = 200;
      for (int f = 0; f < 20; f++) w.step(0.02f); CHECK(w.pongWin > 0 && w.pongScore[0] == 5 && w.moving());
      render(w, px.data(), 0.02f); int blue = 0; for (int i = 0; i < N; i++) blue += px[i*3+2] > px[i*3] && px[i*3+2] > 40; CHECK(blue > N / 4);
      for (int f = 0; f < 50 * 5; f++) w.step(0.02f); CHECK(w.pongWin == 0 && w.pongScore[0] == 0 && w.pongScore[1] == 0); }
    // ice: two pushes back into your own wall fire a shard; when it meets the ball, the ball slows right down and stays slow
    { Toy c; c.begin(N); c.setMode(Mode::Pong); c.two = true; c.pongPause = 0; c.pongX = 200; c.pongV = -400;
      c.input(-1); for (int f = 0; f < 15; f++) c.step(0.02f); CHECK(!c.iceOn[0] && c.pos < 0.1f);   // one push: no shard, and the paddle didn't swing
      render(c, px.data(), 0.02f); CHECK(px[2] > px[0]);                                            // ...but its end glows blue
      c.input(-1); CHECK(c.iceOn[0]);
      float v0 = fabsf(c.pongV); bool chilled = false;
      for (int f = 0; f < 100 && !chilled; f++) { c.step(0.02f); chilled = c.pongChill > 0; }
      CHECK(chilled && fabsf(c.pongV) < v0 * 0.5f);
      printf("Pong ice: %.0f -> %.0f LEDs/s\n", v0, fabsf(c.pongV));
      c.input(-1); for (int f = 0; f < 15; f++) c.step(0.02f); c.input(-1); CHECK(!c.iceOn[0]);          // recharging: no second shard yet
      for (int f = 0; f < 50 * 5; f++) c.step(0.02f);
      c.input(-1); for (int f = 0; f < 15; f++) c.step(0.02f); c.input(-1); CHECK(c.iceOn[0] || c.pongPause > 0 || c.pos > 0.8f);
      Toy e; e.begin(N); e.setMode(Mode::Pong); e.input2(-1); for (int f = 0; f < 15; f++) e.step(0.02f); e.input2(-1); CHECK(e.iceOn[1] && e.iceV[1] < 0);   // the far player too
      Toy g; g.begin(N); g.setMode(Mode::Pong); g.input(3); CHECK(g.target > 0); }                     // turning out still swings
    // Colour drop: bars fall and stack; matching the colour of the top bar pops both
    { Toy d; d.begin(N); d.setSeed(9); d.setMode(Mode::Drop);
      CHECK(d.dropFalling && d.dropN == 0 && d.dropFallLen >= d.dropUnit());
      for (int f = 0; f < 50 * 20 && d.dropN == 0; f++) d.step(0.02f);
      CHECK(d.dropN == 1);                                         // the first one landed
      int c0 = d.dropCol[0];
      for (int f = 0; f < 50 && !d.dropFalling; f++) d.step(0.02f);
      while (d.dropFallCol != c0) d.input(1);                      // turn it to the same colour
      bool popped = false;
      for (int f = 0; f < 50 * 20 && !popped; f++) { d.step(0.02f); popped = d.dropPop > 0; }
      CHECK(popped && d.dropPopN == 2);
      render(d, px.data(), 0.02f);
      for (int f = 0; f < 50; f++) d.step(0.02f); CHECK(d.dropN == 0 && d.dropScore == 1);
      d.input(1); int cBefore = d.dropFallCol; d.input(1); CHECK(d.dropFallCol != cBefore);   // the dial cycles colours
      float p0 = d.dropPos; d.input2(1); d.step(0.02f); float fast = p0 - d.dropPos;
      Toy e; e.begin(N); e.setSeed(9); e.setMode(Mode::Drop); float q0 = e.dropPos; e.step(0.02f); CHECK(fast > (q0 - e.dropPos) * 2);   // the second dial drops it faster
      // never matching: the stack fills, the game ends and a new one starts
      Toy g; g.begin(60); g.setSeed(4); g.setMode(Mode::Drop); bool over = false;
      for (int f = 0; f < 50 * 300 && !over; f++) { if (g.dropFalling && g.dropN && g.dropFallCol == g.dropCol[g.dropN - 1]) g.input(1); g.step(0.02f); over = g.dropOver > 0; }
      CHECK(over); for (int f = 0; f < 100; f++) g.step(0.02f); CHECK(g.dropN == 0 && g.dropOver <= 0); }
    // tiny strips and long idle: nothing breaks, and the toy can end once you stop
    { Toy s2; s2.begin(12); s2.setMode(Mode::Pong); for (int f = 0; f < 4000; f++) { if (f % 9 == 0) s2.input(1); if (f % 13 == 0) s2.input2(-1); s2.step(0.02f); render(s2, px.data(), 0.02f); }
      Toy q; q.begin(N); q.setMode(Mode::Pong); for (int f = 0; f < 50 * 30; f++) q.step(0.02f); CHECK(!q.moving() || q.pongWin > 0); } }

  // A new mode starts fresh: no second player, default settings
  { Toy t; t.begin(N); t.setMode(Mode::Follow); t.input2(3); t.setMode(Mode::Paint);
    CHECK(!t.two && t.trailMul == 1 && t.gravMul == 1 && t.rate == 1 && t.anchor == t.center()); }

  // Wild second-dial input in every mode, every size: stays on the strip, no invalid numbers
  for (int len : {1, 2, 5, 60, 300, 1200}) for (int m = 0; m < (int)Mode::Count; m++) {
    Toy t; t.begin(len); t.setSeed(len + m); t.setMode((Mode)m);
    std::vector<uint8_t> big(len * 3, 0);
    for (int f = 0; f < 600; f++) {
      if (f % 7 == 0) t.input2((f % 3) - 1 ? 40 : -40);
      if (f % 11 == 0) t.input(f % 2 ? 9 : -9);
      t.step(f % 50 == 0 ? 0.3f : 0.02f); render(t, big.data(), 0.02f);
      bool ok = std::isfinite(t.pos) && std::isfinite(t.pos2) && std::isfinite(t.vel) && std::isfinite(t.anchor)
             && t.pos2 >= 0 && t.pos2 <= len - 1 && t.anchor >= 0 && t.anchor <= len - 1;
      if (!ok) { printf("FAIL: mode %d len %d frame %d\n", m, len, f); fails++; break; }
    }
  }

  // Swarm: the second dial splits off a blue cloud; two clouds together for 2 s are one again, and it splits again
  { Toy w; w.begin(120); w.setSeed(11); w.setMode(Mode::Swarm);
    w.input2(-1); CHECK(w.two);
    for (int f = 0; f < 150; f++) w.step(0.02f);             // apart: still two
    CHECK(w.two && w.swarmTogether == 0);
    w.target2 = w.target;                                    // bring Dial 2's cloud onto Dial 1's
    float t = 0; while (w.two && t < 6) { w.step(0.02f); t += 0.02f; }
    CHECK(!w.two && t > 2.0f && t < 5.0f);   // (the trip from the far end, then 2 s together)
    for (int f = 0; f < 150; f++) w.step(0.02f);
    bool yellow = true; for (int i = 1; i < 24; i += 2) if (w.parts[i].live && w.parts[i].hue > 70) yellow = false;
    CHECK(yellow);
    w.input2(-3); CHECK(w.two && fabsf(w.target2 - w.target) < 10);   // splits off where the cloud is
  }
  printf(fails ? "%d FAILED\n" : "all second-dial tests passed\n", fails);
  return fails != 0;
}
