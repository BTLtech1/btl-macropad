// The pad's own light-toy engine (BTL_Macropad/toy_logic.h), built as a small library so BTL Music can draw
// the very same pictures and send them straight to WLED lights, with no pad involved. One source of truth:
// a change to a toy mode in the firmware changes it here too.
#include "../../BTL_Macropad/toy_logic.h"
#include "../../BTL_Macropad/music_link.h"

#ifdef _WIN32
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif

struct Show { toy::Toy t; music::Link link; };

API int btl_api() { return 2; }
API int btl_max_leds() { return toy::Toy::MAX_HEAT; }
API int btl_modes() { return (int)toy::Mode::Count; }
API void* btl_new(int leds, unsigned seed) {
  Show* s = new Show();
  if (leds < 1) leds = 1;
  if (leds > toy::Toy::MAX_HEAT) leds = toy::Toy::MAX_HEAT;
  s->t.begin(leds); s->t.setSeed(seed);
  return s;
}
API void btl_free(void* h) { delete (Show*)h; }
API void btl_mode(void* h, int mode) {
  Show* s = (Show*)h;
  if (mode < 0 || mode >= (int)toy::Mode::Count) return;
  s->t.setMode((toy::Mode)mode); s->link.reset();
}
// which: 0 = the toy dial, 1 = the second dial, 2 = the third control (Matrix's tail length, the LED finder's colour)
API void btl_dial(void* h, int which, int clicks) { Show* s = (Show*)h; if (which == 2) s->t.input3(clicks); else if (which) s->t.input2(clicks); else s->t.input(clicks); }
// Music bars' walls: where the strip turns corners (LED numbers in the toy's picture), and repeat or share the bars
API void btl_walls(void* h, const int* cuts, int n, int repeat) { ((Show*)h)->t.setBarWalls(cuts, n, repeat != 0); }
// The second dial clicked: switches what it does where a mode has a choice (Matrix: tail length; LED finder: red or white)
API void btl_click2(void* h) { Show* s = (Show*)h; if (s->t.hasAlt()) s->t.alt2 = !s->t.alt2; }
// LED finder: the LED it's on (in the toy's picture)
API int btl_finder(void* h) { return ((Show*)h)->t.findAt; }
// One message from the detector (the same bytes the pad gets): exactly what the pad does with it.
API int btl_music(void* h, const unsigned char* d, int len) {
  Show* s = (Show*)h; music::Msg m;
  if (!music::parse(d, len, m)) return 0;
  bool fresh = s->link.fresh(m), beat = s->link.freshBeat(m);
  if (!s->t.wantsMusic()) return 1;
  s->t.musicLevels(m.volume, m.bass, m.swell, m.hue);
  s->t.musicBands(m.bands);
  s->t.musicTempo(m.beatOn, m.bpm);
  if (beat && m.beatOn) s->t.musicBeat(m.beatPos);
  if (fresh) s->t.musicHit(m.kick, m.clap, m.hat, m.note, m.change);
  return 1;
}
// Moves the toy on by dt seconds and draws it: px gets 3 bytes (r, g, b) per LED.
API void btl_frame(void* h, float dt, unsigned char* px) {
  Show* s = (Show*)h;
  if (dt > 0.1f) dt = 0.1f;
  s->t.step(dt); toy::render(s->t, px, dt);
}
