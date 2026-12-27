#include "../BTL_Macropad/config.h"
#include "../BTL_Macropad/toy_logic.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace cfg;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main() {
  // Defaults match the BTL wiring
  Config d; defaults(d, "esp32");
  CHECK(d.dial[0].a == 32 && d.dial[0].b == 33 && d.dial[0].sw == 25);
  CHECK(d.dial[1].a == 26 && d.dial[1].b == 27 && d.dial[1].sw == 14);
  CHECK(d.keyCount == 9 && d.key[0].pin == 23 && d.key[5].pin == 17 && d.key[8].pin == 13);
  CHECK(d.dial[0].role == Role::Brightness && d.dial[1].role == Role::Toy);
  CHECK(d.dial[0].push.a == Act::AllToggle && d.dial[1].push.a == Act::ToyNext && d.dial[1].hold.a == Act::ToyStop);
  CHECK(d.key[2].press.a == Act::Preset && d.key[2].press.n == 3 && d.key[2].hold.a == Act::None);   // key holds start empty
  char err[96];
  CHECK(validate(d, board("esp32"), err, sizeof err));
  Config c3; defaults(c3, "c3");
  CHECK(c3.keyCount == 5 && c3.led == 8 && c3.ledInv);
  // the BOOT button works on a new C3 or S3 pad: lights on/off, two presses = next stored pattern
  CHECK(c3.key[4].pin == 9 && c3.key[4].press.a == Act::AllToggle && clicksFor(c3, 4, 2) && clicksFor(c3, 4, 2)->act.a == Act::PatNext && maxClicksFor(c3, 0) == 1);
  CHECK(d.clickCount == 0);                                // (not on the classic ESP32: a computer can pull that pin)
  { char e2[96]; CHECK(validate(c3, board("c3"), e2, sizeof e2)); JsonDocument j; toJson(c3, j); Config r2; fromJson(j.as<JsonVariantConst>(), r2); CHECK(r2.keyCount == 5 && clicksFor(r2, 4, 2)); }
  CHECK(validate(c3, board("c3"), err, sizeof err));
  CHECK(!validate(d, board("c3"), err, sizeof err));   // ESP32 pins don't exist on C3
  Config s3d; defaults(s3d, "s3");                     // ESP32-S3: 2 dials + 9 keys on pins every S3 board has, no LED
  CHECK(s3d.key[9].pin == 0 && clicksFor(s3d, 9, 2) && clicksFor(s3d, 9, 2)->act.a == Act::PatNext);
  CHECK(s3d.keyCount == 10 && s3d.led == -1 && strcmp(board("s3").id, "s3") == 0);
  CHECK(validate(s3d, board("s3"), err, sizeof err));
  CHECK(!validate(d, board("s3"), err, sizeof err));   // ESP32 DevKit pins like 32/33 aren't on S3 boards

  // Validation catches bad wiring
  Config bad = d; bad.dial[0].b = 35;                 // D35: no pull-up
  CHECK(!validate(bad, board("esp32"), err, sizeof err)); CHECK(strstr(err, "35") != nullptr);
  bad = d; bad.key[1].pin = 23;                       // used twice
  CHECK(!validate(bad, board("esp32"), err, sizeof err)); CHECK(strstr(err, "already used") != nullptr);
  bad = d; bad.dial[1].a = -1;                        // A without B
  CHECK(!validate(bad, board("esp32"), err, sizeof err));
  bad = d; bad.dial[1].a = -1; bad.dial[1].b = -1;    // dial disabled entirely is fine
  CHECK(validate(bad, board("esp32"), err, sizeof err));

  // JSON round trip keeps everything
  d.dial[0].rev = true; d.toyMode = 3; d.toyDual = false; d.selfPlay = false; d.toyFlip = true; copyStr(d.pagePass, sizeof d.pagePass, "pw");
  d.lightCount = 2; copyStr(d.lights[0], 40, "192.168.1.148"); copyStr(d.lights[1], 40, "192.168.1.128");
  d.key[4].press = makeAction(Act::Url, 1, "http://192.168.1.50/relay/0?turn=toggle", "GET");
  d.key[5].press = makeAction(Act::Json, 1, "", "all", "{\"seg\":{\"col\":[[0,0,255]]}}");
  d.key[6].press = makeAction(Act::Cycle, 1, "3,5,7");
  JsonDocument doc; toJson(d, doc);
  std::string s; serializeJson(doc, s);
  CHECK(s.size() < 6000);
  JsonDocument doc2; CHECK(!deserializeJson(doc2, s));
  Config r; defaults(r, "esp32"); r.lightCount = 0; fromJson(doc2, r);
  CHECK(r.dial[0].rev && r.toyMode == 3 && !r.toyDual && !r.selfPlay && r.toyFlip && strcmp(r.pagePass, "pw") == 0);
  { Config fresh; CHECK(fresh.toyDual && fresh.selfPlay && !fresh.toyFlip); }                     // on unless switched off
  { // brightness dial's lowest level: 5 by default, saved, and clamped to 1-128 (0 would let the dial switch lights off)
    Config a; CHECK(a.briMin == 5);
    a.briMin = 40; JsonDocument j; toJson(a, j); Config b; fromJson(j, b); CHECK(b.briMin == 40);
    JsonDocument z; z["briMin"] = 0; Config c; fromJson(z, c); CHECK(c.briMin == 1);
    JsonDocument h; h["briMin"] = 999; Config e; fromJson(h, e); CHECK(e.briMin == 128);
    JsonDocument o; Config g; fromJson(o, g); CHECK(g.briMin == 5);                  // old settings: the usual 5
  }
  // Toy mode order and reset clicks: kept through save/load; junk, Wander, Swing (an extra, off the dial) and repeats dropped
  { Config o; JsonDocument od;
    deserializeJson(od, "{\"toyOrder\":[12,0,3,5,0,99,-1,7],\"toyResetClicks\":2}"); fromJson(od, o);
    CHECK(o.toyOrderCount == 3 && o.toyOrder[0] == 12 && o.toyOrder[1] == 0 && o.toyOrder[2] == 7 && o.toyResetClicks == 2);
    JsonDocument back; toJson(o, back); Config o2; fromJson(back, o2);
    CHECK(o2.toyOrderCount == 3 && o2.toyOrder[2] == 7 && o2.toyResetClicks == 2);
    JsonDocument bad; deserializeJson(bad, "{\"toyResetClicks\":5}"); Config o3; fromJson(bad, o3);
    CHECK(o3.toyResetClicks == 3 && o3.toyOrderCount == 0);
    JsonDocument none; deserializeJson(none, "{\"toyResetClicks\":0}"); fromJson(none, o3); CHECK(o3.toyResetClicks == 0); }
  { Config sv; CHECK(sv.presetSave == 1);                                     // saving presets needs Dial 1 held, unless changed
    JsonDocument sd; deserializeJson(sd, "{\"presetSave\":2}"); fromJson(sd, sv);
    JsonDocument sb; toJson(sv, sb); Config sv2; fromJson(sb, sv2); CHECK(sv2.presetSave == 2);
    JsonDocument sx; deserializeJson(sx, "{\"presetSave\":9}"); fromJson(sx, sv2); CHECK(sv2.presetSave == 1); }
  { Config wp; CHECK(wp.wifiPower == 0);                                      // Wi-Fi power: full unless changed
    JsonDocument wd; deserializeJson(wd, "{\"wifiPower\":1}"); fromJson(wd, wp);
    JsonDocument wb; toJson(wp, wb); Config wp2; fromJson(wb, wp2); CHECK(wp2.wifiPower == 1);
    JsonDocument wx; deserializeJson(wx, "{\"wifiPower\":9}"); fromJson(wx, wp2); CHECK(wp2.wifiPower == 0);
    CHECK(txFixedStep(0, 5) == 5 && txFixedStep(2, 5) == 3 && txFixedStep(3, 5) == 1 && txFixedStep(4, 5) == 0);
    CHECK(txFixedStep(0, 2) == 2 && txFixedStep(2, 2) == 2);                    // never above the board's limit
    int st = 5;
    for (int i = 0; i < 10; i++) st = txAutoStep(st, -35, 5);
    CHECK(st == 0);                                                             // strong signal: all the way down
    for (int i = 0; i < 10; i++) st = txAutoStep(st, -75, 5);
    CHECK(st == 5);                                                             // weak: back up
    CHECK(txAutoStep(3, -60, 5) == 3 && txAutoStep(2, -80, 2) == 2); }          // in between: stays; capped
  { Config pc; CHECK(pc.padCols == 3 && !pc.dial1Right);                      // settings page diagram layout
    JsonDocument pd2; deserializeJson(pd2, "{\"padCols\":4,\"dial1Right\":true}"); fromJson(pd2, pc);
    JsonDocument b2; toJson(pc, b2); Config pc2; fromJson(b2, pc2); CHECK(pc2.padCols == 4 && pc2.dial1Right);
    JsonDocument bad2; deserializeJson(bad2, "{\"padCols\":0}"); fromJson(bad2, pc2); CHECK(pc2.padCols == 3); }
  // which S3 board: not said unless picked, kept once it is, and an unknown number means "not said"
  { Config mc; defaults(mc, "s3"); CHECK(mc.model == 0); mc.model = 2; JsonDocument m1; toJson(mc, m1); Config m2; fromJson(m1.as<JsonVariantConst>(), m2); CHECK(m2.model == 2);
    JsonDocument m3; deserializeJson(m3, "{\"model\":9}"); fromJson(m3, m2); CHECK(m2.model == 0);
    JsonDocument m4; deserializeJson(m4, "{}"); Config m5; fromJson(m4, m5); CHECK(m5.model == 0); }
  { Config f; CHECK(f.toyLightClicks == 2 && f.toyResetClicks == 3);           // 2 = next light, 3 = reset
    JsonDocument same; deserializeJson(same, "{\"toyLightClicks\":3,\"toyResetClicks\":3}"); fromJson(same, f);
    CHECK(f.toyResetClicks == 3 && f.toyLightClicks == 0);                       // one job per click count
    JsonDocument sw; deserializeJson(sw, "{\"toyLightClicks\":3,\"toyResetClicks\":2}"); Config g; fromJson(sw, g);
    JsonDocument back; toJson(g, back); Config h; fromJson(back, h); CHECK(h.toyLightClicks == 3 && h.toyResetClicks == 2); }
  CHECK(r.lightCount == 2 && strcmp(r.lights[1], "192.168.1.128") == 0);
  CHECK(r.key[4].press.a == Act::Url && strcmp(r.key[4].press.text, "http://192.168.1.50/relay/0?turn=toggle") == 0);
  CHECK(r.key[5].press.a == Act::Json && strcmp(r.key[5].press.text2, "all") == 0);
  CHECK(r.key[6].press.a == Act::Cycle && r.keyCount == 9);
  CHECK(!pinsChanged(d, r));
  r.key[0].pin = 4; CHECK(pinsChanged(d, r));
  // Partial JSON only changes what's given
  Config p; defaults(p, "esp32");
  JsonDocument pd; deserializeJson(pd, "{\"toyMode\":1}"); fromJson(pd, p);
  CHECK(p.toyMode == 1 && p.keyCount == 9 && p.dial[0].a == 32);
  // Garbage values are safe
  JsonDocument gd; deserializeJson(gd, "{\"toyMode\":99,\"keys\":[{\"pin\":\"x\",\"press\":{\"t\":\"nope\"}}]}");
  Config g; defaults(g, "esp32"); fromJson(gd, g);
  CHECK(g.toyMode == 0 && g.keyCount == 1 && g.key[0].pin == -1 && g.key[0].press.a == Act::None);
  // one key more than the limit gets capped
  std::string many = "{\"keys\":[";
  for (int i = 0; i < MAX_KEYS + 1; i++) { if (i) many += ","; many += "{\"pin\":-1}"; }
  many += "]}";
  JsonDocument md; deserializeJson(md, many); Config m; defaults(m, "esp32"); fromJson(md, m);
  CHECK(m.keyCount == MAX_KEYS);

  // WLED commands
  char b[200]; Target to;
  CHECK(wledBody(makeAction(Act::Preset, 7), b, sizeof b, to) && strcmp(b, "{\"ps\":7}") == 0 && to == Target::Mine);
  CHECK(wledBody(makeAction(Act::Preset, 999), b, sizeof b, to) && strcmp(b, "{\"ps\":250}") == 0);
  CHECK(wledBody(makeAction(Act::AllOff), b, sizeof b, to) && to == Target::Everywhere);
  CHECK(wledBody(makeAction(Act::Color, 1, "#FF8800"), b, sizeof b, to) && strcmp(b, "{\"on\":true,\"seg\":{\"col\":[[255,136,0]]}}") == 0);
  CHECK(!wledBody(makeAction(Act::Color, 1, "orange"), b, sizeof b, to));
  CHECK(wledBody(makeAction(Act::Brightness, 300), b, sizeof b, to) && strcmp(b, "{\"on\":true,\"bri\":255}") == 0);
  CHECK(wledBody(makeAction(Act::EffectNext), b, sizeof b, to) && strcmp(b, "{\"seg\":{\"fx\":\"~\"}}") == 0);
  CHECK(wledBody(makeAction(Act::Json, 1, "", "all", "{\"on\":true}"), b, sizeof b, to) && to == Target::Everywhere);
  CHECK(!wledBody(makeAction(Act::Toy), b, sizeof b, to));
  CHECK(!wledBody(makeAction(Act::Url, 1, "http://x"), b, sizeof b, to));
  CHECK(!wledBody(makeAction(Act::None), b, sizeof b, to));
  // Every action id survives the name lookup
  for (int i = 0; i < ACT_COUNT; i++) CHECK(actFromId(actId(ACTS[i].a)) == ACTS[i].a);
  for (int i = 0; i < (int)Role::Count; i++) CHECK(roleFromId(roleId((Role)i)) == (Role)i);
  // Effect-setting dials: which roles turn a WLED slider, their default step, and the saved step
  CHECK(roleIsSlider(Role::Custom1) && roleIsSlider(Role::Intensity) && !roleIsSlider(Role::Speed));
  CHECK(sliderAutoStep(Role::Custom3) == 2 && sliderAutoStep(Role::Custom1) == 16 && sliderAutoStep(Role::Intensity) == 8);
  {
    Config s; defaults(s, "esp32");
    JsonDocument sd; deserializeJson(sd, "{\"dials\":[{\"role\":\"c1\",\"step\":32},{\"role\":\"ix\",\"step\":900}]}"); fromJson(sd, s);
    CHECK(s.dial[0].role == Role::Custom1 && s.dial[0].step == 32);
    CHECK(s.dial[1].role == Role::Intensity && s.dial[1].step == 64);   // clamped
    JsonDocument back; toJson(s, back); Config s2; fromJson(back, s2);
    CHECK(s2.dial[0].step == 32 && s2.dial[0].role == Role::Custom1);
    JsonDocument old; deserializeJson(old, "{\"dials\":[{\"role\":\"bri\"}]}"); Config s3; defaults(s3, "esp32"); fromJson(old, s3);
    CHECK(s3.dial[0].step == 0);                                           // old settings: auto
  }

  // Preset cycling
  CHECK(cycleNext("3,5,7", 0) == 3);
  CHECK(cycleNext("3,5,7", 3) == 5);
  CHECK(cycleNext("3, 5 ,7", 7) == 3);
  CHECK(cycleNext("", 1) == -1);
  CHECK(cycleNext("0,999", 1) == -1);

  // Wander mode moves on its own, stays on the strip
  toy::Toy w; w.begin(300); w.setMode(toy::Mode::Wander); w.setSeed(42);
  float start = w.pos, minP = 1e9, maxP = -1e9;
  for (int i = 0; i < 50 * 20; i++) { w.step(0.02f); if (w.pos < minP) minP = w.pos; if (w.pos > maxP) maxP = w.pos; }
  CHECK(maxP - minP > 30);                 // it really wandered
  CHECK(minP >= 0 && maxP <= 299);
  CHECK(w.moving());
  (void)start;

  // Toy target: light 1 -> 2 -> all same -> all as one strip -> light 1
  CHECK(nextTarget(0, 2) == 1); CHECK(nextTarget(1, 2) == TARGET_ALL_SAME);
  CHECK(nextTarget(TARGET_ALL_SAME, 2) == TARGET_ALL_CHAIN); CHECK(nextTarget(TARGET_ALL_CHAIN, 2) == 0);
  CHECK(nextTarget(0, 1) == 0); CHECK(nextTarget(TARGET_ALL_SAME, 1) == 0);         // one light: nothing to switch
  CHECK(nextTarget(2, 4) == 3 && nextTarget(3, 4) == TARGET_ALL_SAME);
  CHECK(validTarget(3, 2) == 0); CHECK(validTarget(-1, 1) == 0); CHECK(validTarget(-2, 3) == -2); CHECK(validTarget(-7, 3) == 0);
  CHECK(nextTarget(5, 2) == 1);                                                    // stale target (light removed) restarts sensibly
  { Config t; defaults(t, "esp32"); t.toyTarget = -2; JsonDocument td; toJson(t, td);
    Config u; defaults(u, "esp32"); fromJson(td, u); CHECK(u.toyTarget == -2);
    JsonDocument bd; deserializeJson(bd, "{\"toyTarget\":9}"); fromJson(bd, u); CHECK(u.toyTarget == 0); }
  CHECK(actFromId("toylight") == Act::ToyLight);
  CHECK(actFromId("music") == Act::Music && strcmp(actId(Act::Music), "music") == 0 && (int)Act::Music == (int)Act::Note + 1);
  CHECK(actFromId("aim") == Act::Aim && actFromId("aimlight") == Act::AimLight && (int)Act::Aim == (int)Act::Mirror + 1 && (int)Act::AimLight == (int)Act::Aim + 1);
  CHECK(actFromId("mirror") == Act::Mirror && strcmp(actId(Act::Mirror), "mirror") == 0 && (int)Act::Mirror == (int)Act::Music + 1);   // added at the end: saved numbers stay put
  // Sleep timer
  char sb[80];
  sleepBody(sb, sizeof sb, 45, true);  CHECK(strcmp(sb, "{\"nl\":{\"on\":true,\"dur\":45,\"mode\":1,\"tbri\":0}}") == 0);
  sleepBody(sb, sizeof sb, 999, true); CHECK(strstr(sb, "\"dur\":255") != nullptr);
  sleepBody(sb, sizeof sb, 0, true);   CHECK(strstr(sb, "\"dur\":1,") != nullptr);
  sleepBody(sb, sizeof sb, 45, false); CHECK(strcmp(sb, "{\"nl\":{\"on\":false}}") == 0);
  { Target tt; CHECK(!wledBody(makeAction(Act::Sleep, 45), sb, sizeof sb, tt)); }   // handled by the firmware (toggle)

  // per-light toy part and corners, saved by the light's address
  { Config a; copyStr(a.lights[0], 40, "192.168.1.148"); copyStr(a.lights[1], 40, "192.168.1.128"); a.lightCount = 2;
    a.toyFrom[0] = 10; a.toyTo[0] = 199; copyStr(a.walls[0], 48, "60, 120"); a.barRepeat = true;
    JsonDocument d; toJson(a, d);
    Config b; fromJson(d.as<JsonVariantConst>(), b);
    CHECK(b.toyFrom[0] == 10 && b.toyTo[0] == 199 && strcmp(b.walls[0], "60, 120") == 0 && b.barRepeat);
    CHECK(b.toyFrom[1] == 0 && b.toyTo[1] == -1 && b.walls[1][0] == 0);
    // the list reordered: the settings follow the address
    JsonDocument e; e["lights"].add("192.168.1.128"); e["lights"].add("192.168.1.148"); e["strips"] = d["strips"];
    Config c2; fromJson(e.as<JsonVariantConst>(), c2);
    CHECK(c2.toyFrom[1] == 10 && strcmp(c2.walls[1], "60, 120") == 0 && c2.toyFrom[0] == 0);
    // nonsense is cleaned up: a "to" before "from" means the end; huge numbers capped
    JsonDocument g; g["lights"].add("1.2.3.4"); g["strips"]["1.2.3.4"]["from"] = 50; g["strips"]["1.2.3.4"]["to"] = 20; g["strips"]["1.2.3.4"]["walls"] = "x";
    Config h; fromJson(g.as<JsonVariantConst>(), h); CHECK(h.toyFrom[0] == 50 && h.toyTo[0] == -1);
    int w[12]; CHECK(parseWalls("120, 240;300 abc 9999999", w, 12) == 4 && w[0] == 120 && w[1] == 240 && w[2] == 300 && w[3] == 100000);
    CHECK(parseWalls("", w, 12) == 0 && parseWalls("1,2,3", w, 2) == 2); }

  // USB keyboard: shortcuts, typed text and media keys by name
  { KeyCombo k;
    CHECK(parseKeys("ctrl+shift+m", k) && k.mods == (MOD_CTRL | MOD_SHIFT) && k.count == 1 && k.keys[0] == 0x10);
    CHECK(parseKeys(" Ctrl + Alt + Delete ", k) && k.mods == (MOD_CTRL | MOD_ALT) && k.keys[0] == 0x4C);
    CHECK(parseKeys("win", k) && k.mods == MOD_GUI && k.count == 0);            // a holder key by itself (Start menu)
    CHECK(parseKeys("f13", k) && k.mods == 0 && k.keys[0] == 0x68);
    CHECK(parseKeys("F5", k) && k.keys[0] == 0x3E);
    CHECK(parseKeys("ctrl++", k) && k.mods == MOD_CTRL && k.keys[0] == 0x2E);   // the plus key itself (zoom in)
    CHECK(parseKeys("ctrl+k+c", k) && k.count == 2 && k.keys[0] == 0x0E && k.keys[1] == 0x06);
    CHECK(parseKeys("cmd+space", k) && k.mods == MOD_GUI && k.keys[0] == 0x2C);
    CHECK(!parseKeys("", k) && !parseKeys("ctrl+", k) && !parseKeys("ctrl+banana", k) && !parseKeys("+a", k) && !parseKeys("f25", k));
    CHECK(!parseKeys("a+b+c+d+e+f+g", k));                                      // a keyboard holds six keys at most
    uint8_t u; bool sh;
    CHECK(asciiKey('a', u, sh) && u == 0x04 && !sh);
    CHECK(asciiKey('Z', u, sh) && u == 0x1D && sh);
    CHECK(asciiKey('0', u, sh) && u == 0x27 && !sh);
    CHECK(asciiKey('!', u, sh) && u == 0x1E && sh);
    CHECK(asciiKey('?', u, sh) && u == 0x38 && sh);
    CHECK(asciiKey('\\', u, sh) && u == 0x31 && !sh);
    CHECK(asciiKey('|', u, sh) && u == 0x31 && sh);
    CHECK(asciiKey('\n', u, sh) && u == 0x28 && !sh);
    CHECK(!asciiKey((char)0xE9, u, sh) && !asciiKey(1, u, sh));
    for (int c = 0x20; c < 0x7F; c++) CHECK(asciiKey((char)c, u, sh));           // everything on a US keyboard types
    CHECK(mediaUsage("volup") == 0xE9 && mediaUsage("mute") == 0xE2 && mediaUsage("play") == 0xCD && mediaUsage("nope") == 0);
    CHECK(actFromId("keys") == Act::Keys && actFromId("type") == Act::Type && actFromId("media") == Act::Media);
    CHECK(roleFromId("vol") == Role::Volume && strcmp(roleId(Role::Volume), "vol") == 0);
    CHECK(sizeof(ROLE_IDS) / sizeof(ROLE_IDS[0]) == (size_t)Role::Count);
    // Save refuses a shortcut or media key it doesn't know, and says which control
    Config c; defaults(c, "s3");
    c.key[0].press = makeAction(Act::Keys, 1, "ctrl+shift+m"); CHECK(validate(c, board("s3"), err, sizeof err));
    c.key[0].press = makeAction(Act::Keys, 1, "ctrl+banana");  CHECK(!validate(c, board("s3"), err, sizeof err) && strstr(err, "banana"));
    c.key[0].press = makeAction(Act::Media, 1, "volup");       CHECK(validate(c, board("s3"), err, sizeof err));
    c.key[0].press = makeAction(Act::Media, 1, "");            CHECK(!validate(c, board("s3"), err, sizeof err));
    c.key[0].press = makeAction(Act::Type, 1, "", "", "Hello, World!"); CHECK(validate(c, board("s3"), err, sizeof err));
    // and they survive a save and load
    JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r);
    CHECK(r.key[0].press.a == Act::Type && strcmp(r.key[0].press.body, "Hello, World!") == 0); }

  // battery pads: "sleep when idle" minutes are kept, and odd values are pulled into range
  { Config c; defaults(c, "s3"); CHECK(c.sleepMin == 0);
    c.sleepMin = 15; JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r); CHECK(r.sleepMin == 15);
    JsonDocument g; g["sleepMin"] = 999; Config h; fromJson(g.as<JsonVariantConst>(), h); CHECK(h.sleepMin == 240);
    JsonDocument n; n["sleepMin"] = -5; Config m; fromJson(n.as<JsonVariantConst>(), m); CHECK(m.sleepMin == 0); }

  // battery level: the curve, what a reading means, and which pins may measure
  { CHECK(batPercent(4200) == 100 && batPercent(4400) == 100 && batPercent(3300) == 0 && batPercent(2500) == 0);
    CHECK(batPercent(3700) == 40 && batPercent(3900) > 55 && batPercent(3900) < 80);
    for (int mv = 3000; mv < 4300; mv += 10) CHECK(batPercent(mv + 10) >= batPercent(mv));       // never goes down as the voltage rises
    BatState u = batRead(2500, 0); CHECK(u.usb && u.pct == -1);                                   // 5 V on the line: USB power
    BatState b = batRead(1800, 0); CHECK(!b.usb && b.mv == 3900 && b.pct > 55);                   // 3.6 V on the line = a 3.9 V cell behind the diode
    BatState d = batRead(1950, 1); CHECK(!d.usb && d.mv == 3900);                                 // measuring the cell itself
    CHECK(batPinOk(board("s3"), 1) && batPinOk(board("s3"), 10) && !batPinOk(board("s3"), 11) && !batPinOk(board("s3"), 0));
    CHECK(batPinOk(board("c3"), 0) && batPinOk(board("c3"), 4) && !batPinOk(board("c3"), 5));
    CHECK(batPinOk(board("esp32"), 34) && !batPinOk(board("esp32"), 25));
    Config c; defaults(c, "s3"); CHECK(c.batPin == -1);
    c.batPin = 3;  CHECK(validate(c, board("s3"), err, sizeof err));
    c.batPin = 12; CHECK(!validate(c, board("s3"), err, sizeof err) && strstr(err, "Battery"));
    c.batPin = c.key[0].pin >= 1 && c.key[0].pin <= 10 ? c.key[0].pin : 3;
    if (c.batPin == c.key[0].pin) CHECK(!validate(c, board("s3"), err, sizeof err) && strstr(err, "already used"));
    c.batPin = 3; c.batMode = 1; JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r); CHECK(r.batPin == 3 && r.batMode == 1); }

  // web addresses: a list of them for one key, and the "other lights" that go with the all-lights keys
  { std::vector<std::string> got;
    auto keep = [&](const char* b, size_t n) { got.push_back(std::string(b, n)); };
    CHECK(eachUrl("http://192.168.1.106/relay/0?turn=off\nhttp://192.168.1.107/rpc/Switch.Set?id=0&on=false\r\n  https://x.test/a ", keep) == 3);
    CHECK(got.size() == 3 && got[0] == "http://192.168.1.106/relay/0?turn=off" && got[1] == "http://192.168.1.107/rpc/Switch.Set?id=0&on=false" && got[2] == "https://x.test/a");
    got.clear(); CHECK(eachUrl("", keep) == 0 && eachUrl(nullptr, keep) == 0 && eachUrl("{\"on\":true}", keep) == 0 && got.empty());
    char bad[40];
    CHECK(urlsOk("http://a.test/x\nhttp://b.test/y", bad, sizeof bad) && urlsOk("", bad, sizeof bad));
    CHECK(!urlsOk("http://a.test/x\nlamp", bad, sizeof bad) && strcmp(bad, "lamp") == 0);   // (192.168.1.5/relay is a short address now)
    Config c; defaults(c, "esp32"); CHECK(!c.otherWithAll && !c.otherOff[0]);              // off unless switched on
    c.key[0].press = makeAction(Act::Url, 1, "http://192.168.1.106/rpc/Switch.Toggle?id=0\nhttp://192.168.1.107/rpc/Switch.Toggle?id=0", "GET", "http://192.168.1.108/rpc/Switch.Toggle?id=0");
    CHECK(validate(c, board("esp32"), err, sizeof err));
    c.key[0].press = makeAction(Act::Url, 1, "http://192.168.1.106/x\nlamp", "GET");
    CHECK(!validate(c, board("esp32"), err, sizeof err) && strstr(err, "lamp"));
    c.key[0].press = makeAction(Act::Url, 1, "http://192.168.1.106/x", "POST", "{\"on\":true}");   // a POST body isn't a list
    CHECK(validate(c, board("esp32"), err, sizeof err));
    c.key[0].press = makeAction(Act::Url, 1, "", "GET");
    CHECK(!validate(c, board("esp32"), err, sizeof err));
    c.key[0].press = makeAction(Act::None);
    c.otherWithAll = true; copyStr(c.otherOff, sizeof c.otherOff, "http://192.168.1.106/relay/0?turn=off"); copyStr(c.otherOn, sizeof c.otherOn, "http://192.168.1.106/relay/0?turn=on");
    CHECK(validate(c, board("esp32"), err, sizeof err));
    JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r);
    CHECK(r.otherWithAll && strcmp(r.otherOff, c.otherOff) == 0 && strcmp(r.otherOn, c.otherOn) == 0);
    copyStr(c.otherOn, sizeof c.otherOn, "turn it on");
    CHECK(!validate(c, board("esp32"), err, sizeof err) && strstr(err, "Other lights")); }

  // BTL Music on/off: its saved name works both ways, it isn't a keyboard action, and every action has a name
  { CHECK(actFromId("btlmusic") == Act::BtlMusic && strcmp(actId(Act::BtlMusic), "btlmusic") == 0 && !actIsKeyboard(Act::BtlMusic));
    for (int i = 1; i < (int)Act::Count; i++) CHECK(actFromId(actId((Act)i)) == (Act)i);
    Config c; defaults(c, "esp32"); c.key[0].press = makeAction(Act::BtlMusic, 20);
    JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r);
    CHECK(r.key[0].press.a == Act::BtlMusic && r.key[0].press.n == 20); }

  // extra click actions: kept under their key, at most MAX_CLICKS in all, only 2-5 presses, one per count per key
  { Config c; defaults(c, "esp32"); CHECK(c.clickCount == 0 && maxClicksFor(c, 0) == 1 && !clicksFor(c, 0, 2));
    // an older settings file has no "clicks": nothing changes
    { JsonDocument j; toJson(c, j); CHECK(j["keys"][0]["clicks"].isNull()); Config r; fromJson(j.as<JsonVariantConst>(), r); CHECK(r.clickCount == 0); }
    JsonDocument j; toJson(c, j);
    JsonArray x = j["keys"][2]["clicks"].to<JsonArray>();
    { JsonObject o = x.add<JsonObject>(); o["c"] = 3; o["do"]["t"] = "all"; }
    { JsonObject o = x.add<JsonObject>(); o["c"] = 2; o["do"]["t"] = "preset"; o["do"]["n"] = 7; }
    { JsonObject o = x.add<JsonObject>(); o["c"] = 2; o["do"]["t"] = "preset"; o["do"]["n"] = 8; }   // a second 2-press: ignored
    { JsonObject o = x.add<JsonObject>(); o["c"] = 6; o["do"]["t"] = "preset"; }                     // 6 presses: not allowed
    { JsonObject o = x.add<JsonObject>(); o["c"] = 1; o["do"]["t"] = "preset"; }                     // 1 is the normal press
    { JsonObject o = x.add<JsonObject>(); o["c"] = 4; o["do"]["t"] = "none"; }                       // empty: dropped
    Config r; fromJson(j.as<JsonVariantConst>(), r);
    CHECK(r.clickCount == 2 && maxClicksFor(r, 2) == 3 && maxClicksFor(r, 0) == 1);
    CHECK(clicksFor(r, 2, 2) && clicksFor(r, 2, 2)->act.a == Act::Preset && clicksFor(r, 2, 2)->act.n == 7);
    CHECK(clicksFor(r, 2, 3) && clicksFor(r, 2, 3)->act.a == Act::AllToggle && !clicksFor(r, 2, 4));
    // they survive a save and load, still on key 3
    JsonDocument j2; toJson(r, j2); Config r2; fromJson(j2.as<JsonVariantConst>(), r2);
    CHECK(r2.clickCount == 2 && clicksFor(r2, 2, 3) && !clicksFor(r2, 0, 3) && j2["keys"][2]["clicks"].size() == 2);
    // the page deletes key 1: the extra clicks move with their key (now key 2), not left on the old number
    JsonArray ks = j2["keys"].as<JsonArray>(); ks.remove(0); Config r3; fromJson(j2.as<JsonVariantConst>(), r3);
    CHECK(r3.keyCount == 8 && clicksFor(r3, 1, 3) && !clicksFor(r3, 2, 3));
    // never more than MAX_CLICKS, however many the file asks for (4 per key x 9 keys = 36)
    JsonDocument big; toJson(c, big);
    for (JsonObject k : big["keys"].as<JsonArray>()) { JsonArray a = k["clicks"].to<JsonArray>();
      for (int n = 2; n <= 5; n++) { JsonObject o = a.add<JsonObject>(); o["c"] = n; o["do"]["t"] = "all"; } }
    Config rb; fromJson(big.as<JsonVariantConst>(), rb); CHECK(rb.clickCount == MAX_CLICKS);
    // a "keys" list without any clicks clears the old ones; settings without "keys" keep them
    { JsonDocument none; none["led"] = 2; Config keep = r; fromJson(none.as<JsonVariantConst>(), keep); CHECK(keep.clickCount == 2); }
    { JsonDocument k0; toJson(c, k0); Config cl = r; fromJson(k0.as<JsonVariantConst>(), cl); CHECK(cl.clickCount == 0); }
    // a keyboard shortcut on an extra click is checked on Save like any other
    Config s; defaults(s, "s3"); s.clickCount = 1; s.clicks[0].key = 0; s.clicks[0].n = 2;
    s.clicks[0].act = makeAction(Act::Keys, 1, "ctrl+shift+m"); CHECK(validate(s, board("s3"), err, sizeof err));
    s.clicks[0].act = makeAction(Act::Keys, 1, "ctrl+banana");  CHECK(!validate(s, board("s3"), err, sizeof err) && strstr(err, "2 clicks")); }

  // short web addresses (no http://): accepted in lists, so more fit in one action
  { std::vector<std::string> got; auto keep = [&](const char* b, size_t n) { got.push_back(std::string(b, n)); };
    CHECK(eachUrl("192.168.1.104/relay/0?turn=off\nhttp://a.test/x\nhomeassistant.local:8123/api/webhook/abc\nlamp\nnoslash.test", keep) == 3);
    CHECK(got[0] == "192.168.1.104/relay/0?turn=off" && got[2] == "homeassistant.local:8123/api/webhook/abc");
    CHECK(isUrlWord("192.168.1.104/relay/0?turn=off", 30) && !isUrlWord("lamp/x", 6) && !isUrlWord("/relay/0", 8) && !isUrlWord("192.168.1.104", 13));
    CHECK(hasScheme("http://x.test/a", 15) && !hasScheme("192.168.1.104/relay/0", 21));
    char bad[40];
    CHECK(urlsOk("192.168.1.104/relay/0?turn=off http://192.168.1.106/relay/0?turn=off", bad, sizeof bad));
    CHECK(!urlsOk("192.168.1.104/relay/0?turn=off lamp", bad, sizeof bad) && strcmp(bad, "lamp") == 0);
    Config c; defaults(c, "esp32");
    c.key[0].press = makeAction(Act::Url, 1, "192.168.1.104/relay/0?turn=off\n192.168.1.106/relay/0?turn=off", "GET", "192.168.1.186/relay/0?turn=off");
    CHECK(validate(c, board("esp32"), err, sizeof err)); }

  // "and also": extra actions after a key's press or hold, from the same list as extra clicks
  { Config c; defaults(c, "esp32"); JsonDocument j; toJson(c, j);
    JsonArray al = j["keys"][0]["also"].to<JsonArray>();
    { JsonObject o = al.add<JsonObject>(); o["do"]["t"] = "url"; o["do"]["s"] = "http://192.168.1.104/rpc/Switch.Set?id=0&on=true"; o["do"]["s2"] = "GET"; }
    { JsonObject o = al.add<JsonObject>(); o["do"]["t"] = "url"; o["do"]["s"] = "http://192.168.1.105/rpc/Switch.Set?id=0&on=true"; o["do"]["s2"] = "GET"; }
    { JsonObject o = al.add<JsonObject>(); o["h"] = true; o["do"]["t"] = "alloff"; }
    { JsonObject o = al.add<JsonObject>(); o["do"]["t"] = "none"; }                               // empty: dropped
    JsonArray cl = j["keys"][0]["clicks"].to<JsonArray>(); { JsonObject o = cl.add<JsonObject>(); o["c"] = 2; o["do"]["t"] = "fxnext"; }
    Config r; fromJson(j.as<JsonVariantConst>(), r);
    int press = 0, hold = 0; for (int i = 0; i < r.clickCount; i++) { if (r.clicks[i].key == 0 && r.clicks[i].n == 1) press++; if (r.clicks[i].key == 0 && r.clicks[i].n == 0) hold++; }
    CHECK(r.clickCount == 4 && press == 2 && hold == 1);
    CHECK(maxClicksFor(r, 0) == 2 && clicksFor(r, 0, 2));                   // "and also" doesn't make the key wait longer
    { Config o; defaults(o, "esp32"); fromJson(j.as<JsonVariantConst>(), o); Config n2; defaults(n2, "esp32"); CHECK(maxClicksFor(n2, 0) == 1); }
    CHECK(validate(r, board("esp32"), err, sizeof err));
    JsonDocument j2; toJson(r, j2);                                           // saved back under the key, in order
    CHECK(j2["keys"][0]["also"].size() == 3 && j2["keys"][0]["clicks"].size() == 1 && (j2["keys"][0]["also"][2]["h"] | false));
    CHECK(strcmp(j2["keys"][0]["also"][1]["do"]["s"] | "", "http://192.168.1.105/rpc/Switch.Set?id=0&on=true") == 0);
    // a bad address in an "and also" is named on Save
    { int a = 0; while (r.clicks[a].n != 1) a++; r.clicks[a].act = makeAction(Act::Url, 1, "lamp", "GET"); }
    CHECK(!validate(r, board("esp32"), err, sizeof err) && strstr(err, "and also"));
    // the shared list never goes past MAX_CLICKS
    JsonDocument big; toJson(c, big); JsonArray b = big["keys"][1]["also"].to<JsonArray>();
    for (int n = 0; n < 40; n++) { JsonObject o = b.add<JsonObject>(); o["do"]["t"] = "allon"; }
    Config rb; fromJson(big.as<JsonVariantConst>(), rb); CHECK(rb.clickCount == MAX_CLICKS); }

  // deeper colours: on unless switched off, and older settings files (no "deep") keep it on
  { Config c; defaults(c, "esp32"); CHECK(c.deep);
    c.deep = false; JsonDocument j; toJson(c, j); Config r; fromJson(j.as<JsonVariantConst>(), r); CHECK(!r.deep);
    JsonDocument old; old["led"] = 2; Config o; defaults(o, "esp32"); fromJson(old.as<JsonVariantConst>(), o); CHECK(o.deep); }

  // https:// addresses: refused when saving (the pad can't call them), but settings that already have one still load
  { Config c; defaults(c, "esp32");
    CHECK(noHttps(c, err, sizeof err));
    c.key[2].press = makeAction(Act::Url, 1, "192.168.1.104/relay/0?turn=off\nHTTPS://example.test/hook", "GET", "");
    strcpy(c.key[2].name, "Porch");
    CHECK(!noHttps(c, err, sizeof err) && strstr(err, "Porch") && strstr(err, "https://") && strlen(err) < 96);
    CHECK(validate(c, board("esp32"), err, sizeof err));                       // still loads
    c.key[2].press = makeAction(Act::Url, 1, "http://example.test/?next=https://x", "GET", "");   // only where an address starts
    CHECK(noHttps(c, err, sizeof err));
    c.key[2].press = makeAction(Act::Url, 1, "http://example.test/a", "GET", "");
    CHECK(noHttps(c, err, sizeof err));
    strcpy(c.otherOn, "https://x.test/on");
    CHECK(!noHttps(c, err, sizeof err) && strstr(err, "Other lights")); }

  printf(fails ? "%d FAILED\n" : "all config tests passed\n", fails);
  return fails != 0;
}
