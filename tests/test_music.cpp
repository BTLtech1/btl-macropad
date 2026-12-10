// The Music toy mode and the message from the BTL Music app (music_link.h).
#include "../BTL_Macropad/toy_logic.h"
#include "../BTL_Macropad/music_link.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdlib>
using namespace toy;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main() {
  const int N = 300;
  std::vector<uint8_t> px(N * 3);
  auto parts = [](Toy& t, int kind) { int n = 0; for (auto& q : t.parts) n += q.live && q.kind == kind; return n; };
  auto lit = [&](int lo, int hi) { int n = 0; for (int i = lo; i < hi; i++) n += px[i*3] + px[i*3+1] + px[i*3+2] > 0; return n; };

  // the message: same bytes as pc-app/btl_music/link.py packs
  { uint8_t d[18] = {'B','T','L','M', 1, 7, 3, 204, 1, 0, 0, 255, 128, 255, 64, 0, 200, 191};
    music::Msg m; CHECK(music::parse(d, 18, m));
    CHECK(m.seq == 7 && m.evseq == 3 && fabsf(m.kick - 0.8f) < 0.01f && m.clap > 0 && m.hat == 0 && m.note == 0 && m.change == 1.0f);
    CHECK(fabsf(m.volume - 0.502f) < 0.01f && m.bass == 1.0f && fabsf(m.mid - 0.25f) < 0.01f && m.high == 0 && m.hue == 200);
    CHECK(fabsf(m.swell - 0.496f) < 0.01f);
    d[17] = 0; CHECK(music::parse(d, 18, m) && m.swell == -1.0f); d[17] = 128; CHECK(music::parse(d, 18, m) && m.swell == 0);
    CHECK(!music::parse(d, 17, m) && !music::parse(nullptr, 18, m));                 // too short, missing
    d[0] = 'X'; CHECK(!music::parse(d, 18, m)); d[0] = 'B'; d[4] = 2; CHECK(!music::parse(d, 18, m));   // not ours, a future version
    // an event is acted on once, however many packets repeat it; joining mid-stream doesn't replay the old one
    music::Link L; music::Msg a; a.evseq = 9;
    CHECK(!L.fresh(a) && !L.fresh(a)); a.evseq = 10; CHECK(L.fresh(a) && !L.fresh(a) && !L.fresh(a));
    a.evseq = 255; CHECK(L.fresh(a)); a.evseq = 0; CHECK(L.fresh(a) && !L.fresh(a));   // the counter wraps
    L.reset(); CHECK(!L.fresh(a)); }

  // the beat fields (app 0.2.0 on): 21 bytes; an 18-byte message from an older app still reads, with no beat
  { uint8_t d[21] = {'B','T','L','M', 1, 7, 3, 0, 0, 0, 0, 0, 128, 255, 64, 0, 200, 128, 9, 128 | 2, 128};
    music::Msg m; CHECK(music::parse(d, 21, m) && m.hasBeat && m.beatSeq == 9 && m.beatPos == 2 && m.beatOn && m.bpm == 128);
    d[19] = 1; d[20] = 0; CHECK(music::parse(d, 21, m) && m.beatPos == 1 && !m.beatOn && m.bpm == 0);
    CHECK(music::parse(d, 18, m) && !m.hasBeat && !m.beatOn && m.bpm == 0 && m.hue == 200);
    music::Link L; music::Msg b; b.hasBeat = true; b.beatSeq = 4;
    CHECK(!L.freshBeat(b) && !L.freshBeat(b)); b.beatSeq = 5; CHECK(L.freshBeat(b) && !L.freshBeat(b));
    b.beatSeq = 255; CHECK(L.freshBeat(b)); b.beatSeq = 0; CHECK(L.freshBeat(b));           // wraps
    music::Msg old; old.beatSeq = 77; CHECK(!L.freshBeat(old));                              // an old app's message never counts as a beat
    L.reset(); CHECK(!L.freshBeat(b)); }

  // a steady beat: every beat sends two pulses from the middle that reach the ends in one beat; the "one" is bigger;
  // a bass hit is then a thump in the middle (no second pair of pulses)
  { Toy t; t.begin(N); t.setMode(Mode::Music); t.input2(-99);                                // no glow: only the events show
    auto feed = [&](int frames) { for (int f = 0; f < frames; f++) { t.musicLevels(0.5f, 0.5f, 0, 100); t.musicTempo(true, 120); t.step(0.02f); } };
    feed(1); CHECK(t.musBeatOn && fabsf(t.musBeatSec - 0.5f) < 0.001f);
    t.musicBeat(1); CHECK(parts(t, 1) == 2);
    feed(1); render(t, px.data(), 0.02f); CHECK(lit(130, 170) > 4 && lit(0, 100) == 0 && lit(200, N) == 0);
    feed(22); render(t, px.data(), 0.02f);                                                   // 0.46 s later: nearly one beat
    CHECK(lit(0, 40) > 0 && lit(260, N) > 0 && lit(120, 180) == 0);                          // they've almost reached the ends
    feed(5); CHECK(parts(t, 1) == 0);                                                        // and are gone as the next beat is due
    int ordinary, big;
    t.musicBeat(2); feed(1); render(t, px.data(), 0.02f); ordinary = lit(0, N); int bright1 = 0; for (int i = 0; i < N * 3; i++) bright1 += px[i];
    for (auto& q : t.parts) q.live = false;
    t.musicBeat(0); feed(1); render(t, px.data(), 0.02f); big = lit(0, N); int bright0 = 0; for (int i = 0; i < N * 3; i++) bright0 += px[i];
    CHECK(big > ordinary && bright0 > bright1);                                               // the bar's first beat stands out
    for (auto& q : t.parts) q.live = false;
    t.musicHit(1.0f, 0, 0, 0, 0); CHECK(parts(t, 5) == 1 && parts(t, 1) == 0);               // a bass hit: one thump, no pulses
    feed(6); render(t, px.data(), 0.02f);                                                    // once it has faded in:
    CHECK(lit(135, 165) > 6 && lit(0, 120) == 0 && lit(180, N) == 0);                        // a swell in the middle only,
    { int top = 0; for (int i = 0; i < N * 3; i++) if (px[i] > top) top = px[i]; CHECK(top > 30 && top < 120); }   // soft, nowhere near full brightness
    feed(20); CHECK(parts(t, 5) == 0);                                                       // gone in under half a second
    // faster music: faster pulses
    t.musicTempo(true, 160); t.musicBeat(1); float fast = 0; for (auto& q : t.parts) if (q.live && q.kind == 1 && q.vel > 0) fast = q.vel;
    CHECK(fabsf(fast - 150.0f / 0.375f) < 1.0f);
    for (auto& q : t.parts) q.live = false;
    // the beat is lost (calm passage): bass hits send the pulses again
    t.musicTempo(false, 0); t.musicHit(1.0f, 0, 0, 0, 0); CHECK(parts(t, 1) == 2 && parts(t, 5) == 0);
    // the app goes quiet: the beat flag drops by itself
    t.musicTempo(true, 120); for (int f = 0; f < 100; f++) t.step(0.02f); CHECK(!t.musBeatOn);
    // beats outside Music mode do nothing
    Toy o; o.begin(N); o.setMode(Mode::Ball); o.musicTempo(true, 120); o.musicBeat(0); CHECK(parts(o, 1) == 0); }

  { Toy t; t.begin(N); t.setMode(Mode::Music);
    for (int f = 0; f < 100; f++) { t.step(0.02f); render(t, px.data(), 0.02f); }
    CHECK(lit(0, N) == 3 && px[150*3] > 0 && px[150*3] < 40 && t.moving()); }

  // with the app: the strip glows in the chord colour, brighter with the volume
  { Toy t; t.begin(N); t.setMode(Mode::Music);
    for (int f = 0; f < 150; f++) { t.musicLevels(0.2f, 0.2f, 0, 0); t.step(0.02f); }       // hue 0 = red
    render(t, px.data(), 0.02f); int quiet = px[10*3];
    CHECK(lit(0, N) == N && px[10*3] > px[10*3+2] && quiet > 0 && quiet < 80);
    for (int f = 0; f < 50; f++) { t.musicLevels(1.0f, 1.0f, 0.8f, 0); t.step(0.02f); }
    render(t, px.data(), 0.02f); CHECK(px[10*3] > quiet + 30);
    // the second dial takes the glow right down: hits only
    t.input2(-99); CHECK(t.musGlow == 0); render(t, px.data(), 0.02f); CHECK(lit(0, N) == 0);
    t.input2(99); CHECK(fabsf(t.musGlow - 2.0f) < 0.001f);
    // the app stops: it fades back to the waiting dot
    for (int f = 0; f < 50 * 6; f++) t.step(0.02f);
    render(t, px.data(), 0.02f); CHECK(lit(0, N) == 3); }

  // each kind of event gets its own light
  { Toy t; t.begin(N); t.setMode(Mode::Music); t.input2(-99);                                // no glow: only the hits show
    t.musicLevels(0.5f, 0.5f, 0, 100);
    auto wait = [&](int frames) { for (int f = 0; f < frames; f++) { t.musicLevels(0.5f, 0.5f, 0, 100); t.step(0.02f); } };
    auto brightest = [&]() { int top = 0; for (int i = 0; i < N * 3; i++) if (px[i] > top) top = px[i]; return top; };
    auto anyWhite = [&]() { for (int i = 0; i < N; i++) if (px[i*3] > 150 && px[i*3+1] > 150 && px[i*3+2] > 150) return true; return false; };
    t.musicHit(1.0f, 0, 0, 0, 0); CHECK(parts(t, 1) == 2);                                  // kick: two pulses from the middle
    wait(2); render(t, px.data(), 0.02f);
    CHECK(lit(120, 180) > 2 && lit(0, 100) == 0 && lit(200, N) == 0);
    wait(10); render(t, px.data(), 0.02f); CHECK(lit(0, 100) > 0 && lit(200, N) > 0 && lit(145, 155) == 0);   // they've run outward
    CHECK(!anyWhite() && brightest() < 120);
    wait(60); CHECK(parts(t, 1) == 0);                                                       // and gone
    // clap: a few soft blooms, in colour, that fade in and out: never a white flash
    t.musicHit(0, 1.0f, 0, 0, 0); CHECK(parts(t, 2) >= 2 && parts(t, 2) <= 5);
    wait(1); render(t, px.data(), 0.02f); int early = brightest();
    wait(6); render(t, px.data(), 0.02f); int peak = brightest();
    CHECK(early > 0 && early < peak * 0.5 && peak > 40 && peak < 120 && !anyWhite());       // it fades in; its peak is well under half brightness
    { bool pastel = false; for (int i = 0; i < N; i++) if (px[i*3] + px[i*3+1] + px[i*3+2] > 60 && !(px[i*3] == px[i*3+1] && px[i*3] == px[i*3+2])) pastel = true; CHECK(pastel); }   // coloured, not grey
    wait(30); CHECK(parts(t, 2) == 0);                                                       // gone within about half a second
    // hats: one to three faint single LEDs
    t.musicHit(0, 0, 1.0f, 0, 0); CHECK(parts(t, 3) >= 1 && parts(t, 3) <= 3);
    wait(5); render(t, px.data(), 0.02f); CHECK(lit(0, N) >= 1 && lit(0, N) <= 3 && brightest() <= 64);
    wait(15); CHECK(parts(t, 3) == 0);
    t.musicHit(0, 0, 0, 1.0f, 0); CHECK(parts(t, 4) == 1);                                  // note: one slow bloom
    wait(25); CHECK(parts(t, 4) == 1);                                                       // still fading after half a second
    wait(40); CHECK(parts(t, 4) == 0);
    // a weak hit is drawn smaller than a strong one; the toy dial scales them all, within limits
    t.musicHit(0, 0.05f, 0, 0, 0); int weak = parts(t, 2); for (auto& q : t.parts) q.live = false; wait(20);
    t.musicHit(0, 1.0f, 0, 0, 0); int strong = parts(t, 2); for (auto& q : t.parts) q.live = false; wait(20);
    CHECK(weak >= 2 && weak < strong);
    t.input(99); CHECK(fabsf(t.musPunch - 2.5f) < 0.001f && fabsf(t.musBright() - 0.70f) < 0.001f);
    t.musicHit(0, 1.0f, 0, 0, 0); CHECK(parts(t, 2) > strong && parts(t, 2) <= 5);
    wait(7); render(t, px.data(), 0.02f); CHECK(!anyWhite() && brightest() <= 180);          // dial all the way up: brighter, still not white, still capped
    t.input(-99); CHECK(fabsf(t.musPunch - 0.3f) < 0.001f && fabsf(t.musBright() - 0.26f) < 0.001f); }

  // however fast the music is, each kind of event is drawn at most about three times a second
  { Toy t; t.begin(N); t.setMode(Mode::Music);
    int claps = 0, thumps = 0, hats = 0, was2 = 0, was5 = 0, was3 = 0;
    for (int f = 0; f < 100; f++) {                                                          // two seconds, a hit of every kind on EVERY frame (50 a second)
      t.musicLevels(0.8f, 0.8f, 0, (uint8_t)f); t.musicTempo(true, 150);
      for (auto& q : t.parts) q.live = false;
      t.musicHit(1.0f, 1.0f, 1.0f, 0, 0);
      if (parts(t, 2)) claps++; if (parts(t, 5)) thumps++; if (parts(t, 3)) hats++;
      (void)was2; (void)was5; (void)was3;
      t.step(0.02f); }
    printf("50 hits a second for 2 s: drawn %d claps, %d bass thumps, %d hi-hats\n", claps, thumps, hats);
    CHECK(claps >= 5 && claps <= 6 && thumps >= 5 && thumps <= 6 && hats >= 7 && hats <= 8); }

  // a worst case, frame by frame: every kind of event as fast as the app can send them, beats at the top tempo, dial
  // all the way up. No LED ever shows white, and no LED jumps by more than a third of full brightness in one frame.
  { Toy t; t.begin(N); t.setMode(Mode::Music); t.input(99);
    std::vector<uint8_t> prev(N * 3, 0); int biggest = 0; bool white = false, black = false;
    for (int f = 0; f < 50 * 20; f++) {
      t.musicLevels(0.9f, 0.9f, 0.5f, (uint8_t)(f / 3)); t.musicTempo(true, 160);
      if (f % 19 == 0) t.musicBeat((f / 19) % 4);
      t.musicHit(1.0f, 1.0f, 1.0f, f % 9 == 0 ? 1.0f : 0, f % 400 == 0 ? 1.0f : 0);
      t.step(0.02f); render(t, px.data(), 0.02f);
      for (int i = 0; i < N; i++) { if (px[i*3] > 150 && px[i*3+1] > 150 && px[i*3+2] > 150) white = true;
        if (f > 5 && px[i*3] + px[i*3+1] + px[i*3+2] == 0) black = true;
        for (int c = 0; c < 3; c++) { int d = abs((int)px[i*3+c] - (int)prev[i*3+c]); if (f > 5 && d > biggest) biggest = d; } }
      prev.assign(px.begin(), px.begin() + N * 3); }
    printf("worst case, dial at maximum: biggest one-frame jump on any LED %d of 255\n", biggest);
    CHECK(!white && !black && biggest < 85); }

  // a chord change sweeps the new colour along the strip
  { Toy t; t.begin(N); t.setMode(Mode::Music);
    for (int f = 0; f < 200; f++) { t.musicLevels(0.6f, 0.3f, 0, 0); t.step(0.02f); }       // settled on red
    for (int f = 0; f < 3; f++) { t.musicLevels(0.6f, 0.3f, 0, 170); t.step(0.02f); }       // the chord is now blue
    t.musicHit(0, 0, 0, 0, 1.0f); CHECK(t.musWipe == 0);
    bool mixed = false;
    for (int f = 0; f < 70; f++) { t.musicLevels(0.6f, 0.3f, 0, 170); t.step(0.02f); render(t, px.data(), 0.02f);
      bool redSomewhere = false, blueSomewhere = false;
      for (int i = 0; i < N; i++) { if (px[i*3] > px[i*3+2] + 10) redSomewhere = true; if (px[i*3+2] > px[i*3] + 10) blueSomewhere = true; }
      mixed = mixed || (redSomewhere && blueSomewhere); }
    CHECK(mixed && t.musWipe == 1);
    for (int f = 0; f < 150; f++) { t.musicLevels(0.6f, 0.3f, 0, 170); t.step(0.02f); }
    render(t, px.data(), 0.02f); CHECK(px[150*3+2] > px[150*3]); }                          // all blue in the end

  // events outside Music mode do nothing; a flood of hits never overflows; tiny strips are fine
  { Toy t; t.begin(N); t.setMode(Mode::Ball); t.musicHit(1, 1, 1, 1, 1); CHECK(parts(t, 1) + parts(t, 2) + parts(t, 3) + parts(t, 4) == 0);
    Toy fl; fl.begin(N); fl.setMode(Mode::Music);
    for (int f = 0; f < 2000; f++) { fl.musicLevels(1, 1, 1, (uint8_t)f); fl.musicHit(1, 1, 1, 1, f % 50 == 0 ? 1.0f : 0); fl.step(0.02f); render(fl, px.data(), 0.02f); }
    for (int len : {1, 2, 5, 12}) { Toy s; s.begin(len); s.setMode(Mode::Music); std::vector<uint8_t> p(len * 3 + 3, 0); p[len*3] = 0xAB;
      for (int f = 0; f < 300; f++) { s.musicLevels(0.7f, 0.7f, 0.2f, (uint8_t)(f * 3)); if (f % 5 == 0) s.musicHit(1, 1, 1, 1, f % 40 == 0 ? 1.0f : 0); s.step(0.02f); render(s, p.data(), 0.02f); }
      CHECK(p[len*3] == 0xAB); } }

  // the lights the app is playing on itself (app 0.6.0 on): a count and their addresses after the bands
  { uint8_t d[36] = {'B','T','L','M', 1, 7, 3, 0, 0, 0, 0, 0, 128, 255, 51, 0, 200, 128, 9, 128, 120, 1, 2, 3, 4, 5, 6,  2, 192, 168, 1, 148, 10, 0, 0, 7};
    music::Msg m; CHECK(music::parse(d, 36, m) && m.drivingCount == 2);
    uint8_t a[4] = {192, 168, 1, 148}, b[4] = {10, 0, 0, 7}, c[4] = {192, 168, 1, 128};
    CHECK(music::drives(m, a) && music::drives(m, b) && !music::drives(m, c));
    CHECK(music::parse(d, 33, m) && m.drivingCount == 1 && music::drives(m, a) && !music::drives(m, b));   // cut short: only the whole ones
    CHECK(music::parse(d, 28, m) && m.drivingCount == 0 && music::parse(d, 27, m) && m.drivingCount == 0 && !music::drives(m, a));
    d[27] = 200; CHECK(music::parse(d, 36, m) && m.drivingCount == 2); }                                  // a silly count can't read past the end
  // Music bars: six bands in the message (app 0.4.0 on); an older app's bass/mid/high are spread over the six
  { uint8_t d[27] = {'B','T','L','M', 1, 7, 3, 0, 0, 0, 0, 0, 128, 255, 51, 0, 200, 128, 9, 128, 120, 255, 204, 153, 102, 51, 0};
    music::Msg m; CHECK(music::parse(d, 27, m) && m.bands[0] == 1.0f && fabsf(m.bands[2] - 0.6f) < 0.01f && m.bands[5] == 0 && m.bpm == 120);
    CHECK(music::parse(d, 21, m) && m.bands[0] == 1.0f && fabsf(m.bands[1] - 0.6f) < 0.01f && fabsf(m.bands[2] - 0.2f) < 0.01f && m.bands[5] == 0); }
  { Toy t; t.begin(N); t.setMode(Mode::MusicBars); CHECK(t.wantsMusic() && t.moving());
    std::vector<uint8_t> px(N * 3);
    auto lit = [&](int a, int b) { int c = 0; for (int i = a; i < b; i++) c += px[i*3] + px[i*3+1] + px[i*3+2] > 60; return c; };
    // nothing from the app: just each bar's first LED, dimly
    for (int f = 0; f < 50; f++) { t.step(0.02f); render(t, px.data(), 0.02f); }
    { int on = 0; for (int i = 0; i < N; i++) on += px[i*3] + px[i*3+1] + px[i*3+2] > 0; CHECK(on == 6); }
    // bass full, treble silent: the first section fills (but for its dark gap), the last stays empty
    float bands[6] = {1, 0.5f, 0.5f, 0.5f, 0.5f, 0};
    int W = N / 6; int worst = 0; std::vector<uint8_t> prev(N * 3);
    for (int f = 0; f < 50; f++) { t.musicLevels(0.5f, 1, 0, 0); t.musicBands(bands); prev = px; t.step(0.02f); render(t, px.data(), 0.02f);
      if (f) for (int i = 0; i < N * 3; i++) worst = std::max(worst, abs(px[i] - prev[i])); }
    int gap = W / 6;
    CHECK(lit(0, W) == W - gap && lit(W - gap, W) == 0);                       // full bar, dark gap before the next
    CHECK(lit(W, 2 * W) > (W - gap) / 2 - 3 && lit(W, 2 * W) < (W - gap) / 2 + 3);   // a half bar is half lit
    CHECK(lit(5 * W, N) == 0);                                                 // the silent band: only its dim base LED
    { int white = 0; for (int i = 0; i < N; i++) white += px[i*3] > 120 && px[i*3+1] > 120 && px[i*3+2] > 120; CHECK(white == 0); }
    // the bass stops: its bar sinks over about a second, and the peak marker hangs above it for a while
    bands[0] = 0;
    for (int f = 0; f < 20; f++) { t.musicLevels(0.5f, 0, 0, 0); t.musicBands(bands); t.step(0.02f); }
    CHECK(t.musBar[0] < 0.6f && t.musBar[0] > 0.3f && t.musPeak[0] > 0.9f);
    for (int f = 0; f < 200; f++) { t.musicLevels(0.5f, 0, 0, 0); t.musicBands(bands); t.step(0.02f); }
    CHECK(t.musBar[0] == 0 && t.musPeak[0] == 0);
    // the second dial sets how many bars (2 to 8); the toy dial how tall they reach
    t.input2(2); CHECK(t.musBars == 8); t.input2(99); CHECK(t.musBars == 8); t.input2(-99); CHECK(t.musBars == 2);
    for (int f = 0; f < 150; f++) { t.musicLevels(0.5f, 0, 0, 0); t.musicBands(bands); t.step(0.02f); } render(t, px.data(), 0.02f);
    CHECK(lit(0, N / 2) == 0 && lit(N / 2, N) == 0);                           // bands 0 and 5 are both silent
    bands[5] = 0.5f; t.input(7);                                               // turned up: a half-level band now reaches the top
    for (int f = 0; f < 50; f++) { t.musicLevels(0.5f, 0, 0, 0); t.musicBands(bands); t.step(0.02f); } render(t, px.data(), 0.02f);
    CHECK(t.musBar[1] > 0.95f && lit(N / 2, N) > N / 2 * 0.75f);
    // the app goes away: the bars drop
    for (int f = 0; f < 50 * 4; f++) t.step(0.02f);
    CHECK(t.musBar[1] == 0);
    // any strip length is safe
    for (int len : {1, 2, 5, 12, 1200}) { Toy s; s.begin(len); s.setMode(Mode::MusicBars); std::vector<uint8_t> p(len * 3 + 3, 0); p[len*3] = 0xAB;
      float full[6] = {1, 1, 1, 1, 1, 1};
      for (int f = 0; f < 60; f++) { s.musicLevels(1, 1, 0, 0); s.musicBands(full); s.input2(f % 5 - 2); s.step(0.02f); render(s, p.data(), 0.02f); }
      CHECK(p[len*3] == 0xAB); } }

  // Music bars on walls. Corners at 40 and 70 on a 120 LED strip: walls of 40, 30 and 50 LEDs.
  { auto litRuns = [](const std::vector<uint8_t>& px, int a, int b) {           // how many separate lit runs between a and b
      int runs = 0; bool on = false; for (int i = a; i < b; i++) { bool l = px[i*3] + px[i*3+1] + px[i*3+2] > 60; if (l && !on) runs++; on = l; } return runs; };
    Toy t; t.begin(120); t.setMode(Mode::MusicBars);
    int cuts[] = {70, 40, 40, 0, 500};                                          // any order; repeats and out-of-range ones dropped
    t.setBarWalls(cuts, 5, false); CHECK(t.walls() == 3 && t.wallStart(1) == 40 && t.wallStart(2) == 70 && t.wallStart(3) == 120);
    float full[6] = {1, 1, 1, 1, 1, 1}; std::vector<uint8_t> px(120 * 3);
    for (int f = 0; f < 50; f++) { t.musicLevels(1, 1, 0, 0); t.musicBands(full); t.step(0.02f); } render(t, px.data(), 0.02f);
    // split: 6 bars shared 2 + 2 + 2 here (each wall gets one, the rest by length), none across a corner
    CHECK(litRuns(px, 0, 40) == 2 && litRuns(px, 40, 70) == 2 && litRuns(px, 70, 120) == 2);
    CHECK(px[39*3] + px[39*3+1] + px[39*3+2] == 0 && px[69*3] + px[69*3+1] + px[69*3+2] == 0);   // the LED before each corner is a gap
    // repeat: every wall shows all six
    t.setBarWalls(cuts, 5, true); render(t, px.data(), 0.02f);
    CHECK(litRuns(px, 0, 40) == 6 && litRuns(px, 40, 70) == 6 && litRuns(px, 70, 120) == 6);
    // fewer bars than walls (split): the longest walls get one each
    t.setBarWalls(cuts, 5, false); t.input2(-99); CHECK(t.barCount() == 2); render(t, px.data(), 0.02f);
    CHECK(litRuns(px, 0, 40) == 1 && litRuns(px, 40, 70) == 0 && litRuns(px, 70, 120) == 1);
    // repeat on a tiny wall caps the bar count so every bar still fits
    int tiny[] = {6}; t.setBarWalls(tiny, 1, true); t.input2(99); CHECK(t.barCount() == 2);
    // no walls: as before
    t.setBarWalls(nullptr, 0, false); CHECK(t.walls() == 1 && t.barCount() == 8); }
  // LED finder: one white LED moved a click at a time (the other dial 10), ticks every 10 LEDs
  { Toy t; t.begin(100); t.setMode(Mode::Finder); std::vector<uint8_t> px(300);
    CHECK(t.findAt == 0 && t.moving());
    t.input(3); t.input2(2); CHECK(t.findAt == 23); t.input(-99); CHECK(t.findAt == 0); t.input2(99); CHECK(t.findAt == 99);
    t.input(-9); t.step(0.02f); render(t, px.data(), 0.02f);
    int white = 0; for (int i = 0; i < 100; i++) if (px[i*3] == 255 && px[i*3+1] == 255 && px[i*3+2] == 255) { white++; CHECK(i == 90); }
    CHECK(white == 1 && px[50*3] > 0 && px[0*3+1] > 0 && px[10*3] + px[10*3+1] + px[10*3+2] == 0);   // marks every 50 only
    CHECK(t.hasAlt()); t.alt2 = true; render(t, px.data(), 0.02f); CHECK(px[90*3] == 255 && px[90*3+1] == 0 && px[90*3+2] == 0);   // red
    t.input3(-1); CHECK(!t.alt2); t.input3(1); CHECK(t.alt2);
    for (int f = 0; f < 50 * 30; f++) t.step(0.02f); CHECK(t.findAt == 90); }

  if (fails) { printf("%d FAILED\n", fails); return 1; }
  printf("all music tests passed\n");
  return 0;
}
