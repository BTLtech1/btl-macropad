// BTL Macropad - light toy: physics, drawing and WLED realtime packets.
// Pure logic (no Arduino calls) so it can be unit-tested on a PC.
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace toy {

// Push the toy dial to step through these.
enum class Mode : uint8_t {
  Ball,     // flick the dial: the light flies, slows down and bounces off the ends
  Follow,   // the light follows the dial exactly
  Paint,    // like Follow, but it leaves a rainbow trail that stays
  Wander,   // drifts around on its own (random nudges); turn the dial to push it
  Fireworks,// flick to launch a rocket up the strip (harder = higher), turn to steer, it bursts into sparks
  Swing,    // hangs like a pendulum in the middle; turn in rhythm to pump it higher
  Spring,   // turn to stretch a rubber band; let go and it snaps back and wobbles
  Bounce,   // LED 0 is the floor: turn to throw the ball up, it falls and bounces lower each time
  Campfire, // turn to stoke a fire at LED 0; it grows, crackles and dies down if you stop
  Rain,     // drops twinkle along the strip; the dial blows the wind left or right
  Swarm,    // a cloud of fireflies chases the dial position
  RainVsFire,// blue rain from one end, red fire from the other; the dial moves where they clash
  Toggle,   // draw & erase: every LED the cursor passes flips on/off, so going back over a trail erases it
  Count
};
// Wander moves on its own, so it's left out: the dial never lands on it and a saved Wander becomes Ball.
inline bool offered(Mode m) { return m != Mode::Wander && (uint8_t)m < (uint8_t)Mode::Count; }
inline Mode usable(Mode m) { return offered(m) ? m : Mode::Ball; }
inline Mode next(Mode m) {
  do m = (Mode)(((uint8_t)m + 1) % (uint8_t)Mode::Count); while (!offered(m));
  return m;
}
// 1-based place in the dial's list (what the LED blinks)
inline int place(Mode m) { return (int)m + 1 - ((uint8_t)m > (uint8_t)Mode::Wander ? 1 : 0); }

struct RGB { uint8_t r, g, b; };

// Hue 0-255 around the color wheel, full saturation, value 0-255.
inline RGB hsv(uint8_t h, uint8_t v) {
  uint8_t region = h / 43;
  uint8_t rem = (uint8_t)((h - region * 43) * 6);
  uint8_t q = (uint8_t)((v * (255 - rem)) / 255);
  uint8_t t = (uint8_t)((v * rem) / 255);
  switch (region) {
    case 0:  return {v, t, 0};
    case 1:  return {q, v, 0};
    case 2:  return {0, v, t};
    case 3:  return {0, q, v};
    case 4:  return {t, 0, v};
    default: return {v, 0, q};
  }
}

struct Params {
  float kick = 35.0f;        // Ball: LEDs/second added per dial click
  float maxSpeed = 450.0f;   // Ball: LEDs/second cap
  float keepPerSec = 0.35f;  // Ball: fraction of speed left after 1 s (lower = more friction)
  float bounce = 0.85f;      // Ball: speed kept when hitting an end
  float step = 2.0f;         // Follow/Paint: LEDs per click
  float headWidth = 1.6f;    // size of the glowing dot, in LEDs
  float trailHalfLife = 0.07f; // seconds for the trail to fade to half (Ball/Follow)
};

struct Toy {
  Params p;
  Mode mode = Mode::Ball;
  int len = 1;
  float pos = 0, vel = 0, target = 0;
  float prevPos = 0;         // where the light was last frame (to draw a smooth streak)
  float hueDrift = 0;        // slowly rotates the colors
  float wanderTimer = 0.3f;  // Wander: seconds until the next random nudge
  uint32_t rng = 0x1234567u; // small random generator (seed with setSeed)

  // Fireworks
  struct Rocket { float pos, prev, vel, age; int8_t dir; uint8_t hue; bool live; };
  struct Spark  { float pos, vel, life, decay; uint8_t hue; bool live; };
  static const int MAX_ROCKETS = 4, MAX_SPARKS = 64;
  Rocket rockets[MAX_ROCKETS] = {};
  Spark sparks[MAX_SPARKS] = {};
  float gravity() const { return len * 0.9f; }              // LEDs/s^2, scales with strip length

  // Shared particles (rain drops, fireflies, rain-vs-fire) and the campfire's heat map
  struct Part { float pos, vel, life, decay, phase; uint8_t hue, kind; bool live; };
  static const int MAX_PARTS = 160, MAX_HEAT = 1200;
  Part parts[MAX_PARTS] = {};
  float heat[MAX_HEAT] = {};
  float fuel = 0, wind = 0, stretch = 0, front = 0, flashGlow = 0, sinceInput = 9;
  float spawnAcc[2] = {0, 0};
  int lastCell = 0;          // Draw & erase: the LED the cursor was last on (heat[] holds hue+1 for lit LEDs)
  bool retracing = false;    // Draw & erase: currently going back over the trail
  float center() const { return (len - 1) * 0.5f; }
  float maxLaunch() const { return sqrtf(2.0f * gravity() * (len - 1)); }  // reaches the far end
  void setSeed(uint32_t s) { rng = s ? s : 1; }
  float rand01() {           // xorshift32 -> 0..1
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (rng & 0xFFFFFF) / 16777216.0f;
  }

  void begin(int n) {
    len = n < 1 ? 1 : n;
    pos = target = prevPos = (len - 1) * 0.5f;
    vel = 0;
  }
  void place(float p) { pos = target = prevPos = p; vel = 0; }   // jump without a streak
  void setMode(Mode m) {
    mode = m; target = prevPos = pos; vel = 0;
    memset(rockets, 0, sizeof(rockets)); memset(sparks, 0, sizeof(sparks));
    memset(parts, 0, sizeof(parts)); memset(heat, 0, sizeof(heat));
    fuel = wind = stretch = flashGlow = 0; spawnAcc[0] = spawnAcc[1] = 0;
    front = target = pos;
    if (m == Mode::Swing || m == Mode::Spring) { place(center()); front = target = pos; }
    if (m == Mode::Bounce) { place(0); }
    if (m == Mode::Campfire) fuel = 0.35f;                 // starts as a small fire
    if (m == Mode::Toggle) { lastCell = (int)(pos + 0.5f); retracing = false; }
    if (m == Mode::Swarm) {
      for (int i = 0; i < 24; i++) {
        Part& q = parts[i];
        q.live = true; q.pos = pos + (rand01() - 0.5f) * 10; q.vel = 0; q.phase = rand01() * 6.28f;
        q.hue = (uint8_t)(52 + rand01() * 18);
      }
    }
  }

  // clicks: already sign-corrected and accelerated by the caller
  void input(int clicks) {
    sinceInput = 0;
    int ac = clicks < 0 ? -clicks : clicks;
    switch (mode) {
      case Mode::Swing:  vel += clicks * p.kick * 0.6f; return;
      case Mode::Spring: {
        stretch += clicks * stride();
        float c = center();
        if (c + stretch < 0) stretch = -c;
        if (c + stretch > len - 1) stretch = (len - 1) - c;
        return;
      }
      case Mode::Bounce: {                    // one way throws it up, the other slams it down so it bounces higher
        float mx = sqrtf(2.4f * len * (len - 1));   // the speed that just reaches the top
        vel += clicks * len * 0.08f;
        if (vel > mx) vel = mx;
        if (vel < -mx * 1.4f) vel = -mx * 1.4f;     // a hard slam can bounce it all the way up
        return;
      }
      case Mode::Campfire: fuel += ac * 0.05f; if (fuel > 1) fuel = 1; return;
      case Mode::Rain: wind += clicks * len * 0.02f; if (wind > len * 0.8f) wind = len * 0.8f; if (wind < -len * 0.8f) wind = -len * 0.8f; return;
      case Mode::Toggle:
        target += clicks * stride(1.0f);
        if (target < 0) target = 0;
        if (target > len - 1) target = (float)(len - 1);
        return;
      case Mode::Swarm:
      case Mode::RainVsFire:
        target += clicks * stride();
        if (target < 0) target = 0;
        if (target > len - 1) target = (float)(len - 1);
        return;
      default: break;
    }
    if (mode == Mode::Fireworks) {
      // a rocket launched in the last 0.6 s gets steered; otherwise launch a new one
      Rocket* r = nullptr;
      for (auto& k : rockets) if (k.live && k.age < 0.6f && (!r || k.age < r->age)) r = &k;
      if (r) {
        r->vel += clicks * r->dir * len * 0.05f;
        if (r->vel > maxLaunch()) r->vel = maxLaunch();
        return;
      }
      for (auto& k : rockets) if (!k.live) {
        int c = clicks < 0 ? -clicks : clicks;
        k.live = true; k.pos = k.prev = 0; k.age = 0; k.dir = clicks < 0 ? -1 : 1;
        k.vel = len * (0.55f + 0.09f * c);
        if (k.vel > maxLaunch()) k.vel = maxLaunch();
        k.hue = (uint8_t)(rand01() * 255);
        return;
      }
      return;
    }
    if (mode == Mode::Ball || mode == Mode::Wander) {
      vel += clicks * p.kick;
      if (vel > p.maxSpeed) vel = p.maxSpeed;
      if (vel < -p.maxSpeed) vel = -p.maxSpeed;
    } else {
      target += clicks * stride();
      if (target < 0) target = 0;
      if (target > len - 1) target = (float)(len - 1);
    }
  }

  // LEDs per dial click for the modes that follow the dial: 2 on short strips, more on long ones
  // (4 on 300 LEDs) so a few clicks always visibly move it
  float stride(float least) const { float s = len / 75.0f; return s > least ? s : least; }
  float stride() const { return stride(p.step); }

  void burst(const Rocket& r) {
    int n = 18 + (int)(rand01() * 14);
    for (auto& s : sparks) {
      if (s.live) continue;
      if (n-- <= 0) break;
      float dir = rand01() < 0.5f ? -1.0f : 1.0f;
      s.live = true; s.pos = r.pos; s.life = 1.0f;
      s.vel = dir * len * (0.05f + rand01() * 0.4f);
      s.decay = 0.55f + rand01() * 0.7f;
      s.hue = (uint8_t)(r.hue + (int)(rand01() * 40) - 20);
    }
  }
  void stepFireworks(float dt) {
    float hi = (float)(len - 1), g = gravity();
    for (auto& r : rockets) {
      if (!r.live) continue;
      r.age += dt;
      r.prev = r.pos;
      r.pos += r.vel * dt;
      r.vel -= g * dt;
      if (r.pos >= hi) { r.pos = hi; r.live = false; burst(r); }
      else if (r.vel <= 0) { r.live = false; burst(r); }            // top of the arc
    }
    stepSparks(dt, 0.3f, 0.25f);
  }
  // gravityFactor: share of gravity pulling sparks toward LED 0; dragKeep: speed kept per second
  void stepSparks(float dt, float gravityFactor, float dragKeep) {
    float hi = (float)(len - 1), g = gravity() * gravityFactor, drag = powf(dragKeep, dt);
    for (auto& s : sparks) {
      if (!s.live) continue;
      s.vel = s.vel * drag - g * dt;
      s.pos += s.vel * dt;
      s.life -= s.decay * dt;
      if (s.life <= 0 || s.pos < 0 || s.pos > hi) s.live = false;
    }
  }
  void addSpark(float at, float vel, float decay, uint8_t hue) {
    for (auto& s : sparks) if (!s.live) { s.live = true; s.pos = at; s.vel = vel; s.life = 1; s.decay = decay; s.hue = hue; return; }
  }
  Part* freePart() { for (auto& q : parts) if (!q.live) return &q; return nullptr; }
  void clampPos() {
    float hi = (float)(len - 1);
    if (pos < 0) { pos = 0; if (vel < 0) vel = -vel * 0.5f; }
    if (pos > hi) { pos = hi; if (vel > 0) vel = -vel * 0.5f; }
  }

  void stepToggle(float dt) {
    float k = dt * 18.0f; if (k > 1) k = 1;
    float old = pos;
    pos += (target - pos) * k;
    if (fabsf(target - pos) < 0.02f) pos = target;
    vel = (pos - old) / dt;
    // Step cell by cell. Moving onto dark LEDs draws; moving back onto the trail erases it from the tip.
    int cell = (int)(pos + 0.5f);
    int n = len < MAX_HEAT ? len : MAX_HEAT;
    while (lastCell != cell) {
      int from = lastCell, to = lastCell + (cell > lastCell ? 1 : -1);
      lastCell = to;
      if (to < 0 || to >= n || from < 0 || from >= n) continue;
      if (heat[to] > 0) { heat[from] = 0; retracing = true; }          // back onto the trail: erase where we were
      else if (retracing) { heat[from] = 0; retracing = false; }      // reached the start of the trail: last one off
      else heat[to] = 1.0f + (float)((int)(hueDrift * 4.0f) & 0xFF);  // fresh ground: draw
    }
  }

  void stepSwing(float dt) {
    const float k = 8.16f;                       // ~2.2 s per swing
    vel += -k * (pos - center()) * dt;
    vel *= powf(0.75f, dt);
    pos += vel * dt;
    clampPos();
  }
  void stepSpring(float dt) {
    float rest = center();
    if (sinceInput < 0.25f) {                    // being stretched: follow the dial
      float tgt = rest + stretch, old = pos;
      float k = dt * 20; if (k > 1) k = 1;
      pos += (tgt - pos) * k;
      vel = (pos - old) / dt;
    } else {
      stretch = 0;                               // let go: snap back and wobble
      vel += -158.0f * (pos - rest) * dt;
      vel *= powf(0.15f, dt);
      pos += vel * dt;
      if (fabsf(vel) < 0.3f && fabsf(pos - rest) < 0.05f) { vel = 0; pos = rest; }
    }
    clampPos();
  }
  void stepBounce(float dt) {
    float hi = (float)(len - 1);
    vel -= len * 1.2f * dt;
    pos += vel * dt;
    if (pos < 0) {
      pos = 0; prevPos = 0;
      vel = -vel * 0.72f;
      if (vel < len * 0.03f) vel = 0;            // settled on the floor
    }
    if (pos > hi) { pos = hi; prevPos = hi; vel = -vel * 0.5f; }
  }
  void stepCampfire(float dt) {
    fuel -= dt * 0.04f; if (fuel < 0) fuel = 0;
    float H = fuel * len * 0.85f;
    int n = len < MAX_HEAT ? len : MAX_HEAT;
    float k = dt * 10; if (k > 1) k = 1;
    for (int i = 0; i < n; i++) {
      float prof = H > 0.5f ? 1.0f - i / H : 0;
      if (prof < 0) prof = 0;
      prof = powf(prof, 0.7f);
      float tgt = prof * (0.55f + 0.9f * rand01());
      heat[i] += (tgt - heat[i]) * k;
    }
    if (fuel > 0.1f && rand01() < dt * fuel * 8)  // crackle: embers fly up from the flame tip
      addSpark(H * (0.6f + 0.4f * rand01()), len * (0.05f + 0.15f * rand01()), 1.1f + rand01() * 0.6f, (uint8_t)(10 + rand01() * 20));
    stepSparks(dt, 0.0f, 0.4f);
  }
  void stepRain(float dt) {
    float hi = (float)(len - 1);
    wind *= powf(0.5f, dt);                      // wind dies down when you stop turning
    spawnAcc[0] += len * 0.12f * dt;
    while (spawnAcc[0] >= 1) {
      spawnAcc[0] -= 1;
      Part* q = freePart(); if (!q) break;
      q->live = true; q->pos = rand01() * hi; q->vel = wind + (rand01() - 0.5f) * len * 0.02f;
      q->life = 1; q->decay = 0.7f + rand01() * 0.7f; q->hue = (uint8_t)(135 + rand01() * 30);
    }
    float k = dt * 3; if (k > 1) k = 1;
    for (auto& q : parts) {
      if (!q.live) continue;
      q.vel += (wind - q.vel) * k;
      q.pos += q.vel * dt;
      q.life -= q.decay * dt;
      if (q.life <= 0 || q.pos < 0 || q.pos > hi) q.live = false;
    }
  }
  void stepSwarm(float dt) {
    float hi = (float)(len - 1), keep = powf(0.3f, dt);
    for (auto& q : parts) {
      if (!q.live) continue;
      float acc = (target - q.pos) * 4.0f + (rand01() - 0.5f) * len * 2.2f;
      q.vel = (q.vel + acc * dt) * keep;
      q.pos += q.vel * dt;
      if (q.pos < 0) { q.pos = 0; q.vel = -q.vel; }
      if (q.pos > hi) { q.pos = hi; q.vel = -q.vel; }
      q.phase += dt * (2.0f + (q.hue & 3));
    }
    pos = target;
  }
  void clash(uint8_t kind) {
    float c = center();
    float edge = c > 0 ? fabsf(front - c) / c : 0;   // 0 = clash in the middle, 1 = at an end
    if (edge > 1) edge = 1;
    int n = 1 + (int)(edge * edge * 14 + rand01() * edge * 4);
    for (int i = 0; i < n; i++) {
      float dir = rand01() < 0.5f ? -1.0f : 1.0f;
      float r = rand01();
      uint8_t hue = r < 0.4f ? (kind == 0 ? 150 : 8) : (r < 0.7f ? 200 : (kind == 0 ? 8 : 150));
      addSpark(front, dir * len * (0.02f + 0.25f * edge) * (0.3f + 0.7f * rand01()), 1.5f - edge * 0.7f, hue);
    }
    flashGlow += 0.25f + edge * 0.5f; if (flashGlow > 1.5f) flashGlow = 1.5f;
  }
  void stepRainVsFire(float dt) {
    float hi = (float)(len - 1);
    float k = dt * 6; if (k > 1) k = 1;
    front += (target - front) * k;
    pos = front;
    for (int side = 0; side < 2; side++) {
      spawnAcc[side] += 14.0f * dt;
      while (spawnAcc[side] >= 1) {
        spawnAcc[side] -= 1;
        Part* q = freePart(); if (!q) break;
        float sp = len * 0.32f * (0.85f + 0.3f * rand01());
        q->live = true; q->kind = (uint8_t)side; q->life = 1;
        q->pos = side == 0 ? 0 : hi;
        q->vel = side == 0 ? sp : -sp;
        q->hue = side == 0 ? (uint8_t)(145 + rand01() * 20) : (uint8_t)(rand01() * 18);
      }
    }
    for (auto& q : parts) {
      if (!q.live) continue;
      q.pos += q.vel * dt;
      if ((q.kind == 0 && q.pos >= front) || (q.kind == 1 && q.pos <= front)) { q.live = false; clash(q.kind); }
    }
    flashGlow *= powf(0.02f, dt);
    stepSparks(dt, 0.0f, 0.1f);
  }

  void step(float dt) {
    if (dt <= 0) return;
    if (dt > 0.1f) dt = 0.1f;            // a stall shouldn't teleport the ball
    float hi = (float)(len - 1);
    prevPos = pos;
    hueDrift += dt * 12.0f;
    if (hueDrift >= 256) hueDrift -= 256;
    sinceInput += dt;
    switch (mode) {
      case Mode::Fireworks:  stepFireworks(dt); return;
      case Mode::Swing:      stepSwing(dt); return;
      case Mode::Spring:     stepSpring(dt); return;
      case Mode::Bounce:     stepBounce(dt); return;
      case Mode::Campfire:   stepCampfire(dt); return;
      case Mode::Rain:       stepRain(dt); return;
      case Mode::Swarm:      stepSwarm(dt); return;
      case Mode::RainVsFire: stepRainVsFire(dt); return;
      case Mode::Toggle:     stepToggle(dt); return;
      default: break;
    }

    if (mode == Mode::Wander) {             // random nudges, like something alive
      wanderTimer -= dt;
      if (wanderTimer <= 0) {
        float dir = rand01() < 0.5f ? -1.0f : 1.0f;
        vel += dir * p.kick * (1.5f + rand01() * 4.0f);
        if (vel > p.maxSpeed) vel = p.maxSpeed;
        if (vel < -p.maxSpeed) vel = -p.maxSpeed;
        wanderTimer = 0.6f + rand01() * 2.4f;
      }
    }
    if (mode == Mode::Ball || mode == Mode::Wander) {
      pos += vel * dt;
      vel *= powf(p.keepPerSec, dt);
      // bounce (loop handles very fast balls on short strips)
      for (int i = 0; i < 4 && (pos < 0 || pos > hi); i++) {
        if (pos < 0)  { pos = -pos;          vel = -vel * p.bounce; prevPos = 0; }
        if (pos > hi) { pos = 2 * hi - pos;  vel = -vel * p.bounce; prevPos = hi; }
      }
      if (pos < 0) pos = 0;
      if (pos > hi) pos = hi;
      if (fabsf(vel) < 0.4f) vel = 0;
      target = pos;
    } else {
      float k = dt * 18.0f; if (k > 1) k = 1;   // smooth but snappy
      float old = pos;
      pos += (target - pos) * k;
      if (fabsf(target - pos) < 0.02f) pos = target;
      vel = (pos - old) / dt;
    }
  }

  bool anySpark() const { for (auto& s : sparks) if (s.live) return true; return false; }
  bool moving() const {
    switch (mode) {
      case Mode::Wander: case Mode::Rain: case Mode::Swarm: case Mode::RainVsFire:
        return true;                            // ambient: keeps going until you stop it
      case Mode::Swing:    return fabsf(vel) > 0.4f || fabsf(pos - center()) > 0.3f;
      case Mode::Spring:   return sinceInput < 0.25f || fabsf(vel) > 0.3f || fabsf(pos - center()) > 0.05f;
      case Mode::Bounce:   return pos > 0.5f || vel != 0;
      case Mode::Campfire: return fuel > 0.02f || anySpark();
      default: break;
    }
    if (mode == Mode::Fireworks) {
      for (auto& r : rockets) if (r.live) return true;
      for (auto& s : sparks) if (s.live) return true;
      return false;
    }
    return fabsf(vel) > 0.4f || fabsf(target - pos) > 0.02f;
  }
};

inline void addPixel(uint8_t* px, int n, int i, RGB c) {
  if (i < 0 || i >= n) return;
  uint8_t* q = px + i * 3;
  if (c.r > q[0]) q[0] = c.r;
  if (c.g > q[1]) q[1] = c.g;
  if (c.b > q[2]) q[2] = c.b;
}
inline void fade(uint8_t* px, int n, float dt, float halfLife) {
  uint16_t k = (uint16_t)(powf(0.5f, dt / halfLife) * 256.0f);
  if (k > 256) k = 256;
  for (int i = 0; i < n * 3; i++) px[i] = (uint8_t)((px[i] * k) >> 8);
}
inline void drawSparks(const Toy& t, uint8_t* px);
inline void renderFireworks(const Toy& t, uint8_t* px, float dt) {
  int n = t.len;
  fade(px, n, dt, 0.09f);
  // dim glowing launch pad so you can see the toy is on
  for (int i = 0; i < 3 && i < n; i++) addPixel(px, n, i, {(uint8_t)(40 - i * 12), (uint8_t)(14 - i * 4), 0});
  for (auto& r : t.rockets) {
    if (!r.live) continue;
    int i = (int)(r.pos + 0.5f), j = (int)(r.prev + 0.5f);
    for (int k = j; k < i; k++) {                            // fill the path covered this frame
      float f = (i > j) ? (float)(k - j) / (i - j) : 1.0f;
      addPixel(px, n, k, {(uint8_t)(90 + 120 * f), (uint8_t)(40 + 80 * f), (uint8_t)(10 + 40 * f)});
    }
    addPixel(px, n, i, {255, 210, 140});                     // bright head
    addPixel(px, n, i - 1, {140, 70, 20});
    addPixel(px, n, i - 2, {60, 20, 0});
  }
  drawSparks(t, px);
}

inline void drawSparks(const Toy& t, uint8_t* px) {
  for (int k = 0; k < Toy::MAX_SPARKS; k++) {
    const auto& s = t.sparks[k];
    if (!s.live) continue;
    float flicker = 0.7f + 0.3f * sinf(t.hueDrift * 40.0f + k * 1.7f);
    float v = s.life * flicker; if (v > 1) v = 1; if (v < 0) v = 0;
    addPixel(px, t.len, (int)(s.pos + 0.5f), hsv(s.hue, (uint8_t)(v * 255.0f)));
  }
}
// heat 0..1 -> black, red, orange, yellow, white
inline RGB heatColor(float h) {
  if (h < 0) h = 0;
  if (h > 1) h = 1;
  float t = h * 3;
  if (t < 1) return {(uint8_t)(t * 255), 0, 0};
  if (t < 2) return {255, (uint8_t)((t - 1) * 200), 0};
  return {255, (uint8_t)(200 + (t - 2) * 55), (uint8_t)((t - 2) * 180)};
}
inline void renderCampfire(const Toy& t, uint8_t* px) {
  int n = t.len < Toy::MAX_HEAT ? t.len : Toy::MAX_HEAT;
  for (int i = 0; i < t.len; i++) {
    RGB c = i < n ? heatColor(t.heat[i]) : RGB{0, 0, 0};
    px[i * 3] = c.r; px[i * 3 + 1] = c.g; px[i * 3 + 2] = c.b;
  }
  drawSparks(t, px);
}
inline void renderToggle(const Toy& t, uint8_t* px) {
  int n = t.len < Toy::MAX_HEAT ? t.len : Toy::MAX_HEAT;
  for (int i = 0; i < t.len; i++) {
    RGB c = (i < n && t.heat[i] > 0) ? hsv((uint8_t)((int)t.heat[i] - 1), 255) : RGB{0, 0, 0};
    px[i * 3] = c.r; px[i * 3 + 1] = c.g; px[i * 3 + 2] = c.b;
  }
  // the cursor: a soft white glow so you can see where you are, even on lit LEDs
  int cur = (int)(t.pos + 0.5f);
  for (int k = -1; k <= 1; k++) {
    int i = cur + k;
    if (i < 0 || i >= t.len) continue;
    uint8_t* q = px + i * 3;
    uint8_t w = k == 0 ? 200 : 60;
    q[0] = (uint8_t)((q[0] + w) > 255 ? 255 : q[0] + w);
    q[1] = (uint8_t)((q[1] + w) > 255 ? 255 : q[1] + w);
    q[2] = (uint8_t)((q[2] + w) > 255 ? 255 : q[2] + w);
  }
}
inline void renderRain(const Toy& t, uint8_t* px, float dt) {
  fade(px, t.len, dt, 0.04f);
  for (auto& q : t.parts) {
    if (!q.live) continue;
    float v = sinf(3.14159f * q.life); if (v < 0) v = 0;     // fade in, then out
    int i = (int)(q.pos + 0.5f);
    addPixel(px, t.len, i, hsv(q.hue, (uint8_t)(v * 255)));
    int tail = (int)(fabsf(q.vel) * 0.04f);                   // windy drops streak
    for (int k = 1; k <= tail && k < 8; k++)
      addPixel(px, t.len, q.vel > 0 ? i - k : i + k, hsv(q.hue, (uint8_t)(v * 255 / (k + 1))));
  }
}
inline void renderSwarm(const Toy& t, uint8_t* px, float dt) {
  fade(px, t.len, dt, 0.06f);
  for (auto& q : t.parts) {
    if (!q.live) continue;
    float v = 0.35f + 0.65f * (0.5f + 0.5f * sinf(q.phase));
    addPixel(px, t.len, (int)(q.pos + 0.5f), hsv(q.hue, (uint8_t)(v * 255)));
  }
}
inline void renderRainVsFire(const Toy& t, uint8_t* px, float dt) {
  fade(px, t.len, dt, 0.05f);
  for (auto& q : t.parts) {
    if (!q.live) continue;
    addPixel(px, t.len, (int)(q.pos + 0.5f), hsv(q.hue, 165));   // dimmer, so the clash stands out
  }
  drawSparks(t, px);
  float c = t.center(), edge = c > 0 ? fabsf(t.front - c) / c : 0;
  float g = t.flashGlow > 1 ? 1 : t.flashGlow;
  int w = 1 + (int)(edge * 6);
  int f = (int)(t.front + 0.5f);
  for (int k = -w; k <= w; k++) {
    float fall = 1.0f - (float)(k < 0 ? -k : k) / (w + 1);
    float v = (0.35f + 0.65f * g) * fall;
    addPixel(px, t.len, f + k, {(uint8_t)(255 * v), (uint8_t)(220 * v), (uint8_t)(255 * v)});
  }
}

// Frame buffer: len*3 bytes, RGB.
// Ball/Follow fade the old frame for a trail; Paint keeps everything it touched.
inline void render(const Toy& t, uint8_t* px, float dt) {
  int n = t.len;
  switch (t.mode) {
    case Mode::Fireworks:  renderFireworks(t, px, dt); return;
    case Mode::Campfire:   renderCampfire(t, px); return;
    case Mode::Rain:       renderRain(t, px, dt); return;
    case Mode::Swarm:      renderSwarm(t, px, dt); return;
    case Mode::RainVsFire: renderRainVsFire(t, px, dt); return;
    case Mode::Toggle:     renderToggle(t, px); return;
    default: break;
  }
  if (t.mode == Mode::Spring && fabsf(t.pos - t.center()) > 0.5f) {   // the stretched band
    fade(px, n, dt, t.p.trailHalfLife);
    int a = (int)(t.center() + 0.5f), b = (int)(t.pos + 0.5f);
    if (a > b) { int x = a; a = b; b = x; }
    float tension = fabsf(t.pos - t.center()) / (t.center() > 0 ? t.center() : 1);
    for (int i = a; i <= b; i++) addPixel(px, n, i, {(uint8_t)(20 + 60 * tension), (uint8_t)(10 + 20 * tension), 0});
  }
  if (t.mode == Mode::Swing) addPixel(px, n, (int)(t.center() + 0.5f), {18, 18, 18});  // where it hangs from
  if (t.mode != Mode::Paint) {
    float keep = powf(0.5f, dt / t.p.trailHalfLife);
    uint16_t k = (uint16_t)(keep * 256.0f);
    if (k > 256) k = 256;
    for (int i = 0; i < n * 3; i++) px[i] = (uint8_t)((px[i] * k) >> 8);
  }
  float w = t.p.headWidth;
  // Draw the whole path covered since last frame so fast moves are one smooth streak.
  float lo = t.prevPos < t.pos ? t.prevPos : t.pos;
  float hi = t.prevPos < t.pos ? t.pos : t.prevPos;
  float span = hi - lo;
  int a = (int)floorf(lo - w), b = (int)ceilf(hi + w);
  for (int i = a; i <= b; i++) {
    if (i < 0 || i >= n) continue;
    float d = (i < lo) ? lo - i : (i > hi ? i - hi : 0.0f);
    float inten = 1.0f - d / w;
    if (inten <= 0) continue;
    if (span > 0.5f && d == 0.0f) {                 // streak dims toward its tail
      float fromHead = fabsf(i - t.pos) / span;
      inten *= 1.0f - 0.6f * fromHead;
    }
    uint8_t* q = px + i * 3;
    if (t.mode == Mode::Paint) {
      // new paint replaces old paint (no muddy mixing)
      RGB c = hsv((uint8_t)((int)(t.hueDrift * 4.0f) & 0xFF), 255);
      q[0] = (uint8_t)(q[0] + (c.r - q[0]) * inten);
      q[1] = (uint8_t)(q[1] + (c.g - q[1]) * inten);
      q[2] = (uint8_t)(q[2] + (c.b - q[2]) * inten);
    } else {
      uint8_t hue = (uint8_t)((i * 256L) / (n > 1 ? n : 1) + (int)t.hueDrift);  // color shows position
      RGB c = hsv(hue, (uint8_t)(inten * 255.0f));
      if (c.r > q[0]) q[0] = c.r;
      if (c.g > q[1]) q[1] = c.g;
      if (c.b > q[2]) q[2] = c.b;
    }
  }
}

// Stretches or squeezes a frame to another strip length (nearest LED), for "same picture on every light".
inline void scaleStrip(const uint8_t* src, int srcLen, uint8_t* dst, int dstLen) {
  if (srcLen <= 0 || dstLen <= 0) return;
  for (int i = 0; i < dstLen; i++) {
    int j = (int)(((long)i * srcLen + srcLen / 2) / dstLen);
    if (j >= srcLen) j = srcLen - 1;
    memcpy(dst + i * 3, src + j * 3, 3);
  }
}

// ---------- WLED UDP realtime (DNRGB, protocol 4) ----------
// [4][timeout s][start hi][start lo][r g b]... up to 489 LEDs per packet.
const int DNRGB_MAX = 489;
const int DNRGB_PACKET = 4 + DNRGB_MAX * 3;

// Builds one packet for LEDs start..start+count-1 (count clipped to 489).
// Returns the packet size in bytes.
inline int buildDnrgb(uint8_t* out, uint8_t timeoutSec, int start, const uint8_t* px, int count) {
  if (count > DNRGB_MAX) count = DNRGB_MAX;
  if (count < 0) count = 0;
  out[0] = 4;
  out[1] = timeoutSec;
  out[2] = (uint8_t)(start >> 8);
  out[3] = (uint8_t)(start & 0xFF);
  memcpy(out + 4, px + start * 3, (size_t)count * 3);
  return 4 + count * 3;
}

}  // namespace toy
