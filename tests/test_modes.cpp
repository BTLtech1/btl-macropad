#include "../BTL_Macropad/toy_logic.h"
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace toy;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
const char* names[] = {"Ball","Follow","Paint","Wander","Fireworks","Swing","Spring","Bounce","Campfire","Rain","Swarm","RainVsFire","Toggle"};
int lit(const std::vector<uint8_t>& px) { int n = 0; for (size_t i = 0; i < px.size(); i += 3) if (px[i] | px[i+1] | px[i+2]) n++; return n; }
int main() {
  CHECK((int)Mode::Count == 35);   // 35 since Egg catch was added
  // Every mode, every strip size: stays in bounds, no memory errors, survives wild input
  for (int len : {1, 2, 5, 60, 300, 1200}) for (int m = 0; m < (int)Mode::Count; m++) {
    Toy t; t.begin(len); t.setSeed(99 + m); t.setMode((Mode)m);
    std::vector<uint8_t> px(len * 3 + 3, 0); px[len * 3] = 0xAB; px[len * 3 + 1] = 0xCD; px[len * 3 + 2] = 0xEF;
    for (int f = 0; f < 50 * 15; f++) {
      if (f % 7 == 0) t.input((f / 7) % 5 - 2);
      if (f == 300) t.input(500);
      if (f == 301) t.input(-500);
      t.step(0.02f); render(t, px.data(), 0.02f);
      CHECK(t.pos >= 0 && t.pos <= len - 1);
      if (fails > 5) return 1;
    }
    CHECK(px[len * 3] == 0xAB && px[len * 3 + 1] == 0xCD && px[len * 3 + 2] == 0xEF);   // no writes past the end
    if ((Mode)m != Mode::Beams && (Mode)m != Mode::Matrix)                              // a beam's front edge runs off the end while its tail is still showing
      for (auto& q : t.parts) if (q.live) CHECK(q.pos >= 0 && q.pos <= len - 1);
  }
  // Swing: pumping in rhythm grows the swing; it then dies down
  { Toy t; t.begin(300); t.setMode(Mode::Swing); float maxD = 0;
    for (int f = 0; f < 50 * 6; f++) { if (f % 55 == 0) t.input(t.vel >= 0 ? 2 : -2); t.step(0.02f); maxD = fmaxf(maxD, fabsf(t.pos - t.center())); }
    CHECK(maxD > 20);
    for (int f = 0; f < 50 * 40; f++) t.step(0.02f);
    CHECK(!t.moving()); }
  // Spring: stretches while turning, overshoots the middle after letting go, settles
  { Toy t; t.begin(300); t.setMode(Mode::Spring);
    for (int i = 0; i < 20; i++) { t.input(2); t.step(0.02f); }
    float stretched = t.pos - t.center(); CHECK(stretched > 30);
    float minRel = 0; for (int f = 0; f < 50 * 2; f++) { t.step(0.02f); minRel = fminf(minRel, t.pos - t.center()); }
    CHECK(minRel < -5);                        // wobbled past the middle
    for (int f = 0; f < 50 * 10; f++) t.step(0.02f);
    CHECK(!t.moving()); }
  // Bounce: thrown up, falls, bounces lower each time, comes to rest on the floor
  { Toy t; t.begin(300); t.setMode(Mode::Bounce); t.input(8);
    std::vector<float> peaks; float last = 0; bool up = true;
    for (int f = 0; f < 50 * 15; f++) { t.step(0.02f); if (up && t.pos < last) { peaks.push_back(last); up = false; } if (!up && t.pos > last) up = true; last = t.pos; }
    CHECK(peaks.size() >= 3); if (peaks.size() >= 3) CHECK(peaks[0] > peaks[1] && peaks[1] > peaks[2]);
    CHECK(!t.moving() && t.pos == 0); }
  // Bounce: turning the other way slams the ball down, and it bounces higher than if you'd left it
  { auto apexAfter = [](int slam) { Toy t; t.begin(300); t.setMode(Mode::Bounce); t.input(5);
      for (int f = 0; f < 25; f++) t.step(0.02f);            // on its way up
      if (slam) t.input(-slam);                              // slam it down
      float last = t.pos, peak = 0; bool hitFloor = false;
      for (int f = 0; f < 50 * 6; f++) { t.step(0.02f); if (t.pos == 0) hitFloor = true; if (hitFloor && t.pos > peak) peak = t.pos; if (hitFloor && t.pos < last && peak > 0) break; last = t.pos; }
      return peak; };
    float plain = apexAfter(0), slammed = apexAfter(10);
    CHECK(slammed > plain * 1.3f);
    Toy r; r.begin(300); r.setMode(Mode::Bounce); r.input(-6);   // slamming a ball resting on the floor bounces it up
    for (int f = 0; f < 10; f++) r.step(0.02f);
    CHECK(r.pos > 5);
    printf("Bounce apex after a throw: %.0f plain, %.0f slammed\n", plain, slammed); }
  // Campfire: stoking makes it taller; it dies out if left alone
  { Toy t; t.begin(300); t.setMode(Mode::Campfire); std::vector<uint8_t> px(900, 0);
    for (int f = 0; f < 50; f++) { t.step(0.02f); render(t, px.data(), 0.02f); } int small = lit(px);
    for (int i = 0; i < 12; i++) t.input(1);
    for (int f = 0; f < 50; f++) { t.step(0.02f); render(t, px.data(), 0.02f); } int big = lit(px);
    CHECK(big > small + 40);
    for (int f = 0; f < 50 * 40; f++) t.step(0.02f);
    CHECK(!t.moving()); }
  // Rain: wind pushes drops one way
  { Toy t; t.begin(300); t.setMode(Mode::Rain); for (int i = 0; i < 10; i++) t.input(3);
    for (int f = 0; f < 25; f++) t.step(0.02f);
    int right = 0, left = 0; for (auto& q : t.parts) if (q.live) { if (q.vel > 0) right++; else left++; }
    CHECK(right > left * 3); CHECK(t.moving()); }
  // Swarm: fireflies gather around the dial position
  { Toy t; t.begin(300); t.setMode(Mode::Swarm); for (int i = 0; i < 40; i++) t.input(2);  // target ~229
    for (int f = 0; f < 50 * 4; f++) t.step(0.02f);
    float avg = 0; int n = 0; for (auto& q : t.parts) if (q.live) { avg += q.pos; n++; } avg /= n;
    CHECK(n == 24 && fabsf(avg - t.target) < 25); }
  // Rain vs Fire: clash point follows the dial; bigger explosions near the ends
  { auto sparksAt = [](int clicks) { Toy t; t.begin(300); t.setSeed(5); t.setMode(Mode::RainVsFire);
      for (int i = 0; i < abs(clicks); i++) t.input(clicks > 0 ? 1 : -1);
      int total = 0; for (int f = 0; f < 50 * 3; f++) { t.step(0.02f); for (auto& s : t.sparks) total += s.live; }
      return std::make_pair(total, t.front); };
    auto mid = sparksAt(0), edge = sparksAt(35);           // target = 149.5 + 35 clicks * 4 LEDs
    CHECK(fabsf(edge.second - 289.5f) < 3);
    CHECK(edge.first > mid.first * 2);
    printf("Rain vs Fire sparks: middle %d, near the end %d\n", mid.first, edge.first); }
  // Draw & erase: forward lights a trail, going back over it turns it off again
  { Toy t; t.begin(75); t.setMode(Mode::Toggle);         // 75 LEDs: 1 LED per click
    auto litCount = [&]() { int n = 0; for (int i = 0; i < 75; i++) n += t.heat[i] > 0; return n; };
    int start = (int)(t.pos + 0.5f);
    for (int i = 0; i < 30; i++) { t.input(1); t.step(0.02f); }
    for (int f = 0; f < 50; f++) t.step(0.02f);
    CHECK(litCount() == 30);                                 // 30 LEDs passed = 30 lit
    for (int i = start + 1; i <= start + 30; i++) CHECK(t.heat[i] > 0);
    for (int i = 0; i < 20; i++) { t.input(-1); t.step(0.02f); }
    for (int f = 0; f < 50; f++) t.step(0.02f);
    CHECK(litCount() == 10);                                 // came back 20: those 20 erased
    for (int i = start + 11; i <= start + 30; i++) CHECK(t.heat[i] == 0);
    for (int i = 0; i < 10; i++) { t.input(-1); t.step(0.02f); }
    for (int f = 0; f < 50; f++) t.step(0.02f);
    CHECK(litCount() == 0);                                  // all the way back: strip clear
    // a fast jump flips every LED in between, not just the end
    t.input(30);
    for (int f = 0; f < 60; f++) t.step(0.02f);
    CHECK(litCount() == 30);
    // render shows painted LEDs plus the cursor
    std::vector<uint8_t> px(225, 0); render(t, px.data(), 0.02f);
    CHECK(lit(px) >= 30);
    // on a 300 LED strip one click moves 4 LEDs and all 4 get drawn
    { Toy l; l.begin(300); l.setMode(Mode::Toggle); l.input(1); for (int f = 0; f < 50; f++) l.step(0.02f);
      int n = 0; for (int i = 0; i < 300; i++) n += l.heat[i] > 0; CHECK(n == 4); }
    CHECK(!t.moving()); }

  // Stacker: played on the keys; a stop keeps the part over the bar below; ten levels is the top; a miss ends it
  for (int len : {20, 60, 300}) {
    Toy t; t.begin(len); t.setSeed(3); t.setMode(Mode::Stacker);
    CHECK(t.wantsKeys() && t.stkLevel == 0 && t.stkLen > 0 && fabsf(t.stkHi - t.stkLo - t.stkLen0) < 0.01f);
    std::vector<uint8_t> px(len * 3);
    // perfect stops all the way up: wait for the bar to sit right over the bar below, then press
    bool won = false;
    for (int f = 0; f < 200000 && !won; f++) {
      t.step(0.005f); render(t, px.data(), 0.005f);
      if (t.stkEnd > 0) { won = t.stkWon; if (!won) break; }
      else if (t.stkWait <= 0 && fabsf(t.stkPos - t.stkLo) < 0.3f) { float l0 = t.stkLen; int lv = t.stkLevel; t.key(2); if (!t.stkEnd) CHECK(t.stkLevel == lv + 1 && t.stkLen <= l0 + 0.01f); }
    }
    CHECK(won && t.stkLevel == Toy::STK_WIN);
    for (int f = 0; f < 1000; f++) t.step(0.005f);           // the ending runs out: a new game
    CHECK(t.stkLevel == 0 && t.stkEnd <= 0);
    // half on, half off: half the bar stays
    t.stkWait = 0; t.stkPos = t.stkLo + t.stkLen * 0.5f; float keep = t.stkHi - t.stkPos; t.key(0);
    CHECK(t.stkLevel == 1 && fabsf((t.stkHi - t.stkLo) - keep) < 0.01f && t.stkCut > 0 && t.stkLen <= keep + 0.01f);
    // right off the end of the bar below: over
    t.stkWait = 0; t.stkPos = t.stkHi + 1; if (t.stkPos + t.stkLen > t.stkField()) t.stkPos = t.stkLo - t.stkLen - 1;
    if (t.stkPos >= 0) { t.key(0); CHECK(t.stkEnd > 0 && !t.stkWon && t.stkLevel == 1); }
    // a dial flick is one stop, however many clicks
    Toy d; d.begin(len); d.setSeed(5); d.setMode(Mode::Stacker); d.stkWait = 0; d.stkPos = d.stkLo;
    d.input(3); d.input(2); d.input(4); CHECK(d.stkLevel == 1);
    for (int f = 0; f < 100; f++) { d.step(0.005f); d.input(1); }   // still turning: no more stops
    CHECK(d.stkLevel == 1);
    CHECK(d.moving());
  }
  // Simon: shows the sequence, you repeat it on the keys; a wrong key or 5 s without one ends it; twenty wins
  for (int len : {8, 60, 300}) {
    Toy t; t.begin(len); t.setSeed(21); t.setMode(Mode::Simon);
    CHECK(t.wantsKeys() && t.simLen == 1 && t.simState == 0);
    std::vector<uint8_t> px(len * 3);
    auto lit = [&](int c) { int a = c * len / 4, b = (c + 1) * len / 4; int m = 0; for (int i = a; i < b; i++) { int v = px[i*3] + px[i*3+1] + px[i*3+2]; if (v > m) m = v; } return m; };
    int maxRate = 0;
    bool won = false;
    for (int round = 0; round < 25 && !won; round++) {
      // watch it show the sequence: count the glows (dark to bright) of each section, and how many in any second
      int glows = 0; bool was[4] = {}; std::vector<float> at;
      float clk = 0;
      while (t.simState == 0) { t.step(0.01f); clk += 0.01f; render(t, px.data(), 0.01f);
        for (int c = 0; c < 4; c++) { bool on = lit(c) > 200; if (on && !was[c]) { glows++; at.push_back(clk); } was[c] = on; } }
      CHECK(glows == t.simLen);
      for (size_t i = 0; i < at.size(); i++) { int n = 0; for (size_t j = i; j < at.size() && at[j] < at[i] + 1.0f; j++) n++; if (n > maxRate) maxRate = n; }
      CHECK(t.simState == 1);
      for (int i = 0; i < t.simLen; i++) { t.key(t.simSeq[i] + (i % 2) * 4); t.step(0.05f); }   // Key 5 is the same colour as Key 1
      if (t.simState == 4) { won = true; break; }
      CHECK(t.simState == 2);
      while (t.simState == 2) t.step(0.01f);
    }
    CHECK(won && t.simLen == Toy::SIM_WIN);
    CHECK(maxRate <= 3);                                    // never more than 3 glows a second
    for (int f = 0; f < 500; f++) t.step(0.01f);
    CHECK(t.simLen == 1 && t.simState == 0);                // a new game
    // a wrong key: over, and the right one is remembered
    while (t.simState == 0) t.step(0.01f);
    int right = t.simSeq[0]; t.key((right + 1) % 4);
    CHECK(t.simState == 3 && t.simMiss == right);
    render(t, px.data(), 0.01f); CHECK(lit(right) > 0 && lit((right + 1) % 4) == 0);
    for (int f = 0; f < 300; f++) t.step(0.01f);
    CHECK(t.simLen == 1 && t.simState == 0);
    // too slow: 5 s on your turn without a key is a miss
    while (t.simState == 0) t.step(0.01f);
    for (int f = 0; f < 490; f++) t.step(0.01f); CHECK(t.simState == 1);
    for (int f = 0; f < 20; f++) t.step(0.01f); CHECK(t.simState == 3);
    // keys only count on your turn
    Toy u; u.begin(60); u.setSeed(2); u.setMode(Mode::Simon); u.key(0); u.key(1); CHECK(u.simState == 0 && u.simLen == 1);
  }
  // Rhythm: notes land in the zone; the right key gets them, a wrong key or a note let past costs a life
  for (int len : {8, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Rhythm);
    CHECK(t.wantsKeys() && t.wantsMusic() && t.rhyLives == Toy::RHY_LIVES && t.rhyMade == 0);
    std::vector<uint8_t> px(len * 3);
    // a perfect player: presses each note's key as it lands. Track the zone's glows (dark to bright) per second
    std::vector<float> glowAt; bool was = false; float clk = 0; int frames = 0; float minGap = 99, lastT = -99;
    while (!(t.rhyEnd > 0) && frames < 100000) {
      t.step(0.01f); clk += 0.01f; frames++;
      for (auto& q : t.rhyN) if (q.st == 1 && fabsf(q.t - t.rhyClock) < 0.03f) {
        if (q.t != lastT) { if (lastT > -1 && q.t - lastT < minGap) minGap = q.t - lastT; lastT = q.t; }
        t.key(q.col + (frames % 2) * 4); break;   // Key 5 is the same colour as Key 1
      }
      render(t, px.data(), 0.01f);
      int z = 0; for (int i = 0; i < 2 && i < len; i++) z = std::max(z, px[i*3] + px[i*3+1] + px[i*3+2]);
      bool on = z > 200; if (on && !was) glowAt.push_back(clk); was = on;
      for (size_t i = 0; i < px.size(); i++) CHECK(px[i] <= 255);
    }
    CHECK(t.rhyEnd > 0 && t.rhyWon && t.rhyHits == Toy::RHY_TOTAL && t.rhyLives == Toy::RHY_LIVES);
    CHECK(minGap >= Toy::RHY_MIN_GAP - 0.001f);
    int maxRate = 0;
    for (size_t i = 0; i < glowAt.size(); i++) { int n = 0; for (size_t j = i; j < glowAt.size() && glowAt[j] < glowAt[i] + 1.0f; j++) n++; if (n > maxRate) maxRate = n; }
    CHECK(maxRate <= 3);                                     // the zone never glows more than 3 times a second
    CHECK((int)glowAt.size() >= Toy::RHY_TOTAL / 2);
    for (int f = 0; f < 500; f++) t.step(0.01f);
    CHECK(t.rhyEnd <= 0 && t.rhyMade < 8 && t.rhyLives == Toy::RHY_LIVES);   // a new game
    // nobody playing: notes slide past, five of them and it's over
    Toy u; u.begin(len); u.setSeed(8); u.setMode(Mode::Rhythm);
    int f = 0; while (!(u.rhyEnd > 0) && f < 20000) { u.step(0.01f); f++; }
    CHECK(u.rhyEnd > 0 && !u.rhyWon && u.rhyLives == 0 && u.rhyDone == Toy::RHY_LIVES);
    // a wrong key as a note lands costs a life; a key with nothing near does not
    Toy w; w.begin(len); w.setSeed(3); w.setMode(Mode::Rhythm);
    w.key(2); CHECK(w.rhyLives == Toy::RHY_LIVES && w.rhyDone == 0);
    bool done = false;
    for (int k = 0; k < 2000 && !done; k++) { w.step(0.01f); for (auto& q : w.rhyN) if (q.st == 1 && fabsf(q.t - w.rhyClock) < 0.03f) { w.key((q.col + 1) % 4); done = true; break; } }
    CHECK(done && w.rhyLives == Toy::RHY_LIVES - 1 && w.rhyDone == 1 && w.rhyHits == 0);
    // the dials do nothing here
    float c0 = w.rhyClock; int l0 = w.rhyLives; w.input(5); w.input2(-5); CHECK(w.rhyClock == c0 && w.rhyLives == l0);
  }
  // Rhythm with the BTL Music app: once its beat is steady, notes land on the beat
  {
    Toy t; t.begin(100); t.setSeed(4); t.setMode(Mode::Rhythm);
    float beat = 60.0f / 100, next = 0; int onBeat = 0, checked = 0;
    for (int f = 0; f < 3000; f++) {
      float now = f * 0.01f;
      t.musicLevels(0.5f, 0.5f, 0, 0); t.musicTempo(true, 100);
      if (now >= next) { t.musicBeat(0); next += beat; }
      t.step(0.01f);
      for (auto& q : t.rhyN) if (q.st == 1 && fabsf(q.t - t.rhyClock) < 0.006f && now > 6) {
        checked++; float ph = fmodf(q.t - t.rhyBeatAt + 100 * beat, beat * 0.5f); if (ph < 0.03f || ph > beat * 0.5f - 0.03f) onBeat++;
        t.key(q.col);
      }
    }
    CHECK(checked >= 5 && onBeat == checked);
  }
  // Breakout: a swing up returns the ball, a still paddle lets it through; bricks fall one per hit; walls, balls
  for (int len : {20, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Breakout);
    CHECK(!t.wantsKeys() && t.brkServe && t.brkBalls == Toy::BRK_BALLS && t.brkMask == (1u << t.brkN) - 1);
    std::vector<uint8_t> px(len * 3);
    // nobody playing: nothing happens, the ball waits on the paddle
    for (int f = 0; f < 300; f++) t.step(0.01f);
    CHECK(t.brkServe && t.brkBalls == Toy::BRK_BALLS);
    // a flick up serves; a still paddle lets it through, and it's lost
    t.input(1); CHECK(!t.brkServe && t.brkV > 0);
    int bricks0 = __builtin_popcount(t.brkMask), f = 0;
    while (t.brkBalls == Toy::BRK_BALLS && f < 2000) { t.step(0.01f); f++; }
    CHECK(t.brkBalls == Toy::BRK_BALLS - 1 && t.brkServe && __builtin_popcount(t.brkMask) == bricks0 - 1);   // one brick on the way up
    // a player who swings as it comes down: clears all five walls without losing a ball, pops under 3 a second
    Toy u; u.begin(len); u.setSeed(7); u.setMode(Mode::Breakout);
    std::vector<float> popAt; float clk = 0; f = 0;
    while (!(u.brkEnd > 0) && f < 200000) {
      float gap = u.brkX - (u.pos + u.brkPad());
      if (u.brkServe && f % 50 == 0) u.input(1);
      if (!u.brkServe && u.brkV < 0 && gap > 0 && gap < u.brkSpeed() * 0.12f) u.input(3);
      if (u.brkV > 0 && u.target > 2) u.input(-1);
      int was = __builtin_popcount(u.brkMask) + u.brkWall * 100;
      u.step(0.01f); clk += 0.01f; f++;
      if (__builtin_popcount(u.brkMask) + u.brkWall * 100 != was) popAt.push_back(clk);
      render(u, px.data(), 0.01f);
      CHECK(u.brkX >= -1 && u.brkX <= len + 1 && u.pos >= 0 && u.pos <= u.brkZone());
    }
    CHECK(u.brkEnd > 0 && u.brkWon && u.brkBalls == Toy::BRK_BALLS && u.brkWall == Toy::BRK_WALLS);
    int maxRate = 0;
    for (size_t i = 0; i < popAt.size(); i++) { int n = 0; for (size_t j = i; j < popAt.size() && popAt[j] < popAt[i] + 1.0f; j++) n++; if (n > maxRate) maxRate = n; }
    CHECK(maxRate <= 3);
    for (f = 0; f < 500; f++) u.step(0.01f);
    CHECK(u.brkWall == 0 && u.brkServe && u.brkBalls == Toy::BRK_BALLS);           // a new game
    // three lost balls: over, then a new game
    Toy w; w.begin(len); w.setSeed(9); w.setMode(Mode::Breakout);
    for (int b = 0; b < 12 && !(w.brkEnd > 0); b++) { w.input(1); f = 0; while (!w.brkServe && !(w.brkEnd > 0) && f < 3000) { w.step(0.01f); f++; } }
    CHECK(w.brkEnd > 0 && !w.brkWon && w.brkBalls == 0);
    for (f = 0; f < 300; f++) w.step(0.01f);
    CHECK(w.brkBalls == Toy::BRK_BALLS && w.brkEnd <= 0);
    // the second dial moves the paddle too
    Toy v; v.begin(len); v.setMode(Mode::Breakout); v.input2(2); for (f = 0; f < 50; f++) v.step(0.01f); CHECK(v.pos > 0 && !v.brkServe);
  }
  // Invaders: keys (or a flick of a dial) fire; a shot stops at the first enemy; ones that reach the cannon cost a life
  for (int len : {8, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Invaders);
    CHECK(t.wantsKeys() && t.invLives == Toy::INV_LIVES && t.invWave == 0);
    std::vector<uint8_t> px(len * 3);
    // a player who fires whenever the shots in flight can't cover the enemies: wins all five waves
    int f = 0, kills = 0;
    while (!(t.invEnd > 0) && f < 100000) {
      int hp = 0, flying = 0; for (auto& q : t.invF) if (q.live) hp += q.hp; for (int i = 0; i < Toy::INV_SHOTS; i++) flying += t.invShotOn[i];
      if (hp > flying) t.key(f % 9);
      int was = 0; for (auto& q : t.invF) was += q.live;
      t.step(0.01f); f++;
      render(t, px.data(), 0.01f);
      for (auto& q : t.invF) if (q.live) CHECK(q.x > t.invGun() && q.x <= t.invTop() + 0.01f && q.hp >= 1 && q.hp <= 2);
      int now = 0; for (auto& q : t.invF) now += q.live; if (now < was) kills += was - now;
    }
    CHECK(t.invEnd > 0 && t.invWon && t.invLives == Toy::INV_LIVES && t.invWave == Toy::INV_WAVES);
    CHECK(kills == 6 + 9 + 12 + 15 + 18);
    for (f = 0; f < 500; f++) t.step(0.01f);
    CHECK(t.invEnd <= 0 && t.invWave == 0 && t.invLives == Toy::INV_LIVES);   // a new game
    // shots: at most one every 0.3 s, however fast the keys
    Toy s; s.begin(len); s.setSeed(2); s.setMode(Mode::Invaders);
    for (int k = 0; k < 10; k++) s.key(0);
    int on = 0; for (int i = 0; i < Toy::INV_SHOTS; i++) on += s.invShotOn[i]; CHECK(on == 1);
    // nobody playing: three get through, it's over, then a new game
    Toy u; u.begin(len); u.setSeed(8); u.setMode(Mode::Invaders);
    f = 0; while (!(u.invEnd > 0) && f < 20000) { u.step(0.01f); f++; }
    CHECK(u.invEnd > 0 && !u.invWon && u.invLives == 0);
    for (f = 0; f < 300; f++) u.step(0.01f);
    CHECK(u.invLives == Toy::INV_LIVES && u.invEnd <= 0);
    // a flick of a dial fires once, however many clicks
    Toy d; d.begin(len); d.setMode(Mode::Invaders); d.input(4); d.input(3); d.input2(2);
    on = 0; for (int i = 0; i < Toy::INV_SHOTS; i++) on += d.invShotOn[i]; CHECK(on == 1);
    // a pink one takes two shots
    Toy p; p.begin(len); p.setMode(Mode::Invaders); p.invF[0] = Toy::Foe{p.invTop() - 1, 0, 2, 2, true}; p.invLeft = 0;
    p.key(0); for (f = 0; f < 200 && p.invShotOn[0]; f++) p.step(0.01f); CHECK(p.invF[0].live && p.invF[0].hp == 1);
    for (f = 0; f < 40; f++) p.step(0.01f); p.key(0); for (f = 0; f < 200 && p.invF[0].live; f++) p.step(0.01f); CHECK(!p.invF[0].live);
  }
  // Missile command: a dial that comes to rest fires at its aim; bursts take out missiles; three hits ends it
  for (int len : {30, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Missile);
    CHECK(t.wantsKeys() && !t.two && t.mcLives == Toy::MC_LIVES);
    float c = t.mcMid();
    // one dial: its aim reaches the whole strip; turning and stopping fires one shot, which bursts at the aim
    t.input(200); for (int f = 0; f < 20; f++) t.step(0.01f);
    CHECK(t.mcAimTo[0] == len - 1 && t.mcAim[0] > len * 0.9f);
    int shots = 0; for (auto& q : t.mcS) shots += q.st != 0; CHECK(shots == 0);   // still within 0.3 s of the turn
    for (int f = 0; f < 15; f++) t.step(0.01f);
    shots = 0; for (auto& q : t.mcS) shots += q.st != 0; CHECK(shots == 1);
    for (int f = 0; f < 150; f++) t.step(0.01f);
    shots = 0; for (auto& q : t.mcS) shots += q.st != 0; CHECK(shots == 0);       // flew out, burst, gone; and only once
    // a missile inside a burst is gone
    Toy b; b.begin(len); b.setSeed(1); b.setMode(Mode::Missile); b.mcSpawn = 99;
    b.mcM[0] = Toy::Shell{c * 0.5f, 0, true}; b.mcAimTo[0] = b.mcAim[0] = c * 0.5f; b.key(0);
    for (int f = 0; f < 200 && b.mcM[0].live; f++) b.step(0.01f);
    CHECK(!b.mcM[0].live && b.mcLives == Toy::MC_LIVES);
    // the second dial: the right side gets its own aim, the left stays on the left, Key 2 fires on the right
    t.input2(1); CHECK(t.two);
    for (int f = 0; f < 50; f++) t.step(0.01f);
    CHECK(t.mcAim[0] < c && t.mcAim[1] > c);
    for (auto& q : t.mcS) q.st = 0; t.mcCool[1] = 0; t.key(1);
    bool right = false; for (auto& q : t.mcS) if (q.st == 1 && q.to > c) right = true; CHECK(right);
    // a player who aims ahead of each side's nearest missile, waits for the aim to settle and fires: wins
    Toy u; u.begin(len); u.setSeed(3); u.setMode(Mode::Missile); u.input2(0);
    float wait[2] = {0, 0}; int f = 0, lost = 0;
    std::vector<float> burstAt[2];
    while (!(u.mcEnd > 0) && f < 60000) {
      for (int s2 = 0; s2 < 2; s2++) {
        Toy::Shell* best = nullptr; for (auto& m : u.mcM) if (m.live && ((m.x < c) == (s2 == 0)) && (!best || fabsf(m.x - c) < fabsf(best->x - c))) best = &m;
        if (!best || u.mcCool[s2] > 0) continue;
        if (wait[s2] > 0) { if ((wait[s2] -= 0.01f) <= 0) { u.key(s2); burstAt[s2].push_back(f * 0.01f); } continue; }
        float edge = s2 ? c + u.mcBase() : c - u.mcBase(), at = best->x;
        for (int it = 0; it < 4; it++) at = best->x + best->v * (fabsf(at - edge) / (len / 1.2f) + 0.2f);
        int clicks = (int)roundf((at - u.mcAimTo[s2]) / u.stride()); if (s2) clicks = -clicks;
        if (clicks) { if (s2) u.input2(clicks); else u.input(clicks); }
        wait[s2] = 0.12f;
      }
      int l0 = u.mcLives; u.step(0.01f); f++; if (u.mcLives < l0) lost++;
      for (auto& m : u.mcM) if (m.live) CHECK(m.x >= -0.5f && m.x <= len - 0.5f);
    }
    CHECK(u.mcEnd > 0 && u.mcWon && lost == 0 && u.mcWave == Toy::MC_WAVES);
    for (int s2 = 0; s2 < 2; s2++) for (size_t i = 1; i < burstAt[s2].size(); i++) CHECK(burstAt[s2][i] - burstAt[s2][i - 1] >= 0.59f);   // each side: one shot every 0.6 s at most
    for (f = 0; f < 500; f++) u.step(0.01f);
    CHECK(u.mcEnd <= 0 && u.mcWave == 0 && u.mcLives == Toy::MC_LIVES && u.two);   // a new game, both players still in
    // nobody playing: three hits, over, then a new game
    Toy w; w.begin(len); w.setSeed(8); w.setMode(Mode::Missile);
    f = 0; while (!(w.mcEnd > 0) && f < 30000) { w.step(0.01f); f++; }
    CHECK(w.mcEnd > 0 && !w.mcWon && w.mcLives == 0);
    for (f = 0; f < 300; f++) w.step(0.01f);
    CHECK(w.mcLives == Toy::MC_LIVES && w.mcEnd <= 0);
  }
  // Jump: a key jumps; up in the air you glow brighter and barrels pass under; on the ground they bump you
  for (int len : {30, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Jump);
    CHECK(t.wantsKeys() && !t.jmpAir() && t.jmpLives == Toy::JMP_LIVES);
    std::vector<uint8_t> px(len * 3);
    int me = (int)t.jmpAt();
    render(t, px.data(), 0.01f); int ground = px[me*3] + px[me*3+1] + px[me*3+2];
    t.key(3); CHECK(t.jmpAir());
    for (int f = 0; f < 30; f++) t.step(0.01f);
    render(t, px.data(), 0.01f); int up = px[me*3] + px[me*3+1] + px[me*3+2];
    CHECK(t.jmpAir() && up > ground * 1.8);                                           // brighter up in the air
    t.key(0); float u0 = t.jmpUp; CHECK(u0 > 0.25f);                                   // no jumping again in mid-air
    for (int f = 0; f < 40; f++) t.step(0.01f); CHECK(!t.jmpAir());
    // a player who jumps just before each barrel reaches them: clears all 40 without a bump
    Toy u; u.begin(len); u.setSeed(9); u.setMode(Mode::Jump);
    int f = 0, jumps = 0; float minGap = 99, last = -99;
    while (!(u.jmpEnd > 0) && f < 100000) {
      float at = u.jmpAt();
      for (auto& b : u.jmpB) if (b.live && !b.cleared && b.x > at + 1 && (b.x - at - 1) / b.v < 0.12f && !u.jmpAir()) { u.key(0); jumps++;
        if (last > 0 && f * 0.01f - last < minGap) minGap = f * 0.01f - last; last = f * 0.01f; break; }
      u.step(0.01f); f++;
      render(u, px.data(), 0.01f);
      for (auto& b : u.jmpB) if (b.live) CHECK(b.x <= u.jmpTop() + 0.01f && b.w >= 0.5f && (b.w + 1) / b.v <= 0.45f);
    }
    CHECK(u.jmpEnd > 0 && u.jmpWon && u.jmpLives == Toy::JMP_LIVES && u.jmpCleared == Toy::JMP_WIN);
    CHECK(jumps == Toy::JMP_WIN && minGap >= Toy::JMP_AIR + 0.3f);                    // always time to land and jump again
    for (f = 0; f < 500; f++) u.step(0.01f);
    CHECK(u.jmpEnd <= 0 && u.jmpCleared == 0 && u.jmpLives == Toy::JMP_LIVES);
    // nobody playing: bumped three times, over, then a new game
    Toy w; w.begin(len); w.setSeed(8); w.setMode(Mode::Jump);
    f = 0; while (!(w.jmpEnd > 0) && f < 30000) { w.step(0.01f); f++; }
    CHECK(w.jmpEnd > 0 && !w.jmpWon && w.jmpLives == 0 && w.jmpCleared == 0);
    for (f = 0; f < 300; f++) w.step(0.01f);
    CHECK(w.jmpLives == Toy::JMP_LIVES && w.jmpEnd <= 0);
    // a flick of a dial jumps, however many clicks
    Toy d; d.begin(len); d.setMode(Mode::Jump); d.input(3); CHECK(d.jmpAir()); d.step(0.01f); float j = d.jmpUp; d.input2(2); d.input(1); CHECK(d.jmpUp == j);
  }
  // Tug of war: spinning pulls the knot your way; the computer pulls red until the second dial joins; first to 3
  for (int len : {20, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Tug);
    CHECK(!t.wantsKeys() && !t.two && t.tugReady > 0 && fabsf(t.tugM - t.center()) < 0.01f);
    std::vector<uint8_t> px(len * 3);
    // nobody playing: the computer wins three rounds, then a new match
    int f = 0; while (!(t.tugEnd > 0) && f < 20000) { t.step(0.01f); render(t, px.data(), 0.01f); CHECK(t.tugM >= 0 && t.tugM <= len - 1); f++; }
    CHECK(t.tugEnd > 0 && t.tugScore[1] == Toy::TUG_WIN && t.tugScore[0] == 0 && t.tugWho == 1);
    for (f = 0; f < 500; f++) t.step(0.01f);
    CHECK(t.tugEnd <= 0 && t.tugScore[0] == 0 && t.tugScore[1] == 0);
    // spinning hard beats the computer, round after round (it gets stronger, so spin harder each round)
    Toy u; u.begin(len); u.setSeed(6); u.setMode(Mode::Tug);
    f = 0; while (!(u.tugEnd > 0) && f < 20000) { if (f % 5 == 0) u.input(f % 10 ? -12 : 12); u.step(0.01f); f++; }   // 240 steps a second, either way
    CHECK(u.tugEnd > 0 && u.tugScore[0] == Toy::TUG_WIN && u.tugScore[1] == 0 && u.tugWho == 0);
    render(u, px.data(), 0.01f);
    // spins during the breath before a round don't count
    Toy r; r.begin(len); r.setMode(Mode::Tug); r.input(50); CHECK(r.tugPull[0] == 0);
    // two players: even pulls hold the knot; the stronger one wins the round
    Toy w; w.begin(len); w.setSeed(7); w.setMode(Mode::Tug); w.input2(0); CHECK(w.two);
    for (f = 0; f < 160; f++) w.step(0.01f);
    float m0 = w.tugM;
    for (f = 0; f < 200; f++) { if (f % 5 == 0) { w.input(6); w.input2(6); } w.step(0.01f); }
    CHECK(fabsf(w.tugM - m0) < len * 0.03f + 0.5f && w.tugRoundEnd <= 0);
    f = 0; while (w.tugRoundEnd <= 0 && f < 5000) { if (f % 5 == 0) { w.input(4); w.input2(-9); } w.step(0.01f); f++; }
    CHECK(w.tugRoundEnd > 0 && w.tugWho == 1 && w.tugScore[1] == 1 && w.tugScore[0] == 0);
  }
  // Lander: hovers until the first thrust, then falls; a thrust rises 8% of the strip; the ground crashes; gates
  for (int len : {20, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Lander);
    CHECK(t.wantsKeys() && t.lanWait && t.lanLives == Toy::LAN_LIVES);
    for (int f = 0; f < 300; f++) t.step(0.01f);
    CHECK(t.lanWait && fabsf(t.lanY - t.center()) < 0.5f && t.lanScore == 0);     // nothing happens until you start
    float y0 = t.lanY; t.key(2); CHECK(!t.lanWait);
    float top = y0; for (int f = 0; f < 60; f++) { t.step(0.01f); if (t.lanY > top) top = t.lanY; }
    CHECK(fabsf(top - y0 - len * 0.08f) < len * 0.01f + 0.3f);
    int f = 0; while (t.lanLives == Toy::LAN_LIVES && f < 1000) { t.step(0.01f); f++; }   // left alone: it falls to the ground
    CHECK(t.lanLives == Toy::LAN_LIVES - 1 && t.lanWait && t.lanHurt > 0);
    // a player who keeps in the bottom half of each gap: all 30 gates, no crash
    Toy u; u.begin(len); u.setSeed(9); u.setMode(Mode::Lander);
    std::vector<uint8_t> px(len * 3);
    float since = 9; f = 0; int crashes = 0;
    while (!(u.lanEnd > 0) && f < 100000) {
      float aim = u.lanGc - u.lanGw * 0.6f;
      if ((u.lanWait && f % 100 == 50) || (!u.lanWait && u.lanY < aim && u.lanV < u.lanKick() * 0.3f && since > 0.12f)) { u.key(0); since = 0; }
      since += 0.01f; int l0 = u.lanLives; u.step(0.01f); f++; if (u.lanLives < l0) crashes++;
      render(u, px.data(), 0.01f);
      CHECK(u.lanY >= 0 && u.lanY <= len - 1 && u.lanGw >= 1.5f && u.lanGc - u.lanGw >= 0 && u.lanGc + u.lanGw <= len - 1);
    }
    CHECK(u.lanEnd > 0 && u.lanWon && crashes == 0 && u.lanScore == Toy::LAN_WIN);
    for (f = 0; f < 500; f++) u.step(0.01f);
    CHECK(u.lanEnd <= 0 && u.lanScore == 0 && u.lanLives == Toy::LAN_LIVES && u.lanWait);
    // outside the gap as a gate passes: a crash
    Toy g; g.begin(len); g.setSeed(3); g.setMode(Mode::Lander); g.key(0);
    g.lanGc = len * 0.2f; g.lanGw = 1.5f; g.lanGate = 0.05f; g.lanY = len * 0.8f; g.lanV = 0;
    for (f = 0; f < 10; f++) g.step(0.01f);
    CHECK(g.lanLives == Toy::LAN_LIVES - 1);
    // three crashes: over, then a new game
    Toy w; w.begin(len); w.setSeed(8); w.setMode(Mode::Lander);
    for (int k = 0; k < 5 && !(w.lanEnd > 0); k++) { w.key(0); f = 0; while (!w.lanWait && !(w.lanEnd > 0) && f < 3000) { w.step(0.01f); f++; } }
    CHECK(w.lanEnd > 0 && !w.lanWon && w.lanLives == 0);
    for (f = 0; f < 300; f++) w.step(0.01f);
    CHECK(w.lanLives == Toy::LAN_LIVES && w.lanEnd <= 0);
    // a flick of a dial thrusts once
    Toy d; d.begin(len); d.setMode(Mode::Lander); d.input(5); CHECK(!d.lanWait && d.lanFlame > 0);
    d.step(0.05f); float v = d.lanV; d.input2(1); CHECK(d.lanV == v); d.step(0.1f); d.step(0.05f); d.input2(1); CHECK(d.lanV == d.lanKick());
  }
  // Kaboom: things land where they're drawn, brighter as they fall; the bucket under one catches it
  for (int len : {20, 60, 100, 300}) {
    Toy t; t.begin(len); t.setSeed(5); t.setMode(Mode::Kaboom);
    CHECK(!t.wantsKeys() && t.kbLives == Toy::KB_LIVES && t.kbCaught == 0);
    std::vector<uint8_t> px(len * 3);
    // a thing glows brighter as it falls, at the spot it will land
    Toy g; g.begin(len); g.setMode(Mode::Kaboom); g.kbNext = 99; g.kbD[0] = Toy::Drop{(float)(int)(g.kbHi() * 0.9f), 0, 1.5f, 0, true};
    g.target = g.pos = 0;
    int at = (int)g.kbD[0].x, was = 0; bool brighter = true;
    for (int f = 0; f < 140; f += 10) { render(g, px.data(), 0.01f); int v = px[at*3] + px[at*3+1] + px[at*3+2]; if (v < was) brighter = false; was = v; for (int k = 0; k < 10; k++) g.step(0.01f); }
    CHECK(brighter && was > 150);
    for (int f = 0; f < 20; f++) g.step(0.01f);
    CHECK(!g.kbD[0].live && g.kbLives == Toy::KB_LIVES - 1 && g.kbBoom > 0);       // not under it: it hit the ground
    // the bucket under it: caught
    Toy c; c.begin(len); c.setMode(Mode::Kaboom); c.kbNext = 99; c.kbD[0] = Toy::Drop{c.pos, 1.4f, 1.5f, 0, true};
    for (int f = 0; f < 20; f++) c.step(0.01f);
    CHECK(!c.kbD[0].live && c.kbCaught == 1 && c.kbLives == Toy::KB_LIVES && c.kbCatch > 0);
    // a player who slides to the next thing to land, at a steady 40 clicks a second: all 50
    Toy u; u.begin(len); u.setSeed(9); u.setMode(Mode::Kaboom);
    int f = 0;
    while (!(u.kbEnd > 0) && f < 100000) {
      Toy::Drop* nx = nullptr; for (auto& d : u.kbD) if (d.live && (!nx || d.fall - d.age < nx->fall - nx->age)) nx = &d;
      if (nx && f % 10 == 0) { int k = (int)roundf((nx->x - u.target) / u.stride()); if (k > 4) k = 4; if (k < -4) k = -4; if (k) u.input(k); }
      u.step(0.01f); f++;
      render(u, px.data(), 0.01f);
      CHECK(u.kbBx >= 0 && u.kbBx <= u.kbHi() && u.pos >= -0.5f && u.pos <= u.kbHi() + 0.5f);
      for (auto& d : u.kbD) if (d.live) CHECK(d.x >= 0 && d.x <= u.kbHi());
    }
    CHECK(u.kbEnd > 0 && u.kbWon && u.kbCaught == Toy::KB_PER_LEVEL * Toy::KB_LEVELS && u.kbLives == Toy::KB_LIVES);
    for (f = 0; f < 500; f++) u.step(0.01f);
    CHECK(u.kbEnd <= 0 && u.kbCaught == 0 && u.kbLives == Toy::KB_LIVES);
    // nobody playing: three hit the ground, over, then a new game
    f = 0; while (!(t.kbEnd > 0) && f < 30000) { t.step(0.01f); f++; }
    CHECK(t.kbEnd > 0 && !t.kbWon && t.kbLives == 0);
    for (f = 0; f < 300; f++) t.step(0.01f);
    CHECK(t.kbLives == Toy::KB_LIVES && t.kbEnd <= 0);
    // the second dial moves the bucket one LED a click
    Toy d; d.begin(len); d.setMode(Mode::Kaboom); float t0 = d.target; d.input2(1); CHECK(fabsf(d.target - t0 - 1) < 0.01f || d.target == d.kbHi() - d.kbW() * 0.5f + 0.5f);
  }
  // Egg catch: a still cup under a falling egg smashes it; moving down with it catches it, and it rides home
  for (int len : {20, 60, 100, 300}) {
    std::vector<uint8_t> px(len * 3);
    auto falling = [&](Toy& e) { for (int f = 0; f < 400 && !e.egLive; f++) e.step(0.01f); };
    Toy s; s.begin(len); s.setSeed(3); s.setMode(Mode::Egg);
    CHECK(!s.wantsKeys() && s.egLives == Toy::EG_LIVES && !s.egLive && s.pos == s.egTopMax());
    falling(s); CHECK(s.egLive && s.egY > s.pos);
    for (int f = 0; f < 300 && s.egLive; f++) s.step(0.01f);
    CHECK(!s.egLive && s.egLives == Toy::EG_LIVES - 1 && s.egSmash > 0 && s.egScore == 0);       // the cup stood still: smashed
    // the cup moving up into it: smashed too, even where it's slow
    Toy u; u.begin(len); u.setMode(Mode::Egg); falling(u);
    for (int f = 0; f < 300 && u.egLive; f++) { if (f % 2 == 0) { u.target = u.egY; u.input(0); } u.step(0.01f); }
    CHECK(u.egLives == Toy::EG_LIVES - 1);
    // a player who, once the egg is close, spins down steadily (the same speed along any strip, faster on later levels) until it's caught, then carries it
    // down at 10 clicks a second and goes back up for the next one: all 20
    Toy b; b.begin(len); b.setSeed(11); b.setMode(Mode::Egg);
    int f = 0; float acc = 0; bool go = false;
    while (!(b.egEnd > 0) && f < 400000) {
      if (b.egLive && !b.egRide) {
        if (!go && b.egY - b.pos <= len * 0.12f) go = true;
        if (go && (acc += (12 + 3 * b.egLevel()) * (len / 75.0f) / b.stride(1.0f) * 0.001f) >= 1) { acc -= 1; b.input(-1); }
      } else {
        go = false; acc = 0;
        if (b.egLive && f % 100 == 0) b.input(-1);
        else if (!b.egLive && f % 25 == 0 && b.target < b.egTopMax()) b.input(1);
      }
      b.step(0.001f); f++;
      if (f % 10 == 0) render(b, px.data(), 0.01f);
      CHECK(b.pos >= b.egTopMin() - 0.01f && b.pos <= b.egTopMax() + 0.01f);
      if (b.egLive) CHECK(b.egY >= b.pos - 0.01f && b.egY <= len);
    }
    printf("egg len %d: home %d, lives %d, %.0f s\n", len, b.egScore, b.egLives, f * 0.001);
    if (len < 30) CHECK(b.egEnd > 0 && b.egScore >= 2 * Toy::EG_PER_LEVEL);   // a short strip is coarse: the later levels are hard
    else CHECK(b.egEnd > 0 && b.egWon && b.egScore == Toy::EG_PER_LEVEL * Toy::EG_LEVELS && b.egLives == Toy::EG_LIVES);
    for (f = 0; f < 5000; f++) b.step(0.001f);
    CHECK(b.egEnd <= 0 && b.egScore == 0 && b.egLives == Toy::EG_LIVES);
    // nobody playing: three smashed, over, then a new game
    Toy n; n.begin(len); n.setMode(Mode::Egg);
    f = 0; while (!(n.egEnd > 0) && f < 30000) { n.step(0.01f); f++; render(n, px.data(), 0.01f); }
    CHECK(n.egEnd > 0 && !n.egWon && n.egLives == 0);
    for (f = 0; f < 300; f++) n.step(0.01f);
    CHECK(n.egLives == Toy::EG_LIVES && n.egEnd <= 0);
    // eggs come in colours: each a different one from the last, never red or the cup's blue
    { Toy c; c.begin(len); c.setSeed(4); c.setMode(Mode::Egg); int seen[Toy::EG_NCOLS] = {}; uint8_t last = c.egCol;
      for (int k = 0; k < 60; k++) { c.eggNext(0); CHECK(c.egCol != last && c.egCol < Toy::EG_NCOLS); last = c.egCol; seen[c.egCol]++;
        RGB e = Toy::egColour(c.egCol); CHECK(!(e.r > 200 && e.g < 90 && e.b < 90) && !(e.b > e.r + 60 && e.b > e.g + 60)); }
      int kinds = 0; for (int k : seen) kinds += k > 0; CHECK(kinds >= 5); }
    // the second dial moves the cup one LED a click
    Toy d; d.begin(len); d.setMode(Mode::Egg); float t0 = d.target; d.input2(-1); CHECK(fabsf(d.target - t0 + 1) < 0.01f);
  }
  { Toy o; o.begin(60); o.setMode(Mode::Drop); CHECK(!o.wantsKeys()); o.setMode(Mode::Ball); CHECK(!o.wantsKeys()); }

  printf(fails ? "%d FAILED\n" : "all new mode tests passed\n", fails);
  // Pictures: each new mode over 8 s
  int modes[] = {5, 6, 7, 8, 9, 10, 11};
  for (int m : modes) {
    Toy t; t.begin(300); t.setSeed(1234); t.setMode((Mode)m);
    std::vector<uint8_t> px(900, 0), img;
    for (int f = 0; f < 400; f++) {
      switch (m) {
        case 5: if (f < 160 && f % 55 == 0) t.input(t.vel >= 0 ? 3 : -3); break;
        case 6: if ((f > 20 && f < 40) || (f > 200 && f < 230)) t.input(f < 100 ? 3 : -3); break;
        case 7: if (f == 10 || f == 11 || f == 12 || f == 230 || f == 231) t.input(4); break;
        case 8: if (f > 100 && f < 140 && f % 3 == 0) t.input(1); break;
        case 9: if (f > 120 && f < 160) t.input(2); if (f > 260 && f < 300) t.input(-2); break;
        case 10: if (f > 50 && f < 120) t.input(2); if (f > 220 && f < 330) t.input(-2); break;
        case 11: if (f > 60 && f < 130) t.input(2); if (f > 200 && f < 330) t.input(-2); break;
      }
      t.step(0.02f); render(t, px.data(), 0.02f); img.insert(img.end(), px.begin(), px.end());
    }
    char fn[32]; snprintf(fn, sizeof fn, "mode_%d.ppm", m);
    FILE* o = fopen(fn, "wb"); fprintf(o, "P6\n300 400\n255\n"); fwrite(img.data(), 1, img.size(), o); fclose(o);
  }
  return fails != 0;
}
