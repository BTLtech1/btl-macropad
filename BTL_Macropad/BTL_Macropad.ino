/*
  BTL Macropad — dials + keys for WLED, set up from your phone
  Boards: ESP32 DevKit (30/38-pin) or ESP32-C3 SuperMini.  MIT license.

  Everything is configured on the pad's own web page: http://btl-macropad-xxxx.local
    - what each key does on press and hold (presets, all lights on/off, colors, effects,
      the light toy, any web address such as a Shelly switch, custom WLED commands)
    - what each dial does when turned / pushed / held, and its direction
    - which pins everything is wired to (with a live wiring checker)
    - Wi-Fi updates, factory reset

  Wi-Fi setup: the web installer asks for Wi-Fi over USB right after installing (Improv).
  Or join the pad's own network "BTL-Macropad-xxxx" from a phone. Hold Dial 1 while plugging
  in to get that network back. Hold both dials for 10 s to erase everything.

  Default layout (ESP32 DevKit), matching the BTL wiring diagram:
    Dial 1  brightness       push = all WLED lights on/off, hold = pause/resume all motion
    Dial 2  light toy        push = next toy mode, hold = stop toy
    Keys 1-9                 press = preset 1-9; no hold action (set one on the settings page)
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <mdns.h>
#include <Update.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "mbedtls/base64.h"
#include "driver/gpio.h"
#include "smaller.h"         // keeps unused library parts out of the firmware
#include "panel_logic.h"
#include "toy_logic.h"
#include "music_link.h"
#include "config.h"
#include "improv.h"
#include "ws_proto.h"
#include "setup_portal.h"
#include "web_page_gz.h"   // the settings page (web_page.h), packed by tools/pack_page.py
#include "btlvm.h"         // the BTL board pattern player (copied from btl-patterns/board)
#if CONFIG_IDF_TARGET_ESP32
#define STARTERS_FEW          // the classic ESP32 has little room left: the four small ones
#endif
#include "starters.h"      // the patterns a brand new pad starts with (made by btl-patterns/tools/make-starters.mjs)
#include "updater.h"
#include "shelly_find.h"     // Find Shelly devices (settings page)
static_assert(cfg::TOY_MODES == (int)toy::Mode::Count, "config.h TOY_MODES must match toy::Mode::Count");

#define FW_NAME    "BTL Macropad"
#define FW_VERSION "1.52.0"
#if CONFIG_IDF_TARGET_ESP32C3
  #define BOARD_ID  "c3"
  #define CHIP_NAME "ESP32-C3"
#elif CONFIG_IDF_TARGET_ESP32S3
  #define BOARD_ID  "s3"
  #define CHIP_NAME "ESP32-S3"
#else
  #define BOARD_ID  "esp32"
  #define CHIP_NAME "ESP32"
#endif

// ---------- USB keyboard ----------
// An ESP32-S3 built with "USB-OTG (TinyUSB)" shows up on the computer as a keyboard as well as a serial port.
// The classic ESP32 and the C3 have no USB of their own that can do this, so there the keyboard actions blink "can't".
#if CONFIG_IDF_TARGET_ESP32S3 && !ARDUINO_USB_MODE
  #define HAS_KB 1
  #include "USB.h"
  #include "USBHIDKeyboard.h"
  #include "USBHIDConsumerControl.h"
  USBHID usbHid;
  USBHIDKeyboard usbKb;
  USBHIDConsumerControl usbCc;
  static struct UsbName { UsbName() { USB.productName("BTL Macropad"); USB.manufacturerName("BTL"); } } usbName;
#else
  #define HAS_KB 0
#endif
// ---------- Sleep (battery pads) ----------
// Every board can doze with Wi-Fi off and wake on any key or dial.
#define HAS_SLEEP 1
#include "driver/gpio.h"
#include "esp_sleep.h"
#if HAS_KB
  extern "C" bool tud_mounted(void);       // true while a computer is using the pad as a keyboard
#endif
int batPinMv = -1;                         // battery pin: latest reading in millivolts at the pin (-1 = none yet)
uint32_t lastWebMs = 0;                    // last request from the settings page (it counts as being in use)

// One thing to send: a set of keys held together, or a media key. Up here, above the first function, because
// Arduino writes its list of functions before that point and kbPut() is in it.
struct KbEv { uint8_t media, mods; uint8_t keys[6]; };   // media: keys[0..1] = the consumer number (0 = let go)

// ---------- Web addresses, called in the background (the functions are with the actions, below) ----------
struct UrlJob { char url[160]; };
QueueHandle_t urlQ = nullptr;
volatile uint16_t urlFails = 0;

// ---------- Tuning ----------
const int      BRI_STEP         = 8;       // brightness per click (0-255)
const int      BRI_FINE_BELOW   = 32;      // under this the dial moves in small steps, so the dim end is easy to set
const int      SPEED_STEP       = 8;       // effect speed per click
const uint16_t WLED_UDP_PORT    = 21324;   // WLED realtime port
const uint8_t  RT_TIMEOUT_S     = 1;       // WLED goes back to normal this long after the toy stops
const uint32_t TOY_IDLE_MS      = 8000;    // toy ends this long after the last turn (once still)
const uint32_t KEY_HOLD_MS      = 1500;
const uint32_t DIAL_HOLD_MS     = 1200;
const uint32_t PRESS_GUARD_MS   = 350;     // dial presses this soon after turning are ignored
const uint32_t DOUBLE_CLICK_MS  = 350;     // two pushes this close = double-click
const uint32_t MULTI_CLICK_MS   = 450;     // toy dial reset: pushes at most this far apart count together
const uint32_t RESET_HOLD_MS    = 10000;   // both dials held = factory reset
const uint32_t SETUP_TIMEOUT_MS = 180000;  // phone setup network waits 3 min, then retries Wi-Fi
const uint32_t REDISCOVER_MS    = 600000;  // look for new WLED lights every 10 min (idle only)
const uint32_t ECHO_IGNORE_MS   = 1500;    // ignore WLED's state echoes this long after a local change
const int      MAX_LEDS         = 1200;

// The settings (~9 KB) must never be copied onto the 8 KB loop stack; give the loop extra room anyway.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

// ---------- State ----------
cfg::Config conf;
cfg::Config confScratch;                       // working copy for the settings page (kept off the stack)
Updater upd;                                   // Wi-Fi updates from GitHub
TaskHandle_t updTask = nullptr;
volatile uint8_t updJob = 0;                   // 1 = check, 2 = download and install
uint32_t nextUpdCheckMs = 60000;               // first look a minute after start, then daily
const cfg::Board& BOARD = cfg::board(BOARD_ID);
String devId, hostName, apName, devName;
// ESP32's WebServer serves one connection at a time, and waits up to 5 s for a connection that hasn't sent
// its request yet. Browsers open spare connections they may never use, so with the page polling, the pad
// simulator turning dials and a second tab open, requests could queue for 10-30 s (seen: a 28 s wait).
// If another connection is waiting and the current one has sent nothing for 150 ms, drop the idle one.
class PadServer : public WebServer {
 public:
  using WebServer::WebServer;
  void handle() {
    if (_currentStatus == HC_WAIT_READ && !_currentClient.available() && millis() - _statusChange > 150 && _server.hasClient()) {
      _currentClient.stop(); _currentStatus = HC_NONE; idleDrops++;
    }
    handleClient();
  }
  uint32_t idleDrops = 0;
};
PadServer server(80);
WiFiClient wifiClient;
WiFiUDP udp;
WiFiUDP musicUdp;                               // listens for the BTL Music app (pc-app/), see music_link.h
music::Link musicLink;
uint8_t musicBpm = 0;                            // the tempo the app is following (0 = no steady beat)
uint32_t musicSeenMs = 0;                        // when the app was last heard (0 = never)
panel::LightState st;
int aim = -1;                                  // which light the keys and dials act on: -1 = all my lights, else its index

// Encoders
portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;
struct Enc {
  int8_t a = -1, b = -1;
  panel::DetentCounter dc;
  volatile int16_t clicks = 0;
  volatile uint32_t lastEdgeMs = 0;            // for spotting half-step dials (see checkDialType)
  volatile uint32_t edges = 0, counted = 0, garbled = 0;   // diagnostics: signal changes, clicks, impossible jumps
  uint32_t restSeen = 0; uint8_t zeroRests = 0, openRests = 0;
  // A member, not a free function: newer arduino-cli puts auto prototypes
  // above this struct, which breaks free functions that take an Enc.
  int16_t take() {
    portENTER_CRITICAL(&encMux);
    int16_t c = clicks; clicks = 0;
    portEXIT_CRITICAL(&encMux);
    return c;
  }
};
Enc enc[2];
void IRAM_ATTR encISR(void* arg) {
  Enc* e = (Enc*)arg;
  uint8_t s = (gpio_get_level((gpio_num_t)e->a) << 1) | gpio_get_level((gpio_num_t)e->b);
  portENTER_CRITICAL_ISR(&encMux);
  e->lastEdgeMs = (uint32_t)(esp_timer_get_time() / 1000);
  e->edges++;
  if (s != e->dc.state && panel::quadStep(e->dc.state, s) == 0) e->garbled++;
  int8_t k = e->dc.feed(s);
  if (k) { e->clicks += k; e->counted++; }
  portEXIT_CRITICAL_ISR(&encMux);
}

panel::Button dialBtn[2], keyBtn[cfg::MAX_KEYS];
uint32_t lastTurnMs[2] = {0, 0};
int cycleState[2 + cfg::MAX_KEYS][2];          // last preset used by each Cycle action
int clickCycle[cfg::MAX_CLICKS];               // the same for each extra click action (by its place in conf.clicks)
panel::Clicker keyClicks[cfg::MAX_KEYS];        // quick presses counted on keys that have extra click actions
int pendingSteps[2] = {0, 0};                   // effect/palette dial steps waiting to send
int sliderSteps[2] = {0, 0};                    // effect-setting dial clicks (intensity, custom 1-3) waiting to send
bool briDirty = false, speedDirty = false;
uint32_t lastInputMs = 0, lastSendMs = 0, lastRefreshMs = 0, lastDiscoverMs = 0;
uint32_t bothHeldSince = 0, wifiLostSince = 0, lastReconnectMs = 0;

// Toy
// The toys (12 KB) live in the heap: the fixed memory for globals (DRAM) is nearly full, and every new toy
// adds a little to it. Made once at start, before setup(), and never freed.
toy::Toy& game = *new toy::Toy();
bool toyActive = false;
bool paused = false;                           // Pause action: toy and WLED effects frozen
bool dualOff = false;                          // double-clicked: the other dial is back on its normal job
uint32_t pendingPushMs[2] = {0, 0};            // a single push waiting to see if it becomes a double-click
int16_t webClicks[2] = {0, 0};                 // turns sent from the settings page (mouse wheel / touch)
uint8_t toyClicks = 0; uint32_t toyClickMs = 0; // quick pushes of the toy dial (next light / reset)
toy::Mode burstMode = toy::Mode::Ball; int burstTarget = 0;   // how things were before the first of those pushes
int toyTarget = 0;                              // 0-3 = that light, -1 = all (same picture), -2 = all as one strip
int lightLeds[cfg::MAX_LIGHTS] = {300, 300, 300, 300};
int savedPl[cfg::MAX_LIGHTS] = {-1, -1, -1, -1}; // playlists paused while the toy plays, per light
bool inToy[cfg::MAX_LIGHTS] = {false, false, false, false};
panel::FxLook prevLook[cfg::MAX_LIGHTS];         // each light's effect and settings before it played its own copy of a pattern
bool storedLocal[cfg::MAX_LIGHTS] = {false, false, false, false};   // playing its own copy of the stored pattern
uint8_t scaled[MAX_LEDS * 3];
uint32_t sleepUntilMs = 0;                       // sleep timer running (0 = off)
uint32_t lastFrameUs = 0, lastToyInput = 0;
uint32_t framesSent = 0, lastFrameMs = 0, toyInputs = 0;     // diagnostics
uint32_t loopStartUs = 0, loopMaxUs = 0, loopMaxPrevUs = 0, loopWindowMs = 0;
uint8_t frame[MAX_LEDS * 3];
uint8_t packet[toy::DNRGB_PACKET];
int ledCount = 300;

// WLED lights found on the network
const int MAX_FOUND = 12;
String found[MAX_FOUND];
int foundCount = 0;
// Names and LED counts the lights report (the name set in the WLED app), for the settings page
struct LightInfo { String ip, name; int leds; };
const int MAX_KNOWN = 16;
LightInfo known[MAX_KNOWN];
int knownCount = 0;

// Wiring checker
struct PinWatch { int8_t g; uint8_t v; uint32_t changes; };
PinWatch watch[24];
int watchCount = 0;

// ---------- Wi-Fi power ----------
// ESP32-C3 SuperMini boards have a weak chip antenna: at full power many won't connect (or run hot).
// 8.5 dBm is plenty for a room and fixes it. Call after every WiFi.begin / softAP.
// On other boards the Wi-Fi power setting chooses: full, a fixed lower level, or automatic.
#if CONFIG_IDF_TARGET_ESP32C3
const int TX_MAX_STEP = 2;                     // 8.5 dBm
#else
const int TX_MAX_STEP = cfg::TX_STEP_COUNT - 1;
#endif
int txStep = TX_MAX_STEP;
uint32_t txCheckMs = 0;
bool txBoost = false;                          // safety net: Wi-Fi was lost on a lowered power, so full power until restart or Save
void applyTxPower() {
  if (txBoost) txStep = TX_MAX_STEP;
  else if (conf.wifiPower != 1) txStep = cfg::txFixedStep(conf.wifiPower, TX_MAX_STEP);
  if (txStep > TX_MAX_STEP) txStep = TX_MAX_STEP;
  WiFi.setTxPower((wifi_power_t)cfg::TX_STEPS[txStep]);
}
// Automatic: every 10 s, nudge the power one step toward what the signal needs (not while the toy plays)
void txLoop(uint32_t now) {
  if (conf.wifiPower != 1 || txBoost || now - txCheckMs < 10000 || WiFi.status() != WL_CONNECTED || toyActive) return;
  txCheckMs = now;
  int next = cfg::txAutoStep(txStep, WiFi.RSSI(), TX_MAX_STEP);
  if (next != txStep) { txStep = next; applyTxPower(); }
}

// ---------- Status LED ----------
void led(bool on) { if (conf.led >= 0) digitalWrite(conf.led, (on ^ conf.ledInv) ? HIGH : LOW); }
// Blinks run in the background (loop calls ledLoop), so the pad never stops reading the dials and keys.
int ledSteps = 0; uint32_t ledNextMs = 0;
void flash(int times) { led(false); ledSteps = times * 2; ledNextMs = millis() + 60; }
void ledLoop(uint32_t now) {
  if (!ledSteps || (int32_t)(now - ledNextMs) < 0) return;
  bool on = (ledSteps % 2) == 0;
  led(on);
  ledNextMs = now + (on ? 90 : 150);
  ledSteps--;
}

// What the main light shows, for the lights that copy it (see setMirror): kept from each state it reports.
panel::FxLook mainLook, mirrorSent;            // what it shows now; what the others were last told
uint32_t mainLookMs = 0, mirrorSetMs = 0;
bool mirrorOn = false, mirrorRestart = false;
// A pattern added to a light gets the next free effect number there, so the same pattern can have another number on
// each light. WLED's sync passes on the main light's number, which then starts another pattern. mirFx: the number of
// the main light's effect `mirFxFor` on each light (-1 = not known yet); mirFile: the pattern's file, "" = WLED's own effect.
int mirFx[cfg::MAX_LIGHTS] = {-1, -1, -1, -1}, mirFxFor = -1;
String mirFile;
bool mirrorFix = false;                        // the main light announced something: put those lights right again
int mainWasOn = -1;
bool mirrorOdd() {                             // is one of them known to use another number for what the main light shows?
  if (!mirrorOn || mirFxFor < 0 || mirFxFor != mainLook.fx || !mirFile.length()) return false;
  for (int i = 1; i < conf.lightCount; i++) if (mirFx[i] != mirFxFor) return true;
  return false;
}
void saveMirror() { Preferences p; p.begin("btl", false); p.putBool("mir", mirrorOn); p.end(); }
void noteMain(const char* json) {
  panel::FxLook l;
  if (panel::parseLook(json, l)) {
    if (!l.same(mainLook)) {
      if (!mainLook.ok()) mirrorSent = l;        // the first one after a start: the others have it, or are playing something of their own
      mainLook = l; mainLookMs = millis();
    }
    bool on;
    if (panel::readBool(json, "on", on)) {
      if (on && mainWasOn == 0 && mirrorOn) { mirrorRestart = true; mainLookMs = millis(); }   // (turning on sets every copy's effect clock back: see mirrorLoop)
      mainWasOn = on;
    }
    if (mirrorOdd()) { mirrorFix = true; mainLookMs = millis(); }
  }
  bool sends;                                    // copying was ended elsewhere (the WLED app, or the light restarted)
  if (mirrorOn && millis() - mirrorSetMs > 5000 && panel::readBool(json, "send", sends) && !sends) { mirrorOn = false; saveMirror(); }
}

// ---------- Always-open link to the main light (WebSocket) ----------
// Commands go out instantly (no new connection per click) and WLED pushes its state back,
// so the pad doesn't have to keep asking.
struct WledLink {
  WiFiClient c;
  bool up = false;
  uint32_t lastTry = 0, retryMs = 2000;
  ws::Decoder dec;
  String host;

  bool open(const char* h) {
    lastTry = millis();
    host = h;
    c.stop();
    up = false;
    if (!c.connect(h, 80, 400)) { retryMs = min<uint32_t>(retryMs * 2, 60000); return false; }
    c.setNoDelay(true);
    c.printf("GET /ws HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
             "Sec-WebSocket-Key: QlRMTWFjcm9wYWQgV1M9PQ==\r\nSec-WebSocket-Version: 13\r\n\r\n", h);
    // read the reply headers (until a blank line) and check for "101 Switching Protocols"
    String head; uint32_t t0 = millis();
    while (millis() - t0 < 1200) {
      while (c.available()) {
        char ch = c.read(); head += ch;
        if (head.endsWith("\r\n\r\n")) goto gotHead;
        if (head.length() > 1024) goto fail;
      }
      delay(2);
    }
  fail:
    c.stop(); retryMs = min<uint32_t>(retryMs * 2, 60000); return false;
  gotHead:
    if (head.indexOf(" 101") < 0) goto fail;
    dec.reset();
    up = true; retryMs = 2000;
    Serial.printf("Live link to %s open\n", h);
    return true;
  }
  bool send(const char* json) {
    if (!up) return false;
    uint8_t buf[300];
    size_t n = ws::encode(buf, sizeof(buf), ws::OP_TEXT, (const uint8_t*)json, strlen(json), esp_random());
    if (!n || c.write(buf, n) != n) { up = false; c.stop(); return false; }
    return true;
  }
  void poll() {
    if (!up) return;
    if (!c.connected()) { up = false; return; }
    int budget = 4096;
    while (c.available() && budget-- > 0) {
      int op = dec.feed((uint8_t)c.read());
      if (op == ws::OP_TEXT && !dec.truncated) {
        noteMain(dec.msg);
        // WLED's state push. Skip echoes right after a local change so the dial doesn't jump back.
        // (while the keys and dials are aimed at another light, `st` is that light's, not the main one's)
        if (aim <= 0 && millis() - lastInputMs > ECHO_IGNORE_MS) panel::parseState(dec.msg, st);
      } else if (op == ws::OP_PING) {
        uint8_t buf[140];
        size_t n = ws::encode(buf, sizeof(buf), ws::OP_PONG, (const uint8_t*)dec.msg, dec.msgLen > 125 ? 125 : dec.msgLen, esp_random());
        if (n) c.write(buf, n);
      } else if (op == ws::OP_CLOSE) { up = false; c.stop(); return; }
    }
  }
};
WledLink live;

// ---------- Settings storage ----------
// Wi-Fi and light IPs live in Preferences (shared with the phone setup page); the rest in /config.json.
void loadLights() {
  setup_portal::Config w; setup_portal::load(w);
  conf.lightCount = 0;
  Preferences p; p.begin("btl", true); bool hasHosts = p.isKey("hosts"); p.end();
  if (!hasHosts) return;                     // nothing saved yet (load() would give a default IP)
  for (int i = 0; i < w.hostCount && i < cfg::MAX_LIGHTS; i++)
    cfg::copyStr(conf.lights[conf.lightCount++], sizeof(conf.lights[0]), w.hosts[i].c_str());
}
void saveLights() {
  setup_portal::Config w; setup_portal::load(w);
  String csv;
  for (int i = 0; i < conf.lightCount; i++) { if (i) csv += ","; csv += conf.lights[i]; }
  setup_portal::save(w.ssid, w.pass, csv);
}
bool saveConfig();
void loadConfig() {
  cfg::defaults(conf, BOARD_ID);
  File f = LittleFS.open("/config.json", "r");
  if (f) {
    JsonDocument doc;
    if (!deserializeJson(doc, f)) {
      cfg::fromJson(doc, conf);
      if (doc["selfPlay"].isNull()) conf.selfPlay = conf.batPin < 0;   // settings from before 1.51: on, except on a battery pad (a game that never ends drains it)
    }
    f.close();
  }
  char err[96];
  if (!cfg::validate(conf, BOARD, err, sizeof(err))) {     // broken file: fall back to factory layout
    Serial.printf("Settings problem (%s), using defaults\n", err);
    cfg::defaults(conf, BOARD_ID);
  }
  Preferences p; p.begin("btl", true);
  conf.toyMode = p.getUChar("mode", conf.toyMode);
  conf.toyTarget = p.getChar("tgt", conf.toyTarget);
  mirrorOn = p.getBool("mir", false);                        // still copying after a restart (the main light says if not)
  bool pauseOffered = p.getBool("pauseDef", false); p.end();
  if (!pauseOffered) {                                       // 1.4.0 added Pause: put it on Dial 1 hold if that's free
    if (conf.dial[0].hold.a == cfg::Act::None) { conf.dial[0].hold = cfg::makeAction(cfg::Act::Pause); saveConfig(); }
    Preferences w; w.begin("btl", false); w.putBool("pauseDef", true); w.end();
  }
  conf.toyMode = (uint8_t)toy::usable((toy::Mode)conf.toyMode);
  loadLights();
}
bool saveConfig() {
  JsonDocument doc; cfg::toJson(conf, doc);
  doc.remove("lights");                                      // stored in Preferences
  File f = LittleFS.open("/config.json", "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  saveLights();
  return true;
}
void saveToyMode() { Preferences p; p.begin("btl", false); p.putUChar("mode", (uint8_t)game.mode); p.end(); }
void factoryReset() {
  Serial.println("Factory reset");
  LittleFS.remove("/config.json");
  LittleFS.remove("/looks.json");
  Preferences p; p.begin("btl", false); p.clear(); p.end();
  for (int i = 0; i < 6; i++) { led(true); delay(150); led(false); delay(150); }
  ESP.restart();
}

// ---------- WLED over HTTP ----------
bool postPath(const char* host, const char* path, const char* body, uint32_t timeout = 500) {
  if (WiFi.status() != WL_CONNECTED || !host || !host[0]) return false;
  HTTPClient http;
  http.setConnectTimeout(300);
  http.setTimeout(timeout);
  if (!http.begin(wifiClient, String("http://") + host + path)) return false;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST((uint8_t*)body, strlen(body));
  http.end();
  Serial.printf("-> %s%s %s %s\n", host, path, body, code == 200 ? "ok" : "FAILED");
  return code == 200;
}
bool postOne(const char* host, const char* body) {
  if (WiFi.status() != WL_CONNECTED || !host || !host[0]) return false;
  HTTPClient http;
  http.setConnectTimeout(300);
  http.setTimeout(500);
  if (!http.begin(wifiClient, String("http://") + host + "/json/state")) return false;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST((uint8_t*)body, strlen(body));
  http.end();
  Serial.printf("-> %s %s %s\n", host, body, code == 200 ? "ok" : "FAILED");
  return code == 200;
}
// My lights (from settings). The main light goes over the live link when it's open.
bool postMine(const char* body) {
  if (aim >= 0 && aim < conf.lightCount) {      // aimed at one light: only that one
    bool ok = (aim == 0 && live.send(body)) || postOne(conf.lights[aim], body);
    if (!ok) flash(3);
    return ok;
  }
  bool any = false, all = true;
  // every light is told directly: the main one needn't announce it too, which would pass on its number for a pattern
  String quiet;
  if (mirrorOdd() && body[0] == '{' && body[1] == '"' && !strstr(body, "\"udpn\"")) quiet = String("{\"udpn\":{\"nn\":true},") + (body + 1);
  for (int i = 0; i < conf.lightCount; i++) {
    const char* b = i == 0 && quiet.length() ? quiet.c_str() : body;
    bool ok = (i == 0 && live.send(b)) || postOne(conf.lights[i], b);
    any |= ok; all &= ok;
  }
  if (conf.lightCount && !all) flash(3);
  return any;
}
// My lights + every WLED light found on the network
bool postEverywhere(const char* body) {
  bool any = false;
  for (int i = 0; i < conf.lightCount; i++) any |= (i == 0 && live.send(body)) || postOne(conf.lights[i], body);
  for (int i = 0; i < foundCount; i++) {
    bool dup = false;
    for (int j = 0; j < conf.lightCount; j++) if (found[i] == conf.lights[j]) dup = true;
    if (!dup) any |= postOne(found[i].c_str(), body);
  }
  if (!any) flash(3);
  return any;
}
bool getJson(const char* host, const char* path, String& out, uint32_t timeout = 900) {
  if (WiFi.status() != WL_CONNECTED || !host || !host[0]) return false;
  HTTPClient http;
  http.setConnectTimeout(400);
  http.setTimeout(timeout);
  if (!http.begin(wifiClient, String("http://") + host + path)) return false;
  bool ok = http.GET() == 200;
  if (ok) out = http.getString();
  http.end();
  return ok;
}
// Brings `st` up to date. With the live link open, WLED already keeps it current.
bool refreshState() {
  if (!conf.lightCount) return false;
  int a = aim > 0 && aim < conf.lightCount ? aim : 0;
  if (a == 0 && live.up) return true;
  String body;
  if (!getJson(conf.lights[a], "/json/state", body)) return false;
  if (a == 0) noteMain(body.c_str());
  return panel::parseState(body.c_str(), st);
}
// Next / Previous effect skip the flashing ones (panel::fxStep): the names of the aimed light's effects, read
// once (again after 10 minutes, or 30 s after a failed read), and when the pad last set an effect itself (its own
// `st.fx` is right then, while WLED's echo of it is ignored).
uint8_t fxSkip[panel::FX_MAX / 8];
int fxCount = 0, fxFrom = -1;
uint32_t fxReadMs = 0, fxSetMs = 0;
// The effect after (dir +1) or before (dir -1) the one showing, flashing ones skipped; -1 if the light's list
// can't be read (then WLED's own step is used, as before).
int fxNextSafe(int dir) {
  if (!conf.lightCount) return -1;
  int a = aim > 0 && aim < conf.lightCount ? aim : 0;
  if (fxFrom != a || millis() - fxReadMs > (fxCount ? 600000u : 30000u)) {
    String body;
    fxCount = getJson(conf.lights[a], "/json/eff", body, 1500) ? panel::fxReadNames(body.c_str(), fxSkip) : 0;
    fxFrom = a; fxReadMs = millis();
  }
  if (!fxCount) return -1;
  if (millis() - fxSetMs > 3000) refreshState();
  return panel::fxStep(st.fx, dir, fxSkip, fxCount);
}
// Ask a light for its name and LED count (WLED /json/info) and remember them
int fetchInfo(const char* ip) {
  String body;
  if (!getJson(ip, "/json/info", body)) return 0;
  JsonDocument want; want["name"] = true; want["leds"]["count"] = true;
  JsonDocument d;
  if (deserializeJson(d, body, DeserializationOption::Filter(want))) return 0;
  int leds = d["leds"]["count"] | 0;
  const char* name = d["name"] | "";
  int k = 0;
  while (k < knownCount && known[k].ip != ip) k++;
  if (k == knownCount) { if (knownCount >= MAX_KNOWN) k = MAX_KNOWN - 1; else knownCount++; }
  known[k].ip = ip; known[k].name = name; known[k].leds = leds;
  return leds;
}
bool isKnown(const String& ip) { for (int k = 0; k < knownCount; k++) if (known[k].ip == ip) return true; return false; }
void addNames(JsonDocument& d) {
  JsonObject n = d["names"].to<JsonObject>(), c = d["ledCounts"].to<JsonObject>();
  for (int k = 0; k < knownCount; k++) { if (known[k].name.length()) n[known[k].ip] = known[k].name; c[known[k].ip] = known[k].leds; }
}
uint32_t lastLedReadMs = 0;
// A light that didn't answer is left alone for a minute: asking it again would freeze the pad for seconds each
// time (seen: a light that was switched off held up every pattern start by 4 s, so stored patterns stopped).
uint32_t lightMissMs[cfg::MAX_LIGHTS] = {0};
bool lightResting(int i) { return i >= 0 && i < cfg::MAX_LIGHTS && lightMissMs[i] && millis() - lightMissMs[i] < 60000; }
void lightAnswered(int i, bool ok) { if (i >= 0 && i < cfg::MAX_LIGHTS) lightMissMs[i] = ok ? 0 : (millis() | 1); }
void readLedCounts() {
  lastLedReadMs = millis();
  for (int i = 0; i < conf.lightCount; i++) {
    if (lightResting(i)) continue;
    int n = fetchInfo(conf.lights[i]);
    lightAnswered(i, n > 0);
    if (n > 0) lightLeds[i] = n > MAX_LEDS ? MAX_LEDS : n;
  }
  if (conf.lightCount) ledCount = lightLeds[0];
}
void discoverLights() {
  lastDiscoverMs = millis();
  int n = MDNS.queryService("wled", "tcp");
  foundCount = 0;
  for (int i = 0; i < n && foundCount < MAX_FOUND; i++) {
    String ip = MDNS.IP(i).toString();
    if (ip == "0.0.0.0") continue;
    bool dup = false;
    for (int j = 0; j < foundCount; j++) if (found[j] == ip) dup = true;
    if (!dup) found[foundCount++] = ip;
  }
  for (int i = 0; i < foundCount; i++) if (!isKnown(found[i])) fetchInfo(found[i].c_str());   // learn their names
  Serial.printf("Found %d WLED light(s)\n", foundCount);
}

// ---------- Light toy ----------
// Which light(s) the toy plays on: one light, all with the same picture, or all as one long strip.
bool sendTo(int i, const char* body) { return (i == 0 && live.send(body)) || postOne(conf.lights[i], body); }

extern bool streamOn;
// ---------- Turning lights on with a look, and off ----------
// When a preset turns a light on, WLED sets its effect clock back to 0 but doesn't start the effect afresh if it's the
// one that was showing before. An effect that has noted when its next step is due (PS Hourglass) then stands still for
// as long as the light had been running: hours. So a light that was off gets its effect restarted once it's on.
uint8_t wakeMask = 0; uint32_t wakeMs = 0;
// Lights that copy the main one get the look from it: a preset's number is another look on each light.
bool postLook(const char* body, bool preset) {
  bool mainOnly = preset && mirrorOn && aim < 0, any = false, all = true;
  wakeMask = 0;
  for (int i = 0; i < conf.lightCount; i++) {
    if (aim >= 0 && aim < conf.lightCount ? i != aim : mainOnly && i > 0) continue;
    panel::LightState ls; String b;
    if (i == 0 && aim <= 0 && live.up) ls.on = st.on;      // (known already: no need to ask)
    else if (!lightResting(i) && getJson(conf.lights[i], "/json/state", b, 700)) panel::parseState(b.c_str(), ls);
    if (!ls.on) wakeMask |= 1 << i;
    bool ok = sendTo(i, body);
    any |= ok; all &= ok;
  }
  wakeMs = millis() + 1000;                                // (after WLED's usual fade)
  if (conf.lightCount && !all) flash(3);
  return any;
}
void wakeLoop(uint32_t now) {
  if (!wakeMask || (int32_t)(now - wakeMs) < 0) return;
  uint8_t m = wakeMask; wakeMask = 0;
  if (toyActive || streamOn) return;
  for (int i = 0; i < conf.lightCount; i++) {
    if (!(m & (1 << i))) continue;
    String body; panel::LightState ls; panel::FxLook l;
    if (!getJson(conf.lights[i], "/json/state", body, 900) || !panel::parseState(body.c_str(), ls) || !ls.on || ls.playlist >= 0 ||
        !panel::parseLook(body.c_str(), l)) continue;
    int ps = -1; panel::readInt(body.c_str(), "ps", ps);
    char buf[280]; panel::payloadRestart(buf, sizeof(buf), l, ps);
    sendTo(i, buf);
  }
}
// A light sends its LEDs one last "dark" and then nothing more, so if that one gets garbled on the wire some LEDs stay
// lit until it's turned on again. Any message makes WLED send it once more: this one changes nothing.
uint32_t offAgainMs = 0;
void offLoop(uint32_t now) {
  if (!offAgainMs || (int32_t)(now - offAgainMs) < 0) return;
  offAgainMs = 0;
  for (int i = 0; i < conf.lightCount; i++) if (!lightResting(i)) sendTo(i, "{\"udpn\":{\"nn\":true}}");
}
int curTarget() { return cfg::validTarget(toyTarget, conf.lightCount); }
bool targeted(int i) { int t = curTarget(); return t < 0 || i == t; }
// The part of light i the toy plays on (set per light on the settings page; the whole strip by default)
int toyFrom(int i) { int f = conf.toyFrom[i]; return f < 0 ? 0 : (f >= lightLeds[i] ? lightLeds[i] - 1 : f); }
int toyLeds(int i) {
  int f = toyFrom(i), t = conf.toyTo[i];
  if (t < 0 || t >= lightLeds[i]) t = lightLeds[i] - 1;
  return t >= f ? t - f + 1 : 1;
}
int toyLength() {
  int t = curTarget();
  if (t >= 0) return toyLeds(t);
  int n = 0;
  for (int i = 0; i < conf.lightCount; i++) n = (t == cfg::TARGET_ALL_SAME) ? max(n, toyLeds(i)) : n + toyLeds(i);
  return constrain(n, 1, MAX_LEDS);
}
const uint8_t blackRun[toy::DNRGB_MAX * 3] = {};
void sendSpan(int i, int at, const uint8_t* px, int n, bool black) {     // n pixels to light i, starting at its LED `at`
  for (int s = 0; s < n; s += toy::DNRGB_MAX) {
    int cnt = min(n - s, toy::DNRGB_MAX);
    packet[0] = 4; packet[1] = RT_TIMEOUT_S; packet[2] = (uint8_t)((at + s) >> 8); packet[3] = (uint8_t)((at + s) & 0xFF);
    memcpy(packet + 4, black ? blackRun : px + s * 3, (size_t)cnt * 3);
    if (!black && conf.deep) panel::deepenPixels(packet + 4, cnt);   // WLED-like colours (see panel_logic.h)
    udp.beginPacket(conf.lights[i], WLED_UDP_PORT);
    udp.write(packet, 4 + cnt * 3);
    udp.endPacket();
  }
}
// The toy's picture for light i (n pixels) goes on its toy part; the LEDs either side of it stay dark
void sendStrip(int i, const uint8_t* px, int n) {
  int f = toyFrom(i), all = lightLeds[i];
  if (n > all - f) n = all - f;
  if (f > 0) sendSpan(i, 0, nullptr, f, true);
  sendSpan(i, f, px, n, false);
  if (f + n < all) sendSpan(i, f + n, nullptr, all - f - n, true);
}
// Music bars' walls in the toy's own LED numbers: each light's corners (as set on the page, counted on that
// light from 0) shifted to where its toy part sits in the picture; with "one long strip", where one light ends
// and the next begins is a corner too. Flipped toys count from the other end.
void applyWalls() {
  int cuts[toy::Toy::MAX_WALL_CUTS], n = 0, t = curTarget(), len = game.len;
  auto addLight = [&](int i, int off) {
    int w[toy::Toy::MAX_WALL_CUTS], k = cfg::parseWalls(conf.walls[i], w, toy::Toy::MAX_WALL_CUTS);
    for (int j = 0; j < k && n < toy::Toy::MAX_WALL_CUTS; j++) { int c = w[j] - toyFrom(i); if (c > 0 && c < toyLeds(i)) cuts[n++] = off + c; }
  };
  if (t >= 0) addLight(t, 0);
  else if (t == cfg::TARGET_ALL_SAME) { if (conf.lightCount) addLight(0, 0); }
  else { int off = 0; for (int i = 0; i < conf.lightCount; i++) { if (off > 0 && n < toy::Toy::MAX_WALL_CUTS) cuts[n++] = off; addLight(i, off); off += toyLeds(i); } }
  if (conf.toyFlip) for (int j = 0; j < n; j++) cuts[j] = len - cuts[j];
  game.setBarWalls(cuts, n, conf.barRepeat);
}
// The LED finder's LED as the light counts it: which light, and its number on that light (from 0)
bool finderLed(int& light, int& led) {
  int p = game.findAt; if (conf.toyFlip) p = game.len - 1 - p;
  int t = curTarget();
  if (t >= 0) { light = t; led = toyFrom(t) + p; return true; }
  if (t == cfg::TARGET_ALL_SAME) { light = -1; led = (conf.lightCount ? toyFrom(0) : 0) + p; return true; }
  for (int i = 0; i < conf.lightCount; i++) { if (p < toyLeds(i)) { light = i; led = toyFrom(i) + p; return true; } p -= toyLeds(i); }
  return false;
}
void sendPicture(int len);
void stopStream(bool resumePlaylist, const char* why);
void flipFrame(int len) {                      // swap the picture end for end, in place
  for (int a = 0, b = len - 1; a < b; a++, b--)
    for (int k = 0; k < 3; k++) { uint8_t x = frame[a * 3 + k]; frame[a * 3 + k] = frame[b * 3 + k]; frame[b * 3 + k] = x; }
}
void sendFrameAsIs(int len);
void sendFrame() { sendPicture(game.len); }
// The picture in `frame` (len pixels) to the light(s): the toy's, or a pattern streamed from the page
void sendPicture(int len) {
  if (!conf.toyFlip) { sendFrameAsIs(len); return; }
  flipFrame(len); sendFrameAsIs(len); flipFrame(len);   // (flipped back: some modes build on the last picture)
}
void sendFrameAsIs(int len) {
  int t = curTarget();
  if (t >= 0) { sendStrip(t, frame, len); return; }
  int off = 0;
  for (int i = 0; i < conf.lightCount; i++) {
    if (t == cfg::TARGET_ALL_SAME) {
      if (storedLocal[i]) continue;               // it plays its own copy of the stored pattern
      if (toyLeds(i) == len) sendStrip(i, frame, len);
      else { toy::scaleStrip(frame, len, scaled, toyLeds(i)); sendStrip(i, scaled, toyLeds(i)); }
    } else {                                    // one long strip: each light shows its own slice
      int n = min(toyLeds(i), len - off);
      if (n <= 0) break;
      sendStrip(i, frame + off * 3, n);
      off += toyLeds(i);
    }
  }
}
// Gets a light ready for the toy: pause its playlist, clear "Override", switch it on.
void prepareLight(int i) {
  panel::LightState ls; bool ok;
  if (i == 0 && live.up) { ls = st; ok = true; }
  else if (lightResting(i)) ok = false;
  else { String body; bool got = getJson(conf.lights[i], "/json/state", body); lightAnswered(i, got); ok = got && panel::parseState(body.c_str(), ls); }
  savedPl[i] = -1;
  if (!ok) return;
  char buf[64];
  if (ls.playlist >= 0) { savedPl[i] = ls.playlist; panel::payloadFx(buf, sizeof(buf), false, ls.fx); sendTo(i, buf); }
  if (ls.liveOverride != 0) sendTo(i, "{\"lor\":0}");
  if (!ls.on) sendTo(i, "{\"on\":true}");
  if (i == 0) { st.liveOverride = 0; st.on = true; }
}
// Pause: freeze the toy where it is and freeze every WLED light's effect (segment freeze)
void setPaused(bool on, bool blink) {
  if (paused == on) return;
  paused = on;
  postEverywhere(on ? "{\"seg\":{\"frz\":true}}" : "{\"seg\":{\"frz\":false}}");
  if (!on) { lastFrameUs = micros(); lastToyInput = millis(); }
  if (blink) flash(on ? 2 : 1);
}

// While the toy plays, the dial that isn't the toy dial plays too (second player or an extra setting)
bool hasToyDial() { return conf.dial[0].role == cfg::Role::Toy || conf.dial[1].role == cfg::Role::Toy; }
bool dualActive(int i) {
  return conf.toyDual && toyActive && conf.dial[i].role != cfg::Role::Toy && hasToyDial();
}
bool dialPlaysToy(int i) { return dualActive(i) && !dualOff; }

void startToy() {
  if (toyActive || !conf.lightCount) return;
  stopStream(false, "the toy started");
  dualOff = false;
  memset(frame, 0, sizeof(frame));
  // a strip lengthened or shortened in the WLED app is picked up here (asked at most every 30 s)
  if (millis() - lastLedReadMs > 30000) readLedCounts();
  int len = toyLength();
  float keep = game.pos;
  bool fresh = (game.len != len);
  game.begin(len);
  if (!fresh) game.place(keep);
  applyWalls();
  for (int i = 0; i < conf.lightCount; i++) { inToy[i] = targeted(i); savedPl[i] = -1; if (inToy[i]) prepareLight(i); }
  toyActive = true;
  lastFrameUs = micros();
  lastToyInput = millis();
}
// why and when the toy last ended, for /api/debug (so a toy that "drops out" can be explained)
const char* toyStopWhy = ""; uint32_t toyStopMs = 0; uint16_t toyStops = 0;
void stopToy(bool resumePlaylist = true, const char* why = "other") {
  if (!toyActive) return;
  toyStopWhy = why; toyStopMs = millis(); toyStops++;
  toyActive = false;
  for (int i = 0; i < conf.lightCount; i++) {
    if (inToy[i] && savedPl[i] >= 0 && resumePlaylist) { char buf[32]; panel::payloadPreset(buf, sizeof(buf), savedPl[i]); sendTo(i, buf); }
    savedPl[i] = -1; inToy[i] = false;
  }
}
// ---------- Patterns streamed from the page ----------
// The settings page can run a BTL Patterns pattern (in the browser, sandboxed) and send its frames to
// /api/frame. The pad passes them on like toy frames: same light(s), toy part of each strip, flip.
// It ends when the page stops sending (3 s), when the toy starts, or when a key picks another look;
// after that, frames are refused until the page starts again, so the page can say it was stopped.
// ---------- Colour shift ----------
// The toy starts with a push of the toy dial. Turning that dial while the toy is off shifts the colour of
// whatever is showing instead: a pattern the pad is sending (from the page or stored) has its whole picture
// turned round the colour wheel; a WLED look has its main colour turned (looks that take their colours from
// a palette don't change).
uint8_t hueShift = 0;                 // how far round the colour wheel, 0..255
int16_t hueM[9] = {256, 0, 0, 0, 256, 0, 0, 0, 256};
bool hueDirty = false;                // a WLED look's colour needs sending
uint8_t hueBase[3] = {255, 0, 0};     // the look's colour before any shifting
uint32_t hueBaseMs = 0;
void hueSet(uint8_t h) {
  hueShift = h;
  float a = h * (6.2831853f / 256), c = cosf(a), sn = sinf(a);
  const float m[9] = { .299f + .701f * c + .168f * sn, .587f - .587f * c + .330f * sn, .114f - .114f * c - .497f * sn,
                       .299f - .299f * c - .328f * sn, .587f + .413f * c + .035f * sn, .114f - .114f * c + .292f * sn,
                       .299f - .300f * c + 1.25f * sn, .587f - .588f * c - 1.05f * sn, .114f + .886f * c - .203f * sn };
  for (int i = 0; i < 9; i++) hueM[i] = (int16_t)lroundf(m[i] * 256);
}
void hueApply(uint8_t* px, int n) {     // turn n pixels round the colour wheel, in place
  if (!hueShift) return;
  for (int i = 0; i < n; i++, px += 3) {
    int r = px[0], g = px[1], b = px[2];
    int x = (hueM[0] * r + hueM[1] * g + hueM[2] * b) >> 8, y = (hueM[3] * r + hueM[4] * g + hueM[5] * b) >> 8, z = (hueM[6] * r + hueM[7] * g + hueM[8] * b) >> 8;
    px[0] = x < 0 ? 0 : x > 255 ? 255 : x; px[1] = y < 0 ? 0 : y > 255 ? 255 : y; px[2] = z < 0 ? 0 : z > 255 ? 255 : z;
  }
}
bool streamOn = false;
// A played pattern (it reads the dials): the page says which dials it wants ("?dials=", 1 = dial, 2 = second
// dial). While it plays, those dials are counted here and handed back with each frame's reply, instead of
// doing their usual jobs. "Dial" is the toy dial (or the first dial when none is the toy dial).
extern bool storedOn;
uint8_t streamDials = 0;
int16_t streamTurn = 0, streamTurn2 = 0;
bool streamTap2 = false;
int streamDialOf(int i) {                       // 0 = not taken, 1 = the pattern's dial, 2 = its second dial
  if (!streamOn || !streamDials || storedOn) return 0;
  int main = conf.dial[1].role == cfg::Role::Toy && conf.dial[0].role != cfg::Role::Toy ? 1 : 0;
  int which = i == main ? 1 : 2;
  return (streamDials & which) ? which : 0;
}
uint32_t streamMs = 0;
int streamLen = 0;
const char* streamStopWhy = "";
void storedFree();
void startStream() {
  storedFree();                                  // a pattern from the page takes over from a stored one
  if (toyActive) stopToy(false, "pattern from the page");
  if (millis() - lastLedReadMs > 30000) readLedCounts();
  streamLen = toyLength();
  memset(frame, 0, sizeof(frame));
  for (int i = 0; i < conf.lightCount; i++) { inToy[i] = targeted(i); savedPl[i] = -1; if (inToy[i]) prepareLight(i); }
  streamOn = true; streamMs = millis(); streamStopWhy = "";
  streamDials = 0; streamTurn = streamTurn2 = 0; streamTap2 = false;
  hueSet(0);                                     // a new pattern starts in its own colours
}
void storedFree();
void stopStream(bool resumePlaylist, const char* why) {
  storedFree();
  if (!streamOn) return;
  streamOn = false; streamStopWhy = why; streamDials = 0;
  for (int i = 0; i < conf.lightCount; i++) {
    if (inToy[i] && savedPl[i] >= 0 && resumePlaylist) { char buf[32]; panel::payloadPreset(buf, sizeof(buf), savedPl[i]); sendTo(i, buf); }
    else if (inToy[i] && storedLocal[i] && prevLook[i].ok()) {   // it was playing its own copy: back to what it showed
      char buf[200] = "{\"udpn\":{\"nn\":true},";   // (each light gets its own back: the main one doesn't pass this on)
      size_t n = strlen(buf); panel::payloadLook(buf + n - 1, sizeof(buf) - n + 1, prevLook[i]); buf[n - 1] = ',';
      sendTo(i, buf);
      if (i == 0) st.fx = prevLook[i].fx;
    }
    savedPl[i] = -1; inToy[i] = false; storedLocal[i] = false;
  }
}
// One frame: base64 RGB. A different length than the toy's (the page hasn't caught up with a change) is stretched.
bool streamFrame(const String& b64) {
  static uint8_t raw[MAX_LEDS * 3];
  size_t n = 0;
  if (mbedtls_base64_decode(raw, sizeof(raw), &n, (const unsigned char*)b64.c_str(), b64.length()) != 0 || n < 3) return false;
  int got = (int)(n / 3);
  if (got == streamLen) memcpy(frame, raw, (size_t)got * 3);
  else toy::scaleStrip(raw, got, frame, streamLen);
  hueApply(frame, streamLen);
  sendPicture(streamLen);
  streamMs = millis();
  return true;
}
void streamLoop(uint32_t now) {
  if (streamOn && !storedOn && now - streamMs > 3000) stopStream(true, "the page stopped sending");   // (a stored pattern has no page)
}

// ---------- Patterns stored on the pad ----------
// A pattern saved from the BTL Patterns website is kept as a small board file (/p/<id>.btlp: "BTLP", 1,
// meta length, meta JSON {id,name,flashing,params}, board code) and played here by the board player
// (btlvm.h), with no page open. Its picture goes out exactly like a streamed pattern's: same light(s),
// toy part of each strip, flip; and the same things stop it (a key for another look, the toy, Stop).
const int STORED_MAX = 12;                      // patterns the pad keeps
const size_t STORED_MAX_BYTES = 24 * 1024;      // one board file
btl::Vm* padVm = nullptr;
uint32_t* padArena = nullptr;
bool storedOn = false;
String storedId, storedName, storedErr;
uint32_t storedLastMs = 0, storedFrameUs = 0, storedGapMs = 33;
float storedT = 0;

bool storedIdOk(const String& id) {
  if (id.length() < 1 || id.length() > 48) return false;
  for (size_t i = 0; i < id.length(); i++) { char c = id[i]; if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false; }
  return true;
}
String storedPath(const String& id) { return "/p/" + id + ".btlp"; }
// A brand new pad (or one that was erased) starts with a few patterns, so it can play something with no internet.
// Only then: an update never adds them to a pad that is already in use, and one you remove stays removed.
void addStarters() {
  if (LittleFS.exists("/config.json") || LittleFS.exists("/p")) return;
  setup_portal::Config w;
  if (setup_portal::load(w)) return;             // Wi-Fi is saved: not new
  LittleFS.mkdir("/p");
  int n = 0;
  for (int i = 0; i < starters::COUNT && i < STORED_MAX; i++) {
    const starters::Starter& s = starters::ALL[i];
    File f = LittleFS.open(storedPath(s.id), "w");
    bool ok = f && f.write(s.data, s.len) == s.len;
    if (f) f.close();
    if (ok) n++; else LittleFS.remove(storedPath(s.id));
  }
  Serial.printf("New pad: added %d starter patterns\n", n);
}
void storedFree() {
  storedOn = false;
  if (padVm) { delete padVm; padVm = nullptr; }
  if (padArena) { free(padArena); padArena = nullptr; }
}
// The meta part of a board file in `buf` (len bytes) into `meta`; returns where the board code starts, or 0.
size_t storedMeta(const uint8_t* buf, size_t len, JsonDocument& meta) {
  if (len < 16 || memcmp(buf, "BTLP", 4) != 0 || buf[4] != 1) return 0;
  size_t n = buf[5] | (buf[6] << 8);
  if (7 + n >= len || deserializeJson(meta, (const char*)buf + 7, n)) return 0;
  return 7 + n;
}
// Loads a board file into a fresh player (memory from the biggest free block: the C3's comes in pieces).
// On success the player is in padVm / padArena, set up for `leds` LEDs and ready for frames.
bool storedLoad(const uint8_t* buf, size_t len, int leds, String& err, String* name) {
  storedFree();
  JsonDocument meta;
  size_t at = storedMeta(buf, len, meta);
  if (!at) { err = "Not a board pattern file"; return false; }
  uint32_t biggest = ESP.getMaxAllocHeap();
  uint32_t bytes = biggest > 65536 + 24576 ? 65536 : (biggest > 24576 + 32768 ? biggest - 24576 : 32768);
  padArena = (uint32_t*)malloc(bytes);
  padVm = new (std::nothrow) btl::Vm();
  if (!padArena || !padVm) { storedFree(); err = "Not enough memory on the pad"; return false; }
  padVm->begin(padArena, bytes / 4);
  bool ok = padVm->load(buf + at, len - at) && padVm->setLayout(btl::STRIP, leds, nullptr, nullptr, 1, leds);
  if (ok) for (JsonPair kv : meta["params"].as<JsonObject>()) padVm->setParam(kv.key().c_str(), kv.value().as<float>());
  if (ok) ok = padVm->start(esp_random());
  if (!ok) { err = padVm->error ? padVm->error : "Couldn't start it"; storedFree(); return false; }
  if (name) *name = meta["name"] | "";
  return true;
}
bool storedRead(const String& id, uint8_t*& buf, size_t& len, String& err) {
  File f = LittleFS.open(storedPath(id), "r");
  if (!f) { err = "No stored pattern called " + id; return false; }
  len = f.size();
  if (len < 16 || len > STORED_MAX_BYTES) { f.close(); err = "The stored file is damaged"; return false; }
  buf = (uint8_t*)malloc(len);
  if (!buf) { f.close(); err = "Not enough memory on the pad"; return false; }
  f.read(buf, len); f.close();
  return true;
}
// A light with BTL's WLED add-on can hold the same pattern (the library's "Send to my WLED light") and play it
// itself: then the pad tells it once instead of sending it frames, so it keeps playing if the pad's battery runs
// out or the pad sleeps, with no Wi-Fi traffic and no dropouts. Only where the light shows the whole picture the
// same way: its whole strip, not one long strip across lights, not flipped. Its effect number, or -1.
// With `buf` (the pattern's file) the pad sends it to a light that has the add-on and a free place for it but not
// the pattern, so the light has it on board from then on.
bool storedNoOwn[cfg::MAX_LIGHTS] = {false, false, false, false}; String storedNoOwnId;   // a light that couldn't run it: gets the picture instead
int storedFind(int i, const String& file, int* room) {
  String body;
  if (!getJson(conf.lights[i], "/btl/list", body, 900)) return -1;   // (a light without the add-on answers 404)
  JsonDocument want; want["max"] = true; want["extra"] = true; want["items"][0]["fx"] = true; want["items"][0]["file"] = true;
  JsonDocument d;
  if (deserializeJson(d, body, DeserializationOption::Filter(want))) return -1;
  JsonArray items = d["items"].as<JsonArray>();
  if (room) *room = (d["max"] | 0) - (int)items.size() - (d["extra"] | 0);
  for (JsonObject it : items) if (file == (it["file"] | "")) return it["fx"] | -1;
  return -1;
}
// The other way round: the pattern file behind one of a light's effect numbers, or "" (one of WLED's own).
String storedFileAt(int i, int fx) {
  String body;
  JsonDocument want; want["items"][0]["fx"] = true; want["items"][0]["file"] = true;
  JsonDocument d;
  if (!getJson(conf.lights[i], "/btl/list", body, 900) || deserializeJson(d, body, DeserializationOption::Filter(want))) return "";
  for (JsonObject it : d["items"].as<JsonArray>()) if ((it["fx"] | -1) == fx) return it["file"] | "";
  return "";
}
bool storedUpload(int i, const String& file, const uint8_t* data, size_t len) {   // the way WLED's own file page does it
  String head = "--btlpad\r\nContent-Disposition: form-data; name=\"data\"; filename=\"/" + file + "\"\r\nContent-Type: application/octet-stream\r\n\r\n";
  const char* tail = "\r\n--btlpad--\r\n";
  size_t h = head.length(), t = strlen(tail);
  uint8_t* b = (uint8_t*)malloc(h + len + t);
  if (!b) return false;
  memcpy(b, head.c_str(), h); memcpy(b + h, data, len); memcpy(b + h + len, tail, t);
  HTTPClient http;
  http.setConnectTimeout(400); http.setTimeout(4000);
  bool ok = http.begin(wifiClient, String("http://") + conf.lights[i] + "/upload");
  if (ok) { http.addHeader("Content-Type", "multipart/form-data; boundary=btlpad"); ok = http.POST(b, h + len + t) == 200; }
  http.end(); free(b);
  return ok;
}
int storedOnLight(int i, const String& id, const uint8_t* buf, size_t len) {
  int t = curTarget();
  if (t == cfg::TARGET_ALL_CHAIN || conf.toyFlip || toyFrom(i) != 0 || toyLeds(i) != lightLeds[i] || lightResting(i)) return -1;
  if (storedNoOwn[i] && storedNoOwnId == id) return -1;
  String file = id.substring(0, 29) + ".btlp";   // the add-on's file name for it (at most 29 characters)
  int room = 0, fx = storedFind(i, file, &room);
  if (fx >= 0 || room <= 0 || !storedUpload(i, file, buf, len)) return fx;
  postPath(conf.lights[i], "/btl/rescan", "");
  for (int k = 0; k < 8 && fx < 0; k++) { delay(250); fx = storedFind(i, file, nullptr); }
  return fx;
}
uint32_t storedCheckMs = 0;                      // when to ask those lights whether the pattern really runs there (0 = not)
int storedOwnCount() { int n = 0; for (int i = 0; i < conf.lightCount; i++) n += storedLocal[i]; return n; }
bool storedPlay(const String& id) {
  storedErr = "";
  if (!storedIdOk(id)) { storedErr = "Bad pattern name"; return false; }
  stopStream(false, "another pattern");
  if (paused) setPaused(false, false);
  uint8_t* buf = nullptr; size_t len = 0;
  if (!storedRead(id, buf, len, storedErr)) return false;
  startStream();                                 // takes the light(s) like a streamed pattern (and stops the toy)
  int need = 0, own = 0, ownFx[cfg::MAX_LIGHTS];
  for (int i = 0; i < conf.lightCount; i++) {    // (all asked before any is told: lights that copy the main one change with it)
    storedLocal[i] = false; ownFx[i] = -1; prevLook[i] = panel::FxLook();
    if (!inToy[i]) continue;
    if (lightResting(i)) continue;               // not answering: nothing to draw for it either
    need++;
    ownFx[i] = storedOnLight(i, id, buf, len);
    String was;
    if (ownFx[i] >= 0 && getJson(conf.lights[i], "/json/state", was)) panel::parseLook(was.c_str(), prevLook[i]);
    if (!prevLook[i].ok() || prevLook[i].fx == ownFx[i]) { prevLook[i] = panel::FxLook(); prevLook[i].fx = 0; }   // already playing it (the pad restarted meanwhile): Stop gives its plain colour
  }
  for (int i = 0; i < conf.lightCount; i++) {
    if (ownFx[i] < 0) continue;
    // with the pattern's own settings; "nn": the main light doesn't pass this on to lights that copy it (the number
    // can be another pattern there, and each is told itself)
    char b[96]; snprintf(b, sizeof(b), "{\"on\":true,\"udpn\":{\"nn\":true},\"seg\":{\"fx\":%d,\"fxdef\":true}}", ownFx[i]);
    if (sendTo(i, b)) { storedLocal[i] = true; own++; if (i == 0) st.fx = ownFx[i]; }
  }
  storedCheckMs = own ? millis() + 2500 : 0;
  String name;
  bool ok;
  if (need && own == need) {                     // every light plays its own copy: nothing for the pad to run
    JsonDocument meta;
    ok = storedMeta(buf, len, meta) > 0;
    name = meta["name"] | "";
    if (!ok) storedErr = "Not a board pattern file";
  } else ok = storedLoad(buf, len, streamLen, storedErr, &name);   // the player keeps its own copy of the code
  free(buf);
  if (!ok) { stopStream(true, "the stored pattern didn't start"); return false; }
  storedOn = true; storedId = id; storedName = name; storedT = 0; storedLastMs = 0; storedGapMs = 33; storedFrameUs = 0;
  return true;
}
// The stored ids, in name order, into `ids`; returns how many.
int storedList(String* ids, int max) {
  int n = 0;
  File dir = LittleFS.open("/p");
  if (!dir || !dir.isDirectory()) return 0;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String nm = f.name(); int sl = nm.lastIndexOf('/'); if (sl >= 0) nm = nm.substring(sl + 1);
    if (nm.endsWith(".btlp") && n < max) ids[n++] = nm.substring(0, nm.length() - 5);
  }
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && ids[j] < ids[j - 1]; j--) { String t = ids[j]; ids[j] = ids[j - 1]; ids[j - 1] = t; }
  return n;
}
bool storedNext() {
  static String ids[STORED_MAX];
  int n = storedList(ids, STORED_MAX);
  if (!n) { storedErr = "No patterns stored on the pad yet"; return false; }
  int at = -1;
  if (storedOn) for (int i = 0; i < n; i++) if (ids[i] == storedId) at = i;
  for (int k = 1; k <= n; k++) if (storedPlay(ids[(at + k + n) % n])) return true;   // skips one that won't start
  return false;
}
// A light can have the pattern and still not manage it (too little memory: one dim red LED, and "BTL problem" on its
// Info page). Asked once, shortly after it starts; such a light gets the picture from the pad instead.
void storedCheck() {
  storedCheckMs = 0;
  bool again = false;
  for (int i = 0; i < conf.lightCount; i++) {
    if (!storedLocal[i]) continue;
    String body;
    if (!getJson(conf.lights[i], "/json/info", body) || body.indexOf("\"BTL problem\"") < 0) continue;
    if (storedNoOwnId != storedId) { storedNoOwnId = storedId; for (bool& b : storedNoOwn) b = false; }
    storedNoOwn[i] = again = true;
  }
  if (again) { String id = storedId; storedPlay(id); }
}
void storedLoop(uint32_t now) {
  if (storedOn && storedCheckMs && (int32_t)(now - storedCheckMs) >= 0) storedCheck();
  if (!storedOn || !streamOn || !padVm) return;
  if (paused) { streamMs = now; storedLastMs = now; return; }
  if (storedLastMs && now - storedLastMs < storedGapMs) return;
  float dt = storedLastMs ? (now - storedLastMs) / 1000.0f : 1.0f / 30; if (dt > 0.1f) dt = 0.1f;
  storedLastMs = now;
  uint32_t t0 = micros();
  bool ok = padVm->frame(dt, storedT);
  storedFrameUs = micros() - t0;
  if (!ok) { storedErr = padVm->error ? padVm->error : "The pattern stopped"; stopStream(true, "the stored pattern stopped"); return; }
  storedT += dt; if (storedT > 3600) storedT -= 3600;        // an hour, then round again: keeps 32-bit time sharp
  const float* L = padVm->leds; int n = streamLen * 3;
  for (int i = 0; i < n; i++) { float v = L[i]; frame[i] = v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255 + 0.5f); }
  hueApply(frame, streamLen);
  sendPicture(streamLen);
  streamMs = now;
  // about 30 frames a second; a heavy pattern gets as much time again for the keys, dials and Wi-Fi
  uint32_t ms = storedFrameUs / 1000; storedGapMs = ms * 2 > 33 ? ms * 2 : 33;
}
void saveToyTarget() { Preferences p; p.begin("btl", false); p.putChar("tgt", (int8_t)toyTarget); p.end(); }
// Switch the toy to another light (or all). Blinks: light number, then lights+1 = all same, lights+2 = one strip.
void setToyTarget(int t, bool blink) {
  stopToy(true, "toy moved to another light");   // let go of the current light(s)
  toyTarget = cfg::validTarget(t, conf.lightCount);
  conf.toyTarget = toyTarget;
  saveToyTarget();
  startToy();                                   // and show it on the new one right away
  if (blink) flash(toyTarget >= 0 ? toyTarget + 1 : conf.lightCount + (toyTarget == cfg::TARGET_ALL_SAME ? 1 : 2));
}
// The BTL Music app's broadcasts: levels go to the Music toy mode all the time, hits once each.
void pollMusic(uint32_t now) {
  for (int guard = 0; guard < 6; guard++) {                  // a few per pass: never hold up the dials
    int len = musicUdp.parsePacket();
    if (len <= 0) return;
    uint8_t buf[64];
    int got = musicUdp.read(buf, sizeof(buf));
    musicUdp.flush();
    music::Msg m;
    if (!music::parse(buf, got, m)) continue;
    musicSeenMs = now ? now : 1;
    bool fresh = musicLink.fresh(m), beat = musicLink.freshBeat(m);
    musicBpm = m.beatOn ? m.bpm : 0;
    // (The toy used to step aside when the app said it was playing on one of the toy's lights, and it stopped on
    // every light, a few seconds after the toy started. The pad wins now: BTL Music 0.11.5 and newer keep off a
    // light the pad is sending to, so the toy carries on.)
    if (!toyActive || paused || !game.wantsMusic()) continue;
    game.musicLevels(m.volume, m.bass, m.swell, m.hue);
    game.musicBands(m.bands);
    game.musicTempo(m.beatOn, m.bpm);
    if (beat && m.beatOn) game.musicBeat(m.beatPos);
    if (fresh) game.musicHit(m.kick, m.clap, m.hat, m.note, m.change);
  }
}
void runToy() {
  if (!toyActive) return;
  uint32_t nowUs = micros();
  if (paused) {                              // hold the picture: resend it so WLED stays on it, no motion
    if (nowUs - lastFrameUs >= 250000) { lastFrameUs = nowUs; sendFrame(); }
    return;
  }
  if (nowUs - lastFrameUs < 20000) return;   // ~50 fps
  float dt = (nowUs - lastFrameUs) / 1e6f;
  lastFrameUs = nowUs;
  game.selfPlay = conf.selfPlay;
  game.step(dt);
  toy::render(game, frame, dt);
  sendFrame();
  framesSent++; lastFrameMs = millis();
  if (millis() - lastToyInput > TOY_IDLE_MS && !game.moving()) stopToy(true, "left alone (nothing moving for 8 s)");
}
// ---- Notepad: looks worth remembering, kept in /looks.json (survives unplugging) ----
// Each entry is what the main light was showing (effect, palette, speed, intensity, colours, brightness)
// or, if the toy was playing, which toy mode. Newest last; the oldest drops off after MAX_LOOKS.
const int MAX_LOOKS = 30;
bool loadLooks(JsonDocument& d) {
  File f = LittleFS.open("/looks.json", "r");
  if (f) { DeserializationError e = deserializeJson(d, f); f.close(); if (!e && d.is<JsonArray>()) return true; }
  d.to<JsonArray>();
  return false;
}
bool saveLooks(JsonDocument& d) {
  File f = LittleFS.open("/looks.json", "w");
  if (!f) return false;
  bool ok = serializeJson(d, f) > 0; f.close();
  return ok;
}
// ---- Which light ----
// The keys and dials normally act on all my lights. "Which light" narrows that to one of them. The light that
// was picked says so itself with a wink (a quick dip in brightness); picking "all" winks them all. While the
// "which light" key is held, every light but the picked one dims, so you can see which it is at any time.
uint32_t winkAt[cfg::MAX_LIGHTS] = {}; int winkBri[cfg::MAX_LIGHTS] = {};
panel::Button* aimShowBtn = nullptr; int showBri[cfg::MAX_LIGHTS] = {};
bool lightBri(int i, int& bri) {                // its brightness, if it's on
  String body; panel::LightState ls;
  if (!getJson(conf.lights[i], "/json/state", body, 700) || !panel::parseState(body.c_str(), ls) || !ls.on) return false;
  bri = ls.bri; return true;
}
void setBri(int i, int bri, int tenths) { char b[48]; snprintf(b, sizeof(b), "{\"bri\":%d,\"tt\":%d}", bri < 1 ? 1 : bri, tenths); sendTo(i, b); }
void wink(int i) {
  int b;
  if (winkAt[i] || !lightBri(i, b)) return;
  winkBri[i] = b; setBri(i, b / 6, 0);
  winkAt[i] = millis() + 260; if (!winkAt[i]) winkAt[i] = 1;
}
void aimShowEnd() {
  if (!aimShowBtn) return;
  aimShowBtn = nullptr;
  for (int i = 0; i < conf.lightCount; i++) if (showBri[i] > 0) { setBri(i, showBri[i], 2); showBri[i] = 0; }
}
void aimShowStart(panel::Button* b) {           // dim every light but the picked one, until the key is let go
  aimShowEnd();
  if (aim < 0) { for (int i = 0; i < conf.lightCount; i++) wink(i); return; }   // all: nothing to single out
  for (int i = 0; i < conf.lightCount; i++) {
    int bri; showBri[i] = 0;
    if (i == aim || winkAt[i] || !lightBri(i, bri)) continue;
    showBri[i] = bri; setBri(i, bri / 8, 2);
  }
  aimShowBtn = b;
}
void setAim(int to) {
  panel::Button* showing = aimShowBtn;
  aimShowEnd();
  aim = panel::cleanAim(to, conf.lightCount);
  { String body; int a = aim > 0 ? aim : 0;      // the dials now start from this light's brightness and speed
    if (conf.lightCount && getJson(conf.lights[a], "/json/state", body, 700)) panel::parseState(body.c_str(), st); }
  if (showing && !showing->stable && aim >= 0) aimShowStart(showing);           // still held: show the new pick
  else if (aim >= 0) wink(aim);
  else for (int i = 0; i < conf.lightCount; i++) wink(i);
}
void aimTick(uint32_t now) {
  for (int i = 0; i < conf.lightCount; i++)
    if (winkAt[i] && (int32_t)(now - winkAt[i]) >= 0) { winkAt[i] = 0; setBri(i, winkBri[i], 2); }
  if (aimShowBtn && aimShowBtn->stable) aimShowEnd();
}
// the "which light" key (or dial push) that is being held down right now, if any
panel::Button* aimHeld() {
  for (int i = 0; i < conf.keyCount; i++)
    if (conf.key[i].pin >= 0 && !keyBtn[i].stable && conf.key[i].press.a == cfg::Act::Aim) return &keyBtn[i];
  for (int i = 0; i < 2; i++)
    if (conf.dial[i].sw >= 0 && !dialBtn[i].stable && conf.dial[i].push.a == cfg::Act::Aim) return &dialBtn[i];
  return nullptr;
}

// Mirror: every other light of mine takes on what the main light is showing right now (which also stops any
// playlist it was running), and from then on follows it through WLED's own sync: the main light announces its
// changes, the others listen. Off: the main light stops announcing; the others keep what they have.
// WLED's sync leaves out an effect's extra sliders and its switches, so the pad passes those on (mirrorLoop): one
// short message per light when the main light's look changes, nothing in between.
bool setMirror(bool on) {
  if (conf.lightCount < 2) return false;
  if (!on) { sendTo(0, "{\"udpn\":{\"send\":false}}"); mirrorOn = false; saveMirror(); return true; }
  String body;
  if (!getJson(conf.lights[0], "/json/state", body, 1500)) return false;
  JsonDocument want; want["bri"] = true; want["on"] = true;
  JsonObject ws = want["seg"][0].to<JsonObject>();
  ws["fx"] = true; ws["pal"] = true; ws["sx"] = true; ws["ix"] = true; ws["col"] = true;
  panel::FxLook look;
  panel::parseLook(body.c_str(), look);
  JsonDocument s;
  if (deserializeJson(s, body, DeserializationOption::Filter(want))) return false;
  JsonVariantConst seg = s["seg"][0];
  if (seg.isNull()) return false;
  JsonDocument out;
  out["on"] = s["on"] | true; out["bri"] = s["bri"] | 128;
  out["udpn"]["recv"] = true;
  JsonObject o = out["seg"].to<JsonObject>();
  o["fx"] = seg["fx"] | 0; o["pal"] = seg["pal"] | 0; o["sx"] = seg["sx"] | 128; o["ix"] = seg["ix"] | 128; o["col"] = seg["col"];
  if (look.ok()) { o["c1"] = look.c1; o["c2"] = look.c2; o["c3"] = look.c3; o["o1"] = look.o1; o["o2"] = look.o2; o["o3"] = look.o3; }
  String msg; serializeJson(out, msg);
  stopToy(false, "the other lights were set to copy the main one");
  bool any = false;
  for (int i = 1; i < conf.lightCount; i++) any |= postOne(conf.lights[i], msg.c_str());
  sendTo(0, "{\"udpn\":{\"send\":true},\"nl\":{}}");   // ("nl": announce now, not at the next change)
  mirrorOn = any; mirrorSetMs = millis(); saveMirror();
  if (any && look.ok()) { mainLook = look; mainLookMs = millis(); mirrorRestart = true; mirFxFor = -1; }
  return any;
}
// WLED's sync also sets the others' effect clock to the main light's. If that moves it back (the main light was
// started later), an effect that has noted when its next step is due waits for that time: PS Hourglass stopped for
// days. So once the first announcement has set the clocks, the copied effect is started afresh.
// The main light's effect on each of the others: the same number, unless it's a BTL pattern (they're found by file).
void mirrorMap() {
  mirFxFor = mainLook.fx;
  mirFile = storedFileAt(0, mirFxFor);
  for (int& f : mirFx) f = mirFile.length() ? -1 : mirFxFor;
}
void mirrorLoop(uint32_t now) {
  // (a moment after the last change, so a slider being dragged sends once; not while the pad itself plays, unless
  // the lights play their own copies of a pattern)
  if (!mirrorOn || !mainLook.ok() || toyActive || (streamOn && !(storedOn && storedLocal[0])) || now - mainLookMs < 300) return;
  bool news = !mainLook.same(mirrorSent);
  if (mirFxFor != mainLook.fx) mirrorMap();
  if (!news && !mirrorRestart && !mirrorFix) return;
  mirrorSent = mainLook;
  bool restart = mirrorRestart; mirrorRestart = mirrorFix = false;
  for (int i = 1; i < conf.lightCount; i++) {
    if (lightResting(i) || (streamOn && !storedLocal[i])) continue;
    if (mirFx[i] < 0) mirFx[i] = storedFind(i, mirFile, nullptr);
    panel::FxLook l = mainLook;
    if (mirFx[i] >= 0) l.fx = mirFx[i];
    if (!news && !restart && l.fx == mainLook.fx) continue;
    char buf[280];
    if (restart) panel::payloadRestart(buf, sizeof(buf), l, -1); else panel::payloadLook(buf, sizeof(buf), l);
    lightAnswered(i, postOne(conf.lights[i], buf));
  }
}
bool noteLook() {
  JsonDocument looks; loadLooks(looks);
  JsonArray arr = looks.as<JsonArray>();
  JsonDocument one;
  if (toyActive) one["toy"] = (int)game.mode;
  else {
    if (!conf.lightCount) return false;
    String body;
    if (!getJson(conf.lights[0], "/json/state", body, 1500)) return false;
    JsonDocument want; want["bri"] = true;
    JsonObject ws = want["seg"][0].to<JsonObject>();
    want["ps"] = true; want["pl"] = true;      // and which preset / playlist it came from, if any (-1 = none)
    ws["fx"] = true; ws["pal"] = true; ws["sx"] = true; ws["ix"] = true; ws["col"] = true;
    JsonDocument s;
    if (deserializeJson(s, body, DeserializationOption::Filter(want))) return false;
    JsonVariantConst seg = s["seg"][0];
    if (seg.isNull()) return false;
    one["bri"] = s["bri"] | 128;
    one["fx"] = seg["fx"] | 0; one["pal"] = seg["pal"] | 0;
    one["sx"] = seg["sx"] | 128; one["ix"] = seg["ix"] | 128;
    one["col"] = seg["col"];
    if ((s["ps"] | -1) > 0) one["ps"] = s["ps"] | -1;
    if ((s["pl"] | -1) > 0) one["pl"] = s["pl"] | -1;
  }
  while ((int)arr.size() >= MAX_LOOKS) arr.remove(0);
  arr.add(one);
  return saveLooks(looks);
}
// Show a remembered look again on the main light (or start that toy mode)
void setToyMode(toy::Mode m, bool blink);
bool showLook(int i) {
  JsonDocument looks; loadLooks(looks);
  JsonVariantConst e = looks[i];
  if (e.isNull()) return false;
  if (!e["toy"].isNull()) { setToyMode((toy::Mode)(e["toy"] | 0), false); return true; }
  stopToy(false, "a remembered look was shown");
  JsonDocument out;
  out["on"] = true; out["bri"] = e["bri"] | 128;
  JsonObject seg = out["seg"][0].to<JsonObject>();
  seg["fx"] = e["fx"] | 0; seg["pal"] = e["pal"] | 0; seg["sx"] = e["sx"] | 128; seg["ix"] = e["ix"] | 128;
  seg["col"] = e["col"];
  String body; serializeJson(out, body);
  return postLook(body.c_str(), false);
}

// The modes the toy dial's push steps through, in the order chosen on the settings page
int orderCount() {
  if (conf.toyOrderCount) return conf.toyOrderCount;
  int n = 0; for (int m = 0; m < (int)toy::Mode::Count; m++) n += toy::offered((toy::Mode)m); return n;
}
toy::Mode orderAt(int k) {
  if (conf.toyOrderCount) return toy::usable((toy::Mode)conf.toyOrder[k % conf.toyOrderCount]);
  int n = 0;
  for (int m = 0; m < (int)toy::Mode::Count; m++) if (toy::offered((toy::Mode)m) && n++ == k) return (toy::Mode)m;
  return toy::Mode::Ball;
}
int orderIndex(toy::Mode m) { int n = orderCount(); for (int k = 0; k < n; k++) if (orderAt(k) == m) return k; return -1; }
toy::Mode nextInOrder(toy::Mode m) { int k = orderIndex(m); return orderAt(k < 0 ? 0 : (k + 1) % orderCount()); }

void setToyMode(toy::Mode m, bool blink) {
  m = toy::usable(m);
  game.setMode(m);
  saveToyMode();
  if (m == toy::Mode::Paint) memset(frame, 0, sizeof(frame));
  startToy();
  lastToyInput = millis();
  if (blink) { int k = orderIndex(m); flash(k >= 0 ? k + 1 : toy::place(m)); }   // its place in your list
}

// ---------- Music mode ----------
// On: every light of mine is told (once, in its own settings) to listen for sound sent over the network,
// then switched to a sound-reactive effect. Off: each light goes back to the effect it had.
// The sound itself comes from elsewhere: a PC app streaming what the computer plays, or a WLED light with a mic.
bool musicOn = false;
bool musicSetUp[cfg::MAX_LIGHTS] = {};           // this light's settings are known to be right (checked since boot)
int  musicPrevFx[cfg::MAX_LIGHTS] = {-1, -1, -1, -1};
int  musicCount = 0;                             // lights that joined in last time (for the settings page)
bool musicPrepare(int i) {                       // false = this light can't do it (old WLED, or unreachable)
  if (musicSetUp[i]) return true;
  String body;
  if (!getJson(conf.lights[i], "/json/cfg", body, 1500)) return false;
  panel::MusicCfg m = panel::parseMusicCfg(body.c_str());
  if (!m.supported) return false;
  if (!panel::musicReady(m)) {
    char buf[96]; panel::payloadMusicCfg(buf, sizeof(buf), m.mode);
    if (!postPath(conf.lights[i], "/json/cfg", buf, 1500)) return false;
  }
  musicSetUp[i] = true;
  return true;
}
bool setMusic(bool on, int fx) {
  char buf[64];
  if (!on) {
    for (int i = 0; i < conf.lightCount; i++) {
      if (musicPrevFx[i] >= 0) { panel::payloadFx(buf, sizeof(buf), false, musicPrevFx[i]); sendTo(i, buf); }
      musicPrevFx[i] = -1;
    }
    musicOn = false;
    return true;
  }
  stopToy(false, "WLED music effect switched on");
  musicCount = 0;
  for (int i = 0; i < conf.lightCount; i++) {
    if (!musicPrepare(i)) continue;
    if (!musicOn) {                              // remember what to go back to (not when just changing the music effect)
      panel::LightState ls; bool ok;
      if (i == 0 && live.up) { ls = st; ok = true; }
      else { String body; ok = getJson(conf.lights[i], "/json/state", body) && panel::parseState(body.c_str(), ls); }
      musicPrevFx[i] = ok ? ls.fx : -1;
    }
    snprintf(buf, sizeof(buf), "{\"on\":true,\"seg\":[{\"id\":0,\"fx\":%d}]}", fx);
    if (sendTo(i, buf)) musicCount++;
  }
  musicOn = musicCount > 0;
  return musicOn;
}

// ---------- USB keyboard: what to send, a little at a time ----------
// Keys only ever go out for a real press or turn on the pad. The settings page (Test, the pad simulator)
// can't make the pad type on the computer it's plugged into: webAct is set while a page request runs.
bool webAct = false;
#if HAS_KB
const int KB_CAP = 400;                                  // 190 typed characters = 380 (press, let go)
KbEv kbQ[KB_CAP]; int kbHead = 0, kbTail = 0;
uint32_t kbLastMs = 0;
int kbFree() { return KB_CAP - 1 - ((kbTail - kbHead + KB_CAP) % KB_CAP); }
void kbPut(const KbEv& e) { int n = (kbTail + 1) % KB_CAP; if (n == kbHead) return; kbQ[kbTail] = e; kbTail = n; }
void kbCombo(uint8_t mods, const uint8_t* keys, int count) {
  KbEv e = {}; e.mods = mods; for (int i = 0; i < count && i < 6; i++) e.keys[i] = keys[i];
  kbPut(e); KbEv up = {}; kbPut(up);
}
void kbMedia(uint16_t usage) {
  KbEv e = {}; e.media = 1; e.keys[0] = usage & 0xFF; e.keys[1] = usage >> 8;
  kbPut(e); KbEv up = {}; up.media = 1; kbPut(up);
}
void kbLoop(uint32_t now) {
  if (kbHead == kbTail || now - kbLastMs < 8) return;
  if (!usbHid.ready()) {                                 // no computer listening: don't keep it for later
    if (now - kbLastMs > 1500) { kbHead = kbTail; usbKb.releaseAll(); }
    return;
  }
  const KbEv& e = kbQ[kbHead]; kbHead = (kbHead + 1) % KB_CAP; kbLastMs = now;
  if (e.media) { uint16_t u = e.keys[0] | (e.keys[1] << 8); if (u) usbCc.press(u); else usbCc.release(); }
  else { KeyReport r = {}; r.modifiers = e.mods; memcpy(r.keys, e.keys, 6); usbKb.sendReport(&r); }
}
#endif
// A keyboard action from a key or a dial push. False (three blinks) if this pad can't be a keyboard,
// no computer is listening on the USB cable, or the text doesn't fit.
// While a game played on the keys is on (Simon, Rhythm, ...), the keys play it. A key set to a toy action
// (next toy, stop the toy, another toy) keeps that, so there's always a way out; a key set to start this
// same toy plays it too, or one colour would be missing. The game also stops by itself when left alone.
bool toyPlaysKey(int i) {
  if (!toyActive || !game.wantsKeys() || i < 0 || i >= conf.keyCount) return false;
  const cfg::Action& a = conf.key[i].press;
  if (a.a == cfg::Act::ToyNext || a.a == cfg::Act::ToyStop || a.a == cfg::Act::ToyLight) return false;
  if (a.a == cfg::Act::Toy && toy::usable((toy::Mode)(a.n >= 0 && a.n < (int)toy::Mode::Count ? a.n : 0)) != game.mode) return false;
  return true;
}
void keyToToy(int i, uint32_t now) {
  setPaused(false, false);
  game.key(i);
  lastToyInput = now; toyInputs++; lastInputMs = now;
}

bool runKeyboard(const cfg::Action& a) {
  if (webAct) return false;
#if HAS_KB
  if (kbHead == kbTail && !usbHid.ready()) { flash(3); return false; }
  if (kbHead == kbTail) kbLastMs = millis() - 8;
  if (a.a == cfg::Act::Keys) {
    cfg::KeyCombo k;
    if (!cfg::parseKeys(a.text, k) || kbFree() < 2) { flash(3); return false; }
    kbCombo(k.mods, k.keys, k.count);
    return true;
  }
  if (a.a == cfg::Act::Media) {
    uint16_t u = cfg::mediaUsage(a.text);
    if (!u || kbFree() < 2) { flash(3); return false; }
    kbMedia(u);
    return true;
  }
  if ((int)strlen(a.body) * 2 > kbFree()) { flash(3); return false; }
  for (const char* p = a.body; *p; p++) {
    uint8_t u; bool sh;
    if (*p == '\r' || !cfg::asciiKey(*p, u, sh)) continue;   // what a US keyboard can't type is left out
    kbCombo(sh ? cfg::MOD_SHIFT : 0, &u, 1);
  }
  return true;
#else
  flash(3);
  return false;
#endif
}

// ---------- Web addresses, called in the background ----------
// Shelly plugs and the like. A key can call several, and "All WLED lights" can include them. Calling them
// one after another in loop() would hold up the dials for seconds when one is unplugged, so a small task
// calls them from a queue. A failure is counted, and loop() blinks the LED three times for it.
void urlTaskFn(void*) {
  WiFiClient c;
  UrlJob j;
  for (;;) {
    if (xQueueReceive(urlQ, &j, portMAX_DELAY) != pdTRUE) continue;
    int code = -1;
    // A Shelly dozing on Wi-Fi can take over a second to pick up the first call after a quiet spell (seen: the
    // pad's 0.8 s wait missed most presses, and only mashing the key got through). So wait up to 2.5 s, and if
    // it never connected, try once more: nothing was sent, so a toggle can't happen twice.
    for (int attempt = 0; attempt < 2 && WiFi.status() == WL_CONNECTED; attempt++) {
      HTTPClient http;
      http.setConnectTimeout(2500); http.setTimeout(2500);
      if (http.begin(c, j.url)) { code = http.GET(); http.end(); }
      if (code != HTTPC_ERROR_CONNECTION_REFUSED) break;       // (the client's word for "couldn't connect")
      vTaskDelay(pdMS_TO_TICKS(300));
    }
    Serial.printf("-> %s %d\n", j.url, code);
    if (code < 200 || code >= 300) urlFails++;
  }
}
// Puts every web address in a list on the queue. False if none could be (not on Wi-Fi, none there, queue full).
bool queueUrls(const char* list) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (!urlQ) {
    urlQ = xQueueCreate(16, sizeof(UrlJob));
    if (!urlQ) return false;
    if (xTaskCreate(urlTaskFn, "urls", 6144, nullptr, 1, nullptr) != pdPASS) { vQueueDelete(urlQ); urlQ = nullptr; return false; }
  }
  int sent = 0;
  cfg::eachUrl(list, [&](const char* b, size_t len) {
    UrlJob j; size_t at = 0;
    if (!cfg::hasScheme(b, len)) { memcpy(j.url, "http://", 7); at = 7; }     // the short form: put http:// back
    size_t k = len < sizeof(j.url) - 1 - at ? len : sizeof(j.url) - 1 - at;
    memcpy(j.url + at, b, k); j.url[at + k] = 0;
    if (xQueueSend(urlQ, &j, 0) == pdTRUE) sent++; else urlFails++;
  });
  return sent > 0;
}



// "All WLED lights" on or off: the other lights too, when that's switched on in Settings.
void otherLights(bool on) {
  if (conf.otherWithAll) queueUrls(on ? conf.otherOn : conf.otherOff);
}

// ---------- Actions ----------
// cycle: this control's memory for Cycle actions. Returns true if the command went out.
bool runAction(const cfg::Action& a, int* cycle) {
  using cfg::Act;
  char buf[260];
  cfg::Target to;
  if (cfg::actIsKeyboard(a.a)) return runKeyboard(a);     // nothing to do with the lights: leaves them as they are
  if (paused && a.a != Act::Pause && a.a != Act::None) setPaused(false, false);   // anything else resumes first
  // picking another look ends music mode without putting the old effect back over it
  if (streamOn && (a.a == Act::Preset || a.a == Act::Cycle || a.a == Act::Effect || a.a == Act::EffectNext || a.a == Act::EffectPrev ||
                   a.a == Act::Toy || a.a == Act::ToyNext || a.a == Act::Json || a.a == Act::Color || a.a == Act::Palette || a.a == Act::Music ||
                   a.a == Act::BtlMusic || a.a == Act::ToyStop || a.a == Act::Mirror || a.a == Act::AllOff || a.a == Act::AllToggle || a.a == Act::Sleep))
    stopStream(false, "a key picked another look");
  if (musicOn && (a.a == Act::Preset || a.a == Act::Cycle || a.a == Act::Effect || a.a == Act::EffectNext || a.a == Act::EffectPrev ||
                  a.a == Act::Toy || a.a == Act::ToyNext || a.a == Act::Json || a.a == Act::BtlMusic)) {
    musicOn = false;
    for (int i = 0; i < cfg::MAX_LIGHTS; i++) musicPrevFx[i] = -1;
  }
  switch (a.a) {
    case Act::None: return true;
    case Act::Pause: setPaused(!paused, true); return true;
    case Act::Note: { bool ok = noteLook(); flash(ok ? 3 : 1); return ok; }   // 3 blinks = noted
    case Act::Aim:
      if (conf.lightCount < 2) { flash(3); return false; }
      setAim(panel::nextAim(aim, conf.lightCount)); return true;
    case Act::AimLight:
      if (a.n > conf.lightCount || (a.n > 0 && conf.lightCount < 2)) { flash(3); return false; }
      setAim(a.n <= 0 ? -1 : a.n - 1); return true;
    case Act::Mirror: { bool on = !mirrorOn; bool ok = setMirror(on); flash(!ok ? 3 : on ? 2 : 1); return ok; }
    case Act::Music: {                          // press again to go back to what was showing
      bool on = !musicOn;
      bool ok = setMusic(on, a.n > 0 ? a.n : 132);
      flash(!ok ? 3 : on ? 2 : 1);
      return ok;
    }
    case Act::BtlMusic: {                       // the lights follow the BTL Music app; press again to go back
      bool showing = toyActive && (game.mode == toy::Mode::Music || game.mode == toy::Mode::MusicBars);
      if (showing) { stopToy(true, "BTL Music off"); flash(1); return true; }   // 1 blink = off, back to what was showing
      // Not heard from the app in the last 3 s (it isn't running, or is on another network): say so, start nothing
      if (!musicSeenMs || millis() - musicSeenMs > 3000) { flash(3); return false; }
      setToyMode(a.n == (int)toy::Mode::MusicBars ? toy::Mode::MusicBars : toy::Mode::Music, true);
      flash(2);                                // 2 blinks = on
      return true;
    }
    case Act::Toy:     setToyMode((toy::Mode)(a.n >= 0 && a.n < (int)toy::Mode::Count ? a.n : 0), true); return true;
    case Act::ToyNext: setToyMode(toyActive ? nextInOrder(game.mode) : game.mode, true); return true;   // the first push starts the toy where it was left
    case Act::PatNext: if (storedNext()) return true; flash(3); return false;
    case Act::PatPlay: if (a.text[0] && storedPlay(String(a.text))) return true; flash(3); return false;   // that one, by name
    case Act::ToyStop: stopToy(true, "stop-toy action"); flash(1); return true;
    case Act::ToyLight: setToyTarget(cfg::nextTarget(curTarget(), conf.lightCount), true); return true;
    case Act::Sleep: {
      bool on = !(sleepUntilMs && (int32_t)(sleepUntilMs - millis()) > 0);   // press again to cancel
      cfg::sleepBody(buf, sizeof(buf), a.n, on);
      bool ok = postEverywhere(buf);
      if (ok) { sleepUntilMs = on ? millis() + (uint32_t)constrain(a.n, 1, 255) * 60000UL : 0; if (!sleepUntilMs && on) sleepUntilMs = 1; }
      flash(on ? 2 : 1);
      return ok;
    }
    case Act::AllToggle: {
      stopToy(false, "a key or push: all lights on/off");
      refreshState();
      bool on = !st.on;
      snprintf(buf, sizeof(buf), "{\"on\":%s}", on ? "true" : "false");
      bool ok = postEverywhere(buf);
      if (ok) st.on = on;
      if (!on) offAgainMs = millis() + 2000;
      otherLights(on);
      return ok;
    }
    case Act::LightToggle: {
      bool ok = postOne(a.text, "{\"on\":\"t\"}");
      if (!ok) flash(3);
      return ok;
    }
    case Act::Cycle: {
      int next = cfg::cycleNext(a.text, cycle ? *cycle : 0);
      if (next < 0) return false;
      if (cycle) *cycle = next;
      stopToy(false, "a key or push: cycle action");
      panel::payloadPreset(buf, sizeof(buf), next);
      return postLook(buf, true);
    }
    case Act::Url: {
      if (strcmp(a.text2, "POST") != 0) {        // GET: every address in the list, in the background
        bool ok = queueUrls(a.text) | queueUrls(a.body);
        if (!ok) flash(3);
        return ok;
      }
      if (WiFi.status() != WL_CONNECTED || strncmp(a.text, "http", 4) != 0) { flash(3); return false; }
      HTTPClient http;
      http.setConnectTimeout(600); http.setTimeout(1500);
      if (!http.begin(wifiClient, a.text)) { flash(3); return false; }
      int code = (strcmp(a.text2, "POST") == 0) ? http.POST((uint8_t*)a.body, strlen(a.body)) : http.GET();
      http.end();
      Serial.printf("-> %s %d\n", a.text, code);
      if (code < 200 || code >= 300) { flash(3); return false; }
      return true;
    }
    default:
      if (a.a == Act::EffectNext || a.a == Act::EffectPrev) {   // the next one that doesn't flash
        int f = fxNextSafe(a.a == Act::EffectNext ? 1 : -1);
        if (f >= 0) {
          snprintf(buf, sizeof(buf), "{\"seg\":{\"fx\":%d}}", f);
          st.fx = f; fxSetMs = millis();
          stopToy(false, "a key or push: light action");
          return postMine(buf);
        }
      }
      if (a.a == Act::AllOn || a.a == Act::AllOff) otherLights(a.a == Act::AllOn);
      if (!cfg::wledBody(a, buf, sizeof(buf), to)) { flash(3); return false; }
      if (a.a != Act::Brightness && a.a != Act::SavePreset) stopToy(false, "a key or push: light action");
      if (a.a == Act::Brightness) st.bri = a.n;
      if (a.a == Act::AllOff) offAgainMs = millis() + 2000;
      if (a.a == Act::Preset && to != cfg::Target::Everywhere) return postLook(buf, true);
      return to == cfg::Target::Everywhere ? postEverywhere(buf) : postMine(buf);
  }
}

// ---------- Inputs ----------
void setupInputs() {
  for (int i = 0; i < 2; i++) {
    enc[i].a = conf.dial[i].a; enc[i].b = conf.dial[i].b;
    if (enc[i].a >= 0 && enc[i].b >= 0) { pinMode(enc[i].a, INPUT_PULLUP); pinMode(enc[i].b, INPUT_PULLUP); }
    if (conf.dial[i].sw >= 0) pinMode(conf.dial[i].sw, INPUT_PULLUP);
  }
  for (int i = 0; i < conf.keyCount; i++) if (conf.key[i].pin >= 0) pinMode(conf.key[i].pin, INPUT_PULLUP);
  delay(5);
  for (int i = 0; i < 2; i++) {
    if (enc[i].a < 0 || enc[i].b < 0) continue;
    enc[i].dc.state = (digitalRead(enc[i].a) << 1) | digitalRead(enc[i].b);
    attachInterruptArg(digitalPinToInterrupt(enc[i].a), encISR, &enc[i], CHANGE);
    attachInterruptArg(digitalPinToInterrupt(enc[i].b), encISR, &enc[i], CHANGE);
  }
  // Wiring checker watches every usable pin (unassigned ones get a pull-up too)
  watchCount = 0;
  auto addWatch = [](int8_t g) {
    if (watchCount >= 24 || g == conf.led || g == conf.batPin) return;   // no pull-up on the battery pin: it would shift the reading
    bool assigned = false;
    for (int i = 0; i < 2; i++) if (conf.dial[i].a == g || conf.dial[i].b == g || conf.dial[i].sw == g) assigned = true;
    for (int i = 0; i < conf.keyCount; i++) if (conf.key[i].pin == g) assigned = true;
    if (!assigned) pinMode(g, INPUT_PULLUP);
    watch[watchCount++] = {g, (uint8_t)digitalRead(g), 0};
  };
  for (int i = 0; i < BOARD.okCount; i++) addWatch(BOARD.okPins[i]);
  for (int i = 0; i < BOARD.warnCount; i++) addWatch(BOARD.warnPins[i]);
}

void handleDials(uint32_t now) {
  for (int i = 0; i < 2; i++) {
    int16_t c = enc[i].take(), w = webClicks[i];   // the real dial, and turns from the settings page
    webClicks[i] = 0;
    if (!c && !w) continue;
    if (conf.dial[i].rev) { c = -c; w = -w; }
    // a fast spin of the real dial counts extra; the mouse wheel's own speed already says how fast
    int steps = (c ? panel::accelSteps(c, now - lastTurnMs[i]) : 0) + w;
    lastTurnMs[i] = now; lastInputMs = now;
    if (int w2 = streamDialOf(i)) {          // a played pattern on the page has this dial
      int16_t& acc = w2 == 1 ? streamTurn : streamTurn2;
      acc = (int16_t)panel::clampInt(acc + steps, -200, 200);
      continue;
    }
    if (dialPlaysToy(i)) {                   // the second player / extra toy setting
      setPaused(false, false); game.input2(steps); lastToyInput = now; toyInputs++;
      continue;
    }
    switch (conf.dial[i].role) {
      case cfg::Role::Brightness:
        // dimming stops at the lowest level you can still see (set on the settings page); only a push turns
        // the lights off. If the light is already below that (set in the WLED app), turning down doesn't jump it up.
      { int lo = conf.briMin; if (steps < 0 && st.bri < lo) lo = st.bri;
        st.bri = panel::clampInt(st.bri + steps * (st.bri <= BRI_FINE_BELOW ? 3 : BRI_STEP), lo, 255); }
        st.on = true; briDirty = true; break;
      case cfg::Role::Speed:
        st.speed = panel::clampInt(st.speed + steps * SPEED_STEP, 0, 255); speedDirty = true; break;
      case cfg::Role::Toy:
        if (toyActive) { setPaused(false, false); game.input(steps); lastToyInput = now; toyInputs++; break; }
        // the toy is off (a push starts it): turning shifts the colour of what's showing
        if (!streamOn) {                       // a WLED look: start from its own colour, read once
          if (!hueBaseMs || now - hueBaseMs > 15000) {
            hueSet(0);
            for (int k = 0; k < conf.lightCount; k++) {
              if (!targeted(k)) continue;
              String body; JsonDocument d;
              if (getJson(conf.lights[k], "/json/state", body) && !deserializeJson(d, body)) {
                JsonVariantConst col = d["seg"][0]["col"][0];
                for (int q = 0; q < 3; q++) hueBase[q] = (uint8_t)(col[q] | (q == 0 ? 255 : 0));
                int hi = max(hueBase[0], max(hueBase[1], hueBase[2])), lo = min(hueBase[0], min(hueBase[1], hueBase[2]));
                if (hi - lo < 40) { hueBase[0] = 255; hueBase[1] = 0; hueBase[2] = 0; }   // white or grey has no colour to turn: start from red
              }
              break;
            }
          }
          hueBaseMs = now; hueDirty = true;
        }
        hueSet((uint8_t)(hueShift + steps * 6));
        break;
      case cfg::Role::Effect:
      case cfg::Role::Palette:
        pendingSteps[i] = panel::clampInt(pendingSteps[i] + c, -10, 10); break;
      case cfg::Role::Intensity: case cfg::Role::Custom1: case cfg::Role::Custom2: case cfg::Role::Custom3:
        sliderSteps[i] = panel::clampInt(sliderSteps[i] + steps, -64, 64); break;
      case cfg::Role::Volume: {                // the computer's volume: only the real dial, never turns from the page
#if HAS_KB
        int real = panel::clampInt(steps - w, -12, 12);
        if (real && usbHid.ready()) {
          if (kbHead == kbTail) kbLastMs = now - 8;
          for (int k = 0; k < abs(real) && kbFree() >= 2; k++) kbMedia(real > 0 ? 0xE9 : 0xEA);
        }
#endif
        break; }
      default: break;
    }
  }
}

// Key i was pressed n times quickly: 1 = its normal press action, 2-5 = that extra click action if it has one
// (a count with nothing set does nothing, so a miscount never fires the wrong thing).
// Key i's "and also" actions, in order, after its press (or hold). From the page (fromWeb), keyboard ones are
// skipped: they only run from a real press on the pad.
void runAlso(int i, bool hold, bool fromWeb) {
  for (int j = 0; j < conf.clickCount; j++) {
    const cfg::Clicks& e = conf.clicks[j];
    if (e.key != i || e.n != (hold ? 0 : 1)) continue;
    if (fromWeb && cfg::actIsKeyboard(e.act.a)) continue;
    runAction(e.act, &clickCycle[j]);
  }
}
void runClicks(int i, uint8_t n) {
  if (n <= 1) { runAction(conf.key[i].press, &cycleState[2 + i][0]); runAlso(i, false, false); return; }
  const cfg::Clicks* e = cfg::clicksFor(conf, i, n);
  if (e) runAction(e->act, &clickCycle[e - conf.clicks]);
}

void handleButtons(uint32_t now) {
  using panel::Press;
  // Factory reset: both dial buttons held 10 s
  bool b0 = conf.dial[0].sw >= 0 && digitalRead(conf.dial[0].sw) == LOW;
  bool b1 = conf.dial[1].sw >= 0 && digitalRead(conf.dial[1].sw) == LOW;
  if (b0 && b1) { if (!bothHeldSince) bothHeldSince = now; else if (now - bothHeldSince > RESET_HOLD_MS) factoryReset(); }
  else bothHeldSince = 0;

  for (int i = 0; i < 2; i++) {
    if (conf.dial[i].sw < 0) continue;
    // a single push held back to see if it became a double-click: no second push came, so do it now
    if (pendingPushMs[i] && now - pendingPushMs[i] >= DOUBLE_CLICK_MS) {
      pendingPushMs[i] = 0;
      if (streamDialOf(i) == 2) streamTap2 = true;          // a played pattern's second dial: the press is the pattern's
      else if (dialPlaysToy(i) && game.hasAlt()) {  // one click while it plays the toy: switch its job (e.g. eraser <-> trail)
        game.alt2 = !game.alt2;
        flash(game.alt2 ? 2 : 1);
      } else runAction(conf.dial[i].push, &cycleState[i][0]);
    }
    Press p = dialBtn[i].update(digitalRead(conf.dial[i].sw), now, DIAL_HOLD_MS);
    if (p == Press::None || bothHeldSince) continue;
    // a push while turning is usually an accident
    bool turned = lastTurnMs[i] && (int32_t)(lastTurnMs[i] - (dialBtn[i].downAt - PRESS_GUARD_MS)) >= 0;
    if (turned) continue;
    // Toy dial quick pushes (settings): by default 1 = next mode, 2 = next light, 3 = back to the first mode.
    // Each push still steps to the next mode right away, so stepping never waits; when a double or triple
    // push completes, the earlier pushes of that burst are undone first.
    int lightN = conf.toyLightClicks, resetN = conf.toyResetClicks, maxN = max(lightN, resetN);
    if (p == Press::Short && conf.dial[i].role == cfg::Role::Toy && conf.dial[i].push.a == cfg::Act::ToyNext && maxN >= 2) {
      toyClicks = (toyClicks && now - toyClickMs < MULTI_CLICK_MS && toyClicks < maxN) ? toyClicks + 1 : 1;
      toyClickMs = now;
      if (toyClicks == 1) { burstMode = game.mode; burstTarget = toyTarget; }
      if (toyClicks >= 2 && (toyClicks == lightN || toyClicks == resetN)) {
        setPaused(false, false);
        if (toyTarget != burstTarget) setToyTarget(burstTarget, false);
        if (toyClicks == lightN) {             // play on the next light (or all), in the mode you were in
          if (game.mode != burstMode) setToyMode(burstMode, false);
          setToyTarget(cfg::nextTarget(burstTarget, conf.lightCount), true);
        } else {                               // back to the first mode in your list, started fresh
          game.place(game.center());
          setToyMode(orderAt(0), false);
          memset(frame, 0, sizeof(frame));
          flash(4);                            // 4 quick blinks = reset
        }
        lastInputMs = now;
        continue;
      }
    }
    // While the toy plays, double-click the other dial to switch it between the toy and its normal job
    if (p == Press::Short && dualActive(i)) {
      if (pendingPushMs[i]) {
        pendingPushMs[i] = 0;
        dualOff = !dualOff;
        flash(dualOff ? 1 : 2);                // 1 blink = back to its normal job, 2 = playing the toy
      } else pendingPushMs[i] = now ? now : 1;
      lastInputMs = now;
      continue;
    }
    bool hold = (p == Press::Long && conf.dial[i].hold.a != cfg::Act::None);
    if (p == Press::Long && !hold && conf.dial[i].push.a == cfg::Act::Aim) { aimShowStart(&dialBtn[i]); lastInputMs = now; continue; }   // held: show which light
    runAction(hold ? conf.dial[i].hold : conf.dial[i].push, &cycleState[i][hold ? 1 : 0]);
    lastInputMs = now;
  }
  for (int i = 0; i < conf.keyCount; i++) {
    if (conf.key[i].pin < 0) continue;
    bool wasUp = keyBtn[i].stable;
    Press p = keyBtn[i].update(digitalRead(conf.key[i].pin), now, KEY_HOLD_MS);
    // A game played on the keys: the key going down is a move, at once, and the key's own action waits
    if (wasUp && !keyBtn[i].stable && toyPlaysKey(i)) {
      keyToToy(i, now);
      keyBtn[i].longFired = true;              // nothing more when it's let go or held
      keyClicks[i].cancel();
      continue;
    }
    // A run of quick presses on a key with extra click actions ended (no new press within the double-click time)
    if (uint8_t n = keyClicks[i].poll(now, !keyBtn[i].stable, DOUBLE_CLICK_MS)) { runClicks(i, n); lastInputMs = now; }
    // Saving a preset is guarded so a leaned-on key can't overwrite one: by default it only works
    // while Dial 1 is pushed in. Dial 1 is then a "shift" key, so its own push/hold action is skipped.
    bool dial1Down = conf.dial[0].sw >= 0 && !dialBtn[0].stable;
    if (conf.presetSave == 1 && dial1Down && !keyBtn[i].stable && conf.key[i].hold.a == cfg::Act::SavePreset)
      dialBtn[0].longFired = true;
    if (p == Press::None) continue;
    // "Which light" held + this key: aim at that light (key 1 = light 1; a key past the last light = all)
    if (panel::Button* hb = aimHeld(); hb && hb != &keyBtn[i]) {
      hb->longFired = true;                    // that key's own release mustn't also step to the next light
      if (!aimShowBtn) aimShowBtn = hb;        // and it now shows the pick until it's let go
      setAim(panel::aimForKey(i, conf.lightCount));
      keyBtn[i].longFired = true;
      lastInputMs = now;
      continue;
    }
    bool hold = (p == Press::Long && conf.key[i].hold.a != cfg::Act::None);
    if (p == Press::Long && !hold && conf.key[i].press.a == cfg::Act::Aim) { aimShowStart(&keyBtn[i]); lastInputMs = now; continue; }   // held: show which light
    if (hold && conf.key[i].hold.a == cfg::Act::SavePreset &&
        !(conf.presetSave == 2 || (conf.presetSave == 1 && dial1Down))) hold = false;   // not allowed: do the press action
    if (hold) keyClicks[i].cancel();           // a hold ends any run of quick presses: it's its own action
    else {
      // A press: on a key with extra click actions, count it and act once the run is over (or at its highest
      // count); every other key gets most = 1 and acts at once, exactly as before.
      uint8_t n = keyClicks[i].click(now, cfg::maxClicksFor(conf, i));
      if (n) runClicks(i, n);
      lastInputMs = now;
      continue;
    }
    const cfg::Action& a = conf.key[i].hold;
    bool ok = runAction(a, &cycleState[2 + i][1]);
    if (ok && a.a == cfg::Act::SavePreset) flash(2);
    runAlso(i, true, false);
    lastInputMs = now;
  }
}

void sendPending(uint32_t now) {
  if (now - lastSendMs < (live.up ? 30u : 60u)) return;     // the live link can keep up with faster turning
  char buf[64];
  if (briDirty)   { panel::payloadBrightness(buf, sizeof(buf), st.bri); postMine(buf); briDirty = false; }
  if (speedDirty) { panel::payloadSpeed(buf, sizeof(buf), true, st.speed); postMine(buf); speedDirty = false; }
  if (hueDirty) {
    uint8_t c[3] = { hueBase[0], hueBase[1], hueBase[2] };
    hueApply(c, 1);                                 // (no shift = the colour as it was)
    snprintf(buf, sizeof(buf), "{\"seg\":{\"col\":[[%d,%d,%d]]}}", c[0], c[1], c[2]); postMine(buf); hueDirty = false;
  }
  // effect-setting dials: the turns so far in one message, relative ("~16"), so the pad never needs
  // to know the setting's current value. The custom settings wrap ("w~") so a colour-mode dial can
  // go round and round; intensity just stops at the ends.
  for (int i = 0; i < 2; i++) {
    if (!sliderSteps[i] || !cfg::roleIsSlider(conf.dial[i].role)) { sliderSteps[i] = 0; continue; }
    cfg::Role r = conf.dial[i].role;
    int per = conf.dial[i].step ? conf.dial[i].step : cfg::sliderAutoStep(r);
    int d = panel::clampInt(sliderSteps[i] * per, -255, 255);
    sliderSteps[i] = 0;
    snprintf(buf, sizeof(buf), "{\"seg\":{\"%s\":\"%s~%d\"}}", cfg::roleId(r), r == cfg::Role::Intensity ? "" : "w", d);
    stopToy(false, "an effect-setting dial was turned");
    postMine(buf);
  }
  for (int i = 0; i < 2; i++) {
    if (!pendingSteps[i]) continue;
    bool fwd = pendingSteps[i] > 0;
    const char* key = conf.dial[i].role == cfg::Role::Palette ? "pal" : "fx";
    int f = conf.dial[i].role == cfg::Role::Effect ? fxNextSafe(fwd ? 1 : -1) : -1;   // effects: step over the flashing ones
    if (f >= 0) { snprintf(buf, sizeof(buf), "{\"seg\":{\"fx\":%d}}", f); st.fx = f; fxSetMs = millis(); }
    else snprintf(buf, sizeof(buf), "{\"seg\":{\"%s\":\"%s\"}}", key, fwd ? "~" : "~-");
    stopToy(false, "the effect/palette dial was turned");
    postMine(buf);
    pendingSteps[i] += fwd ? -1 : 1;           // one step per send, so fast turns don't flood WLED
  }
  lastSendMs = millis();
}

void watchPins() {
  for (int i = 0; i < watchCount; i++) {
    uint8_t v = digitalRead(watch[i].g);
    if (v != watch[i].v) { watch[i].v = v; watch[i].changes++; }
  }
}

// ---------- Wi-Fi setup over USB (Improv) ----------
improv::Parser improvParser;
bool inPortal = false;
void improvSend(const uint8_t* b, int n) { Serial.write(b, n); Serial.write('\n'); Serial.flush(); }
void improvState(improv::State s) { uint8_t b[16]; improvSend(b, improv::stateFrame(b, s)); }
void improvError(improv::Error e) { uint8_t b[16]; improvSend(b, improv::errorFrame(b, e)); }
void improvUrl(uint8_t cmd) {
  String url = "http://" + WiFi.localIP().toString() + "/";
  const char* s[] = {url.c_str()};
  uint8_t b[128]; improvSend(b, improv::resultFrame(b, cmd, s, 1));
}
void improvHandle(const improv::Command& c) {
  uint8_t b[300];
  switch (c.cmd) {
    case improv::CMD_STATE:
      if (!inPortal && WiFi.status() == WL_CONNECTED) { improvState(improv::PROVISIONED); improvUrl(improv::CMD_STATE); }
      else improvState(improv::READY);
      break;
    case improv::CMD_INFO: {
      const char* s[] = {FW_NAME, FW_VERSION, CHIP_NAME, devName.c_str()};
      improvSend(b, improv::resultFrame(b, improv::CMD_INFO, s, 4));
      break;
    }
    case improv::CMD_SCAN: {
      int n = WiFi.scanNetworks();
      for (int i = 0; i < n && i < 20; i++) {
        String ssid = WiFi.SSID(i), rssi = String(WiFi.RSSI(i));
        const char* s[] = {ssid.c_str(), rssi.c_str(), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "NO" : "YES"};
        improvSend(b, improv::resultFrame(b, improv::CMD_SCAN, s, 3));
      }
      improvSend(b, improv::resultFrame(b, improv::CMD_SCAN, nullptr, 0));
      break;
    }
    case improv::CMD_WIFI: {
      improvState(improv::PROVISIONING);
      WiFi.disconnect();
      WiFi.mode(inPortal ? WIFI_AP_STA : WIFI_STA);
      WiFi.begin(c.ssid, c.pass);
      applyTxPower();
      uint32_t t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { delay(100); led(((millis() / 100) % 2) == 0); }
      if (WiFi.status() == WL_CONNECTED) {
        Preferences p; p.begin("btl", true); String hosts = p.getString("hosts", ""); p.end();
        setup_portal::save(c.ssid, c.pass, hosts);
        improvState(improv::PROVISIONED);
        improvUrl(improv::CMD_WIFI);
        delay(800);
        ESP.restart();                          // come back up normally on the new network
      } else {
        improvError(improv::ERR_UNABLE_TO_CONNECT);
        improvState(improv::READY);
      }
      break;
    }
    default: improvError(improv::ERR_UNKNOWN_RPC);
  }
}
void improvLoop() {
  while (Serial.available()) {
    improv::Command c;
    int r = improvParser.feed((uint8_t)Serial.read(), c);
    if (r == 1) improvHandle(c);
    else if (r == -1) improvError(improv::ERR_INVALID_RPC);
  }
}

// ---------- Web settings page ----------
bool authed() {
  lastWebMs = millis();
  if (!conf.pagePass[0]) return true;
  if (server.authenticate("btl", conf.pagePass)) return true;
  server.requestAuthentication();
  return false;
}
void sendJson(JsonDocument& doc, int code = 200) {
  String out; serializeJson(doc, out);
  server.send(code, "application/json", out);
}
void sendOk(bool ok, const char* err = nullptr, bool restart = false) {
  JsonDocument d; d["ok"] = ok; if (err) d["err"] = err; if (restart) d["restart"] = true;
  sendJson(d);
}
String lightsCsv() {
  String csv; for (int i = 0; i < conf.lightCount; i++) { if (i) csv += ","; csv += conf.lights[i]; }
  return csv;
}

// Half-step dials rest alternately at "both contacts open" and "both closed", one click apart.
// Once a dial has come to rest in both places (twice each), it's one of those: count the clicks
// that end on "closed" too, and remember it. A dial that always rests closed already works.
// It also corrects itself: a dial marked half-step that keeps coming to rest only at "open"
// (6 times, never at "closed") is a normal dial that was misjudged, e.g. on a loose ground wire.
void checkDialType(uint32_t now) {
  for (int i = 0; i < 2; i++) {
    Enc& e = enc[i];
    if (e.a < 0) continue;
    uint32_t edge = e.lastEdgeMs;
    if (!edge || edge == e.restSeen || now - edge < 400) continue;
    e.restSeen = edge;
    if (e.dc.state == 0 && e.zeroRests < 9) e.zeroRests++;
    if (e.dc.state == 3 && e.openRests < 9) e.openRests++;
    bool half = e.dc.half;
    if (!half && e.zeroRests >= 2 && e.openRests >= 2) half = true;
    else if (half && e.zeroRests == 0 && e.openRests >= 6) half = false;
    if (half != e.dc.half) {
      e.dc.half = half;
      Preferences p; p.begin("btl", false); p.putBool(i ? "half1" : "half0", half); p.end();
      Serial.printf("Dial %d: %s\n", i + 1, half ? "half-step dial, counting every click" : "normal dial");
    }
  }
}

// Checks and installs run in their own task so the dials, keys and settings page keep working
void updTaskFn(void*) {
  if (updJob == 2) {
    if (upd.run(BOARD_ID)) { delay(2500); ESP.restart(); }   // let the page see "done" first
  } else {
    bool ok = upd.check(FW_VERSION);
    nextUpdCheckMs = millis() + (ok ? 24UL : 1UL) * 3600000UL;   // daily; an hour after a failed look
  }
  updJob = 0;
  updTask = nullptr;
  vTaskDelete(NULL);
}
bool updNoMemory = false;                        // the last startUpd couldn't start its task
const char* updWhyNot() {
  if (updTask) return "Already busy, try again in a moment";
  if (WiFi.status() != WL_CONNECTED) return "The pad isn't online";
  if (updNoMemory && storedOn) return "The pad can't check while a pattern plays: stop it, then check again";
  return "The pad is short of memory right now: try again in a moment";
}
bool startUpd(uint8_t job) {
  updNoMemory = false;
  if (updTask || WiFi.status() != WL_CONNECTED) return false;
  if (job == 2) {
    stopToy(false, "firmware update");
    if (streamOn || storedOn) stopStream(false, "firmware update");   // a stored pattern's memory is needed for the download
  }
  upd.patternPlaying = storedOn;
  updJob = job;
  if (xTaskCreate(updTaskFn, "update", 16384, nullptr, 1, &updTask) != pdPASS) { updTask = nullptr; updJob = 0; updNoMemory = true; return false; }
  return true;
}

// Besides btl-macropad-xxxx.local, every pad also answers to plain btl-macropad.local, so the install
// page's "Open my pad" button works without knowing the 4 letters (with two pads, use the letters).
uint32_t genericIp = 0;
void genericName() {
  uint32_t ip = (uint32_t)WiFi.localIP();
  if (!ip || ip == genericIp) return;
  if (genericIp) mdns_delegate_hostname_remove("btl-macropad");
  mdns_ip_addr_t a = {};
  a.addr.type = ESP_IPADDR_TYPE_V4;
  a.addr.u_addr.ip4.addr = ip;
  a.next = nullptr;
  if (mdns_delegate_hostname_add("btl-macropad", &a) == ESP_OK) genericIp = ip;
}

void setupWeb() {
  server.on("/", HTTP_GET, []() { if (!authed()) return; 
    server.sendHeader("Content-Encoding", "gzip");   // the page is stored packed; the browser unpacks it
    server.send_P(200, "text/html", (const char*)WEB_PAGE_GZ, WEB_PAGE_GZ_LEN); });

  server.on("/api/meta", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d;
    d["board"] = BOARD.id; d["boardName"] = BOARD.name;
    JsonArray ok = d["ok"].to<JsonArray>();   for (int i = 0; i < BOARD.okCount; i++) ok.add(BOARD.okPins[i]);
    JsonArray w = d["warn"].to<JsonArray>();  for (int i = 0; i < BOARD.warnCount; i++) w.add(BOARD.warnPins[i]);
    d["maxKeys"] = cfg::MAX_KEYS;
    d["maxClicks"] = cfg::MAX_CLICKS;
    d["kb"] = (bool)HAS_KB;                   // this pad can be a USB keyboard
    d["sleep"] = (bool)HAS_SLEEP;             // this pad can sleep when idle (battery pads)
    sendJson(d);
  });

  server.on("/api/config", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d; cfg::toJson(conf, d); sendJson(d);
  });

  server.on("/api/config", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Couldn't read the settings"); return; }
    cfg::Config& next = confScratch;
    next = conf;
    cfg::fromJson(d, next);
    char err[96];
    if (!cfg::validate(next, BOARD, err, sizeof(err)) || !cfg::noHttps(next, err, sizeof(err))) { sendOk(false, err); return; }
    bool restart = cfg::pinsChanged(conf, next);
    bool mainChanged = strcmp(conf.lights[0], next.lights[0]) != 0 || conf.lightCount != next.lightCount;
    conf = next;
    if (!saveConfig()) { sendOk(false, "Couldn't save to memory"); return; }
    conf.toyMode = (uint8_t)toy::usable((toy::Mode)conf.toyMode);
    game.mode = (toy::Mode)conf.toyMode; saveToyMode();
    if (mainChanged) { live.c.stop(); live.up = false; live.lastTry = 0; }
    txBoost = false;
    applyTxPower();
    readLedCounts();
    aim = panel::cleanAim(aim, conf.lightCount);
    { bool was = toyActive; stopToy(true, "settings saved");                 // move the toy to the chosen light(s), but don't start it
      toyTarget = cfg::validTarget(conf.toyTarget, conf.lightCount); saveToyTarget();
      if (was) startToy(); }
    sendOk(true, nullptr, restart);
    if (restart) { delay(600); ESP.restart(); }
  });

  server.on("/api/test", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad action"); return; }
    cfg::Action a; cfg::actionFromJson(d.as<JsonVariantConst>(), a);
    if (cfg::actIsKeyboard(a.a)) { sendOk(false, "Keyboard actions only run from a real press on the pad"); return; }
    static int testCycle = 0;
    bool ok = runAction(a, &testCycle);
    sendOk(ok, ok ? nullptr : "The light or address didn't answer");
  });

  // Play from the settings page: a mouse wheel or touch drag turns a dial, a click pushes one.
  // Works on a pad with no dials wired yet.
  server.on("/api/turn", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    int i = d["d"] | 0, n = d["n"] | 0;
    if (i < 0 || i > 1) { sendOk(false, "No such dial"); return; }
    if (n > 60) n = 60;
    if (n < -60) n = -60;
    webClicks[i] += n;
    sendOk(true, nullptr);
  });
  // A frame of a pattern running on the settings page: body = base64 RGB, "?start=1" on the first one.
  // Replies with the length the pad wants ({"ok":true,"len":N}), or {"ok":false,"stopped":why} once a key,
  // the toy or a long pause has ended it, so the page can say so instead of starting it again by itself.
  server.on("/api/frame", HTTP_POST, []() {
    if (!authed()) return;
    char out[160];
    if (!conf.lightCount) { server.send(200, "application/json", "{\"ok\":false,\"stopped\":\"No lights added yet\"}"); return; }
    // A pattern stored on the pad is playing (a key or Play on this page started it): a page that's still
    // sending frames from earlier (an old "Play on my lights" tab) mixed into it, or took over and then went
    // quiet, which stopped everything after 3 s (seen: Candle from a key stopping). Refuse those frames, so that
    // page stops; pressing Play on a page (start) still takes over.
    if (storedOn && !server.hasArg("start")) {
      server.send(200, "application/json", "{\"ok\":false,\"stopped\":\"Stopped on the pad: a pattern stored on the pad took over\"}");
      return;
    }
    if (server.hasArg("start")) startStream();
    if (streamOn) streamDials = (uint8_t)(server.arg("dials").toInt() & 3);
    if (!streamOn) {
      snprintf(out, sizeof(out), "{\"ok\":false,\"stopped\":\"Stopped on the pad: %s\"}", streamStopWhy[0] ? streamStopWhy : "not started");
      server.send(200, "application/json", out); return;
    }
    bool ok = streamFrame(server.arg("plain"));
    // "d", "d2", "t2": what the dials did since the last frame, for a played pattern
    snprintf(out, sizeof(out), "{\"ok\":%s,\"len\":%d,\"d\":%d,\"d2\":%d,\"t2\":%d}", ok ? "true" : "false", streamLen, (int)streamTurn, (int)streamTurn2, streamTap2 ? 1 : 0);
    streamTurn = streamTurn2 = 0; streamTap2 = false;
    server.send(200, "application/json", out);
  });
  server.on("/api/frame/stop", HTTP_POST, []() {
    if (!authed()) return;
    stopStream(true, "stopped on the page");
    sendOk(true, nullptr);
  });
  server.on("/api/push", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    int i = d["d"] | 0;
    if (i < 0 || i > 1) { sendOk(false, "No such dial"); return; }
    lastInputMs = millis();
    webAct = true;                            // a push from the page never types on the computer
    if (d["hold"] | false) { runAction(conf.dial[i].hold, &cycleState[i][1]); webAct = false; sendOk(true, nullptr); return; }
    if (streamDialOf(i) == 2) streamTap2 = true;
    else if (dialPlaysToy(i) && game.hasAlt()) { game.alt2 = !game.alt2; flash(game.alt2 ? 2 : 1); }   // eraser <-> trail
    else runAction(conf.dial[i].push, &cycleState[i][0]);
    webAct = false;
    sendOk(true, nullptr);
  });
  // The page's pad simulator pressing a key: {"k": key index, "hold": true for its hold action}.
  // Same actions as the real key, so a phone can stand in for the pad.
  server.on("/api/key", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    int i = d["k"] | -1;
    if (i < 0 || i >= conf.keyCount) { sendOk(false, "No such key"); return; }
    if (toyPlaysKey(i)) { keyToToy(i, millis()); sendOk(true); return; }   // a game played on the keys
    bool hold = (d["hold"] | false) && conf.key[i].hold.a != cfg::Act::None;
    // Saving over a preset stays guarded like on the pad: a phone can't hold Dial 1 in, so it only
    // works here when "Save from a key's hold" is set to work without Dial 1.
    if (hold && conf.key[i].hold.a == cfg::Act::SavePreset && conf.presetSave != 2) {
      sendOk(false, "Saving to a preset from a key is locked: see \"Save to preset\" by holding a key");
      return;
    }
    lastInputMs = millis();
    const cfg::Action& a = hold ? conf.key[i].hold : conf.key[i].press;
    if (cfg::actIsKeyboard(a.a)) { sendOk(false, "Keyboard actions only run from a real press on the pad"); return; }
    bool ok = runAction(a, &cycleState[2 + i][hold ? 1 : 0]);
    if (hold && ok && a.a == cfg::Act::SavePreset) flash(2);
    runAlso(i, hold, true);
    sendOk(ok, ok ? nullptr : "The light or address didn't answer");
  });

  // Notepad: list the remembered looks, show one again, delete one, or note the current one
  // Which light the keys and dials act on: {"i": -1 for all my lights, or a light's index}
  server.on("/api/aim", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    setAim(d["i"] | -1);
    sendOk(true);
  });
  server.on("/api/looks", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d; loadLooks(d);
    sendJson(d);
  });
  server.on("/api/looks", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    if (!d["show"].isNull()) { bool ok = showLook(d["show"] | -1); sendOk(ok, ok ? nullptr : "The light didn't answer"); return; }
    if (!d["del"].isNull()) {
      JsonDocument looks; loadLooks(looks);
      int i = d["del"] | -1;
      if (i < 0 || i >= (int)looks.as<JsonArray>().size()) { sendOk(false, "No such note"); return; }
      looks.as<JsonArray>().remove(i);
      { bool ok = saveLooks(looks); sendOk(ok, ok ? nullptr : "Couldn't save"); }
      return;
    }
    if (d["add"] | false) { bool ok = noteLook(); sendOk(ok, ok ? nullptr : "The light didn't answer"); return; }
    sendOk(false, "Bad request");
  });

  server.on("/api/status", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d;
    d["name"] = devName; d["host"] = hostName; d["ip"] = WiFi.localIP().toString();
    d["version"] = FW_VERSION; d["boardName"] = BOARD.name; d["rssi"] = WiFi.RSSI();
    d["txPower"] = cfg::TX_STEPS[txStep] / 4.0; d["txBoost"] = txBoost;
    d["toy"] = toyActive; d["toyMode"] = (int)game.mode; d["leds"] = game.len; d["live"] = live.up;
    { int fl, fe; if (toyActive && game.mode == toy::Mode::Finder && finderLed(fl, fe)) { d["finderLight"] = fl; d["finderLed"] = fe; } }
    d["toyTarget"] = curTarget();
    d["stream"] = streamOn; d["frameLen"] = streamOn ? streamLen : toyLength(); d["stored"] = storedOn ? storedId : String("");
    long left = sleepUntilMs ? (long)(sleepUntilMs - millis()) / 1000 : 0;
    d["sleepLeft"] = left > 0 ? left : 0;
    d["paused"] = paused;
    if (conf.batPin >= 0 && batPinMv >= 0) { cfg::BatState bs = cfg::batRead(batPinMv, conf.batMode); d["usbPower"] = bs.usb; if (!bs.usb) { d["batMv"] = bs.mv; d["batPct"] = bs.pct; } }
    d["aim"] = aim; d["mirror"] = mirrorOn; d["music"] = musicOn; d["musicLights"] = musicCount;
    d["musicBpm"] = musicBpm;
    d["musicApp"] = musicSeenMs != 0 && millis() - musicSeenMs < 2000;   // the BTL Music app is broadcasting right now
    d["dual"] = conf.toyDual && toyActive && hasToyDial() && !dualOff;
    d["alt"] = game.alt2;
    d["fwBuild"] = FW_BUILD; d["uptime"] = millis() / 1000;
    d["updState"] = upd.state; d["updLatest"] = upd.latest; d["updPct"] = (int)upd.pct; d["updErr"] = upd.err;
    d["updBusy"] = updTask != nullptr;
    JsonArray f = d["found"].to<JsonArray>(); for (int i = 0; i < foundCount; i++) f.add(found[i]);
    addNames(d);
    sendJson(d);
  });

  server.on("/api/discover", HTTP_POST, []() {
    if (!authed()) return;
    discoverLights();
    readLedCounts();
    JsonDocument d; JsonArray f = d["found"].to<JsonArray>(); for (int i = 0; i < foundCount; i++) f.add(found[i]);
    addNames(d);
    sendJson(d);
  });

  // Rename one of the lights: WLED keeps its name in its own settings ("Device Name"), so the pad sends it there
  // (/json/cfg, saved by WLED) and reads it back. A light with a settings PIN refuses; it says so.
  server.on("/api/lights/rename", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    String ip = d["ip"] | "", name = d["name"] | "";
    name.trim();
    if (!ip.length() || !name.length() || name.length() > 32) { sendOk(false, "Give a name of 1 to 32 letters"); return; }
    bool mine = false;
    for (int i = 0; i < conf.lightCount; i++) if (ip == conf.lights[i]) mine = true;
    for (int i = 0; i < foundCount; i++) if (ip == found[i]) mine = true;
    if (!mine) { sendOk(false, "That light isn't in your list"); return; }
    JsonDocument b; b["id"]["name"] = name;
    String body; serializeJson(b, body);
    if (!postPath(ip.c_str(), "/json/cfg", body.c_str(), 1500)) {
      sendOk(false, "The light didn't take it. If it has a settings PIN, rename it on its own page (Config, User Interface)");
      return;
    }
    fetchInfo(ip.c_str());
    JsonDocument r; r["ok"] = true; addNames(r);
    sendJson(r);
  });

  // Find Shelly devices: start a search (runs in the background), then poll for what it found
  server.on("/api/shelly/find", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument b; deserializeJson(b, server.arg("plain"));
    uint32_t hint[shellyfind::MAX_DEV]; int nHint = 0;      // "ips": the ones the page found before, asked first
    for (JsonVariant v : b["ips"].as<JsonArray>()) { IPAddress a; if (nHint < shellyfind::MAX_DEV && a.fromString(v.as<const char*>())) hint[nHint++] = (uint32_t)a; }
    bool ok = shellyfind::start(b["more"] | false, hint, nHint);
    sendOk(ok, ok ? nullptr : (shellyfind::state == 1 ? "Already searching" : "Not on Wi-Fi"));
  });
  server.on("/api/shelly", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d; shellyfind::toJson(d); sendJson(d);
  });

  server.on("/api/pins", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d; JsonArray a = d["pins"].to<JsonArray>();
    for (int i = 0; i < watchCount; i++) { JsonObject o = a.add<JsonObject>(); o["g"] = watch[i].g; o["v"] = watch[i].v; o["c"] = watch[i].changes; }
    sendJson(d);
  });

  // Patterns stored on the pad: list, save (a board file, base64), remove, play, and a speed test
  server.on("/api/patterns", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d; JsonArray a = d["patterns"].to<JsonArray>();
    static String ids[STORED_MAX];
    int n = storedList(ids, STORED_MAX);
    // the name and the flashing mark are in the file's meta part, which a pattern with many settings makes long
    // (BTL Hourglass's is over 600 bytes): read all of it, up to 2 KB
    static uint8_t head[2048];
    for (int i = 0; i < n; i++) {
      JsonObject o = a.add<JsonObject>(); o["id"] = ids[i];
      File f = LittleFS.open(storedPath(ids[i]), "r");
      size_t len = f ? f.size() : 0, got = f ? f.read(head, 7) : 0, ml = 0;
      if (got == 7 && memcmp(head, "BTLP", 4) == 0) { ml = head[5] | (head[6] << 8); if (ml <= sizeof head - 7) got += f.read(head + 7, ml); }
      if (f) f.close();
      o["bytes"] = len;
      JsonDocument meta;
      if (ml && 7 + ml <= got && !deserializeJson(meta, (const char*)head + 7, ml)) { o["name"] = meta["name"] | ids[i].c_str(); o["flashing"] = meta["flashing"] | false; }
      else o["name"] = ids[i];
    }
    d["max"] = STORED_MAX; d["freeBytes"] = (uint32_t)(LittleFS.totalBytes() - LittleFS.usedBytes());
    d["playing"] = storedOn ? storedId : String(""); d["own"] = storedOn ? storedOwnCount() : 0; d["frameMs"] = storedOn ? storedFrameUs / 1000.0f : 0; d["error"] = storedErr;
    sendJson(d);
  });
  server.on("/api/patterns/save", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    String id = d["id"] | ""; const char* b64 = d["file"] | "";
    if (!storedIdOk(id)) { sendOk(false, "Bad pattern name"); return; }
    size_t bl = strlen(b64), n = 0;
    if (bl < 24 || bl > STORED_MAX_BYTES * 4 / 3 + 8) { sendOk(false, "That pattern is too big for the pad"); return; }
    uint8_t* buf = (uint8_t*)malloc(bl * 3 / 4 + 4);
    if (!buf) { sendOk(false, "Not enough memory on the pad"); return; }
    if (mbedtls_base64_decode(buf, bl * 3 / 4 + 4, &n, (const unsigned char*)b64, bl) != 0 || n > STORED_MAX_BYTES) { free(buf); sendOk(false, "Bad file"); return; }
    static String ids[STORED_MAX];
    int have = storedList(ids, STORED_MAX); bool exists = false;
    for (int i = 0; i < have; i++) if (ids[i] == id) exists = true;
    if (!exists && have >= STORED_MAX) { free(buf); sendOk(false, "The pad is full (12 patterns). Remove one first."); return; }
    // try it before keeping it: the player checks the code and runs one frame (not while one is playing)
    String err;
    if (!storedOn) {
      bool ok = storedLoad(buf, n, toyLength(), err, nullptr) && padVm->frame(1.0f / 30, 0);
      if (!ok && !err.length()) err = padVm && padVm->error ? padVm->error : "It didn't run";
      storedFree();
      if (!ok) { free(buf); sendOk(false, err.c_str()); return; }
    } else { JsonDocument meta; if (!storedMeta(buf, n, meta)) { free(buf); sendOk(false, "Not a board pattern file"); return; } }
    LittleFS.mkdir("/p");
    File f = LittleFS.open(storedPath(id), "w");
    bool wrote = f && f.write(buf, n) == n; if (f) f.close();
    free(buf);
    if (!wrote) { LittleFS.remove(storedPath(id)); sendOk(false, "Couldn't save it (the pad's storage is full?)"); return; }
    sendOk(true, nullptr);
  });
  server.on("/api/patterns/delete", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    String id = d["id"] | "";
    if (!storedIdOk(id)) { sendOk(false, "Bad pattern name"); return; }
    if (storedOn && storedId == id) stopStream(true, "the pattern was removed");
    sendOk(LittleFS.remove(storedPath(id)), "No stored pattern called that");
  });
  server.on("/api/patterns/play", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain"))) { sendOk(false, "Bad request"); return; }
    String id = d["id"] | "";
    bool ok = id.length() ? storedPlay(id) : storedNext();
    sendOk(ok, storedErr.c_str());
  });
  // Speed test of the stored patterns on this chip (the lights aren't touched): time per frame, memory
  server.on("/api/vmbench", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d;
    d["chip"] = ESP.getChipModel(); d["mhz"] = ESP.getCpuFreqMHz(); int leds = toyLength(); d["leds"] = leds; d["frames"] = 90;
    d["biggestFreeBlock"] = ESP.getMaxAllocHeap();
    if (storedOn) stopStream(true, "the speed test");
    JsonArray arr = d["patterns"].to<JsonArray>();
    static String ids[STORED_MAX];
    int n = storedList(ids, STORED_MAX);
    for (int k = 0; k < n; k++) {
      JsonObject o = arr.add<JsonObject>(); o["id"] = ids[k];
      uint8_t* buf = nullptr; size_t len = 0; String err;
      bool ok = storedRead(ids[k], buf, len, err);
      if (ok) { ok = storedLoad(buf, len, leds, err, nullptr); free(buf); }
      uint32_t total = 0, worst = 0; int done = 0;
      for (int f = 0; ok && f < 90; f++) {
        uint32_t t0 = micros(); ok = padVm->frame(1.0f / 30, f / 30.0f); uint32_t us = micros() - t0;
        total += us; if (us > worst) worst = us; done++;
        if (f % 10 == 9) delay(1);
      }
      if (!ok) o["error"] = err.length() ? err : String(padVm && padVm->error ? padVm->error : "stopped");
      if (done) { o["avgUs"] = total / done; o["worstUs"] = worst; o["fpsPossible"] = total ? 1000000UL * done / total : 0; }
      if (padVm) o["memoryBytes"] = padVm->heapUsed() * 4;
      storedFree();
    }
    sendJson(d);
  });

  // What the dials and the toy are doing right now (Wiring checker shows it; handy for "it stopped" reports)
  server.on("/api/debug", HTTP_GET, []() {
    if (!authed()) return;
    JsonDocument d;
    JsonArray ds = d["dials"].to<JsonArray>();
    for (int i = 0; i < 2; i++) {
      JsonObject o = ds.add<JsonObject>();
      o["edges"] = enc[i].edges; o["clicks"] = enc[i].counted; o["garbled"] = enc[i].garbled;
      o["state"] = enc[i].dc.state; o["half"] = enc[i].dc.half; o["pending"] = enc[i].clicks;
      o["zeroRests"] = enc[i].zeroRests; o["openRests"] = enc[i].openRests;
    }
    JsonObject t = d["toy"].to<JsonObject>();
    t["active"] = toyActive; t["mode"] = (int)game.mode; t["len"] = game.len; t["paused"] = paused;
    t["pos"] = game.pos; t["target"] = game.target; t["vel"] = game.vel;
    t["inputs"] = toyInputs; t["frames"] = framesSent;
    t["sinceFrameMs"] = lastFrameMs ? (long)(millis() - lastFrameMs) : -1L;
    t["sinceInputMs"] = (long)(millis() - lastToyInput);
    t["stops"] = toyStops; t["lastStop"] = toyStopWhy; t["lastStopAgoS"] = toyStops ? (long)((millis() - toyStopMs) / 1000) : -1L;
    d["resetReason"] = (int)esp_reset_reason();   // 1 power-on, 3 software restart (update/settings), 4 crash, 5-7 watchdog, 9 brown-out
    d["loopMaxMs"] = max(loopMaxUs, loopMaxPrevUs) / 1000.0;
    d["idleDrops"] = server.idleDrops;   // spare browser connections dropped so they don't stall the page
    d["heap"] = ESP.getFreeHeap(); d["live"] = live.up; d["uptime"] = millis() / 1000;
    sendJson(d);
  });

  // Effect / palette / preset names from the main light, for the drop-downs
  server.on("/api/wled", HTTP_GET, []() {
    if (!authed()) return;
    String p = server.arg("p");
    if (p != "/json/eff" && p != "/json/pal" && p != "/presets.json") { server.send(400, "text/plain", "path not allowed"); return; }
    String body;
    if (!conf.lightCount || !getJson(conf.lights[0], p.c_str(), body, 2500)) { server.send(502, "text/plain", "main light didn't answer"); return; }
    server.send(200, "application/json", body);
  });

  server.on("/api/wifi", HTTP_POST, []() {
    if (!authed()) return;
    JsonDocument d;
    if (deserializeJson(d, server.arg("plain")) || !(d["ssid"] | "")[0]) { sendOk(false, "Enter a Wi-Fi name"); return; }
    setup_portal::Config w; setup_portal::load(w);
    String pass = d["pass"] | ""; if (!pass.length()) pass = w.pass;
    setup_portal::save(String((const char*)(d["ssid"] | "")), pass, lightsCsv());
    sendOk(true);
    delay(600); ESP.restart();
  });

  server.on("/api/reset", HTTP_POST, []() { if (!authed()) return; sendOk(true); delay(400); factoryReset(); });

  // Firmware update over Wi-Fi
  server.on("/api/update/check", HTTP_POST, []() {
    if (!authed()) return;
    bool ok = startUpd(1);
    sendOk(ok, ok ? nullptr : updWhyNot());
  });
  server.on("/api/update/run", HTTP_POST, []() {
    if (!authed()) return;
    bool ok = startUpd(2);
    sendOk(ok, ok ? nullptr : updWhyNot());
  });

  server.on("/update", HTTP_POST,
    []() {
      if (!authed()) return;
      bool ok = !Update.hasError();
      server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : Update.errorString());
      if (ok) { delay(800); ESP.restart(); }
    },
    []() {
      if (conf.pagePass[0] && !server.authenticate("btl", conf.pagePass)) return;
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) { stopToy(false); Update.begin(UPDATE_SIZE_UNKNOWN); }
      else if (up.status == UPLOAD_FILE_WRITE) Update.write(up.buf, up.currentSize);
      else if (up.status == UPLOAD_FILE_END) Update.end(true);
    });

  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

// ---------- Wi-Fi ----------
bool connectWiFi() {
  setup_portal::Config w; setup_portal::load(w);
  if (!w.ssid.length()) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(hostName.c_str());
  WiFi.setAutoReconnect(true);
  WiFi.begin(w.ssid.c_str(), w.pass.c_str());
  applyTxPower();
  WiFi.setSleep(false);                      // low latency for the toy
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    // not connecting on a lowered Wi-Fi power: give it full power for the rest of the wait
    if (!txBoost && txStep < TX_MAX_STEP && millis() - t0 > 7000) { txBoost = true; applyTxPower(); }
    led(((millis() / 250) % 2) == 0);
    improvLoop();
    delay(20);
  }
  led(false);
  Serial.printf("WiFi %s, IP %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "NOT connected", WiFi.localIP().toString().c_str());
  return WiFi.status() == WL_CONNECTED;
}
void runPortal() {
  inPortal = true;
  setup_portal::run(apName.c_str(), conf.led, SETUP_TIMEOUT_MS, improvLoop, hostName.c_str(), applyTxPower);
}

// ---------- Setup / loop ----------
// ---------- Battery level ----------
// Reads the battery pin every 2 s (8 readings averaged, then smoothed) for the settings page and for
// "don't sleep while on USB power".
void batLoop(uint32_t now) {
  static uint32_t lastMs = 0;
  if (conf.batPin < 0 || (lastMs && now - lastMs < 2000)) return;
  bool first = !lastMs;
  lastMs = now ? now : 1;
  if (first) { analogReadMilliVolts(conf.batPin); return; }   // the first reading after a start is well off (seen: 4.54 V for a 4.15 V cell)
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(conf.batPin);
  int mv = (int)(sum / 8);
  batPinMv = batPinMv < 0 || abs(mv - batPinMv) > 150 ? mv : (batPinMv * 3 + mv) / 4;   // a big jump (plugged in, unplugged) shows at once
}

// ---------- Sleep when idle (battery pads) ----------
// After the set minutes with no press, no turn and nobody on the settings page, the pad switches Wi-Fi off
// and dozes. Any key or dial wakes it, and it starts up fresh (a few seconds to rejoin Wi-Fi), so the press
// that woke it does nothing else. Never while something is playing, in set-up mode, or as a computer's keyboard.
void idleSleep(uint32_t now) {
#if HAS_SLEEP
  bool lightsOwn = storedOn && !padVm;          // a stored pattern every light plays by itself: fine to sleep
  if (!conf.sleepMin || inPortal || toyActive || ((streamOn || storedOn) && !lightsOwn)) return;
  uint32_t idle = (uint32_t)conf.sleepMin * 60000UL;
  if (now - lastInputMs < idle || now - lastWebMs < idle) return;
#if HAS_KB
  if (tud_mounted()) return;
#endif
  if (conf.batPin >= 0 && batPinMv >= 0 && cfg::batRead(batPinMv, conf.batMode).usb) return;   // on USB power: no need to save any
  int armed = 0;
  auto arm = [&armed](int pin) {
    if (pin < 0) return;
    gpio_num_t g = (gpio_num_t)pin;
    gpio_intr_disable(g);                   // the dial's own interrupt must not fire on the wake level
    gpio_wakeup_enable(g, digitalRead(pin) ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL);   // wake when it changes
    armed++;
  };
  for (int i = 0; i < 2; i++) { arm(conf.dial[i].a); arm(conf.dial[i].b); arm(conf.dial[i].sw); }
  for (int i = 0; i < conf.keyCount; i++) arm(conf.key[i].pin);
  if (!armed) return;                        // nothing wired to wake it: stay awake
  Serial.println("Idle: sleeping until a key or dial moves");
  Serial.flush();
  led(false);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esp_sleep_enable_gpio_wakeup();
  esp_light_sleep_start();
  ESP.restart();                             // woken: start fresh
#else
  (void)now;
#endif
}

void setup() {
  Serial.begin(115200);
#if HAS_KB
  usbKb.begin(); usbCc.begin(); USB.begin();
#if ARDUINO_USB_CDC_ON_BOOT
  // On the S3 the USB port is our own (TinyUSB), and by default it reboots into the chip's install mode when a
  // computer flips the port's control lines in esptool's pattern. Windows does exactly that just by opening and
  // closing the port, so the install page's Connect (and any serial monitor) knocked a running pad into install
  // mode: no Wi-Fi setup over USB, no setup hotspot, until RST was pressed. Turned off, the pad keeps running
  // and answers the install page's Wi-Fi question. Updates come over Wi-Fi; to reinstall over USB, hold BOOT
  // and tap RST first.
  Serial.enableReboot(false);
#endif
#endif
  delay(200);
  WiFi.mode(WIFI_STA);
  uint8_t mac[6]; WiFi.macAddress(mac);
  char id[5]; snprintf(id, sizeof(id), "%02x%02x", mac[4], mac[5]);
  devId = id;
  hostName = "btl-macropad-" + devId;
  apName = "BTL-Macropad-" + devId;
  devName = "BTL Macropad " + devId;
  Serial.printf("\n%s %s on %s (%s)\n", FW_NAME, FW_VERSION, BOARD.name, devName.c_str());

  LittleFS.begin(true);                      // formats on first run
  addStarters();                             // (before loadConfig, which writes the first settings file)
  loadConfig();
  if (conf.led >= 0) { pinMode(conf.led, OUTPUT); led(false); }
  setupInputs();
  { Preferences p; p.begin("btl", true); enc[0].dc.half = p.getBool("half0", false); enc[1].dc.half = p.getBool("half1", false); p.end(); }
  game.mode = (toy::Mode)conf.toyMode;
  game.setSeed(esp_random());
  memset(cycleState, 0, sizeof(cycleState));
  memset(clickCycle, 0, sizeof(clickCycle));

  // Phone setup network: no Wi-Fi saved, Dial 1 held at power-up, or Wi-Fi won't connect
  setup_portal::Config w; setup_portal::load(w);
  bool dial1Held = conf.dial[0].sw >= 0 && digitalRead(conf.dial[0].sw) == LOW;
  if (!w.ssid.length() || dial1Held) runPortal();
  if (!connectWiFi()) runPortal();

  udp.begin(WLED_UDP_PORT + 1);
  musicUdp.begin(music::PORT);
  if (MDNS.begin(hostName.c_str())) {
    MDNS.addService("http", "tcp", 80);
    genericName();
    discoverLights();
  }
  if (!conf.lightCount && foundCount) {      // first run: use the first WLED light found as the main light
    cfg::copyStr(conf.lights[0], sizeof(conf.lights[0]), found[0].c_str());
    conf.lightCount = 1;
    saveLights();
  }
  toyTarget = conf.toyTarget;
  readLedCounts();
  game.begin(toyLength());
  setupWeb();
  if (conf.lightCount) live.open(conf.lights[0]);
  if (refreshState()) flash(1);
  lastRefreshMs = millis();
  Serial.printf("Settings page: http://%s.local  or  http://%s\n", hostName.c_str(), WiFi.localIP().toString().c_str());
}

void loop() {
  uint32_t now = millis();
  { uint32_t us = micros();                  // longest gap between loop passes, over the last ~5 s
    if (loopStartUs) { uint32_t d = us - loopStartUs; if (d > loopMaxUs) loopMaxUs = d; }
    loopStartUs = us;
    if (now - loopWindowMs > 5000) { loopMaxPrevUs = loopMaxUs; loopMaxUs = 0; loopWindowMs = now; } }
  handleDials(now);
  handleButtons(now);
#if HAS_KB
  kbLoop(now);
#endif
  sendPending(now);
  aimTick(now);
  pollMusic(now);
  runToy();
  streamLoop(now);
  storedLoop(now);
  live.poll();
  mirrorLoop(now);
  wakeLoop(now);
  offLoop(now);
  watchPins();
  checkDialType(now);
  txLoop(now);
  static uint32_t nameCheckMs = 0;           // keep btl-macropad.local pointing here if the IP changes
  if (now - nameCheckMs > 5000) { nameCheckMs = now; if (WiFi.status() == WL_CONNECTED) genericName(); }
  ledLoop(now);
  server.handle();
  improvLoop();

  // Reopen the live link if it dropped (backs off up to a minute if the light is off), never mid-use
  if (!live.up && conf.lightCount && WiFi.status() == WL_CONNECTED && !toyActive &&
      now - lastInputMs > 2000 && now - live.lastTry > live.retryMs) live.open(conf.lights[0]);
  // Without the live link, check the light now and then (only when idle)
  if (!live.up && !toyActive && now - lastInputMs > 5000 && now - lastRefreshMs > 15000) { refreshState(); lastRefreshMs = now; }
  if (!toyActive && now - lastInputMs > 60000 && now - lastDiscoverMs > REDISCOVER_MS) discoverLights();
  // Look for a newer build once a day (only tells the settings page; never installs by itself)
  if (!toyActive && !updTask && WiFi.status() == WL_CONNECTED && (int32_t)(now - nextUpdCheckMs) >= 0) {
    nextUpdCheckMs = now + 3600000UL;          // the task sets the real next time
    startUpd(1);
  }

  // Wi-Fi watchdog: reconnect, and restart if it stays down
  if (WiFi.status() != WL_CONNECTED) {
    if (!wifiLostSince) wifiLostSince = now;
    // lost Wi-Fi on a lowered power for 10 s: back to full power by itself (until the next restart or Save)
    if (!txBoost && txStep < TX_MAX_STEP && now - wifiLostSince > 10000) { txBoost = true; applyTxPower(); WiFi.reconnect(); lastReconnectMs = now; }
    if (now - wifiLostSince > 20000 && now - lastReconnectMs > 20000) { WiFi.reconnect(); lastReconnectMs = now; }
    if (now - wifiLostSince > 120000) ESP.restart();
  } else wifiLostSince = 0;
  batLoop(now);
  { static uint16_t seenFails = 0; if (urlFails != seenFails) { seenFails = urlFails; flash(3); } }   // a web address didn't answer
  idleSleep(now);
  delay(1);
}
