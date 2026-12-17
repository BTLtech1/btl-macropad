// Finding Shelly switches on the home network, for the settings page's "Find Shelly devices".
//
// Shellys announce themselves over mDNS ("_shelly._tcp"), but not all of them answer every time (on a real
// network two of six never did), so after the announcements this also sweeps the pad's own /24 network: it
// tries port 80 on every address, a few at a time, and asks whatever answers for /shelly. It runs as its
// own task, so the pad keeps working; the page polls /api/shelly for progress and results.
// Arduino-dependent (sockets, HTTP, mDNS): kept out of the logic headers the PC tests compile.
#pragma once
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <lwip/sockets.h>

namespace shellyfind {

struct Out { char kind; uint8_t id; char name[33]; };        // kind: 's' a switch (relay), 'l' a light (dimmer, bulb)
struct Dev { uint32_t ip; uint8_t gen; char model[24]; char app[16]; char name[33]; uint8_t outs; Out out[4]; };

const int MAX_DEV = 24;
const int BATCH = 8;            // addresses tried at once (the pad has 16 sockets in all; the web page and WLED use some; probes come after)
volatile int state = 0;         // 0 never run, 1 searching, 2 done
volatile int scanned = 0;       // addresses swept so far, of 254
Dev devs[MAX_DEV];
volatile int skipped = 0, answered = 0;   // the sweep: addresses it couldn't try (no free connection), and ones that answered on port 80
volatile int devCount = 0;      // entries are filled in completely before this goes up, so the page can read them as they come
uint32_t hints[MAX_DEV];        // addresses found by earlier searches (the page remembers them): asked first, directly
int hintCount = 0;


inline bool getJson(IPAddress ip, const char* path, JsonDocument& doc, JsonDocument* filter = nullptr) {
  WiFiClient c; HTTPClient http;
  http.setConnectTimeout(2000); http.setTimeout(2000);        // (a dozing Shelly can be slow to pick up)
  if (!http.begin(c, String("http://") + ip.toString() + path)) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) ok = filter ? !deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter)) : !deserializeJson(doc, http.getStream());
  http.end();
  return ok;
}

// Is there a Shelly at ip? If so, read its model, name and outputs (with the names given in the Shelly app).
// A device already in the list is read again and its entry replaced ("Search again" fixes a partial read).
inline void probe(uint32_t ip32) {
  int at = -1;
  for (int i = 0; i < devCount; i++) if (devs[i].ip == ip32) at = i;
  if (at < 0 && devCount >= MAX_DEV) return;
  IPAddress ip(ip32);
  JsonDocument d;
  if (!getJson(ip, "/shelly", d) && !getJson(ip, "/shelly", d)) return;   // (twice: the first call can wake it)
  if (d["mac"].isNull()) return;                                     // not a Shelly
  Dev v = Dev(); v.ip = ip32; v.gen = d["gen"] | 1;
  strlcpy(v.model, d["model"] | (d["type"] | ""), sizeof v.model);
  strlcpy(v.app, d["app"] | "", sizeof v.app);                      // "PlugUSG4", "S2PMG4": the page makes a friendly name of it
  strlcpy(v.name, d["name"] | "", sizeof v.name);
  if (v.gen >= 2) {
    // All its outputs in one request (one question per output let a slow answer cut the list short: seen on a
    // 2PM that came back with one output of two). Only the parts needed are kept from the ~3 KB reply.
    JsonDocument f; char key[12];
    for (int k = 0; k < 2; k++) for (int id = 0; id < 4; id++) { snprintf(key, sizeof key, "%s:%d", k ? "light" : "switch", id); f[key]["name"] = true; f[key]["id"] = true; }
    f["sys"]["device"]["name"] = true;
    JsonDocument c;
    bool ok = getJson(ip, "/rpc/Shelly.GetConfig", c, &f) || getJson(ip, "/rpc/Shelly.GetConfig", c, &f);   // one retry
    if (ok) {
      if (!v.name[0]) strlcpy(v.name, c["sys"]["device"]["name"] | "", sizeof v.name);
      for (int k = 0; k < 2; k++) for (int id = 0; id < 4 && v.outs < 4; id++) {
        snprintf(key, sizeof key, "%s:%d", k ? "light" : "switch", id);
        if (c[key].isNull()) continue;
        Out& o = v.out[v.outs++]; o.kind = k ? 'l' : 's'; o.id = (uint8_t)id; strlcpy(o.name, c[key]["name"] | "", sizeof o.name);
      }
    }
  } else {
    JsonDocument f; f["name"] = true; f["relays"][0]["name"] = true; f["lights"][0]["name"] = true;
    JsonDocument st;
    if (getJson(ip, "/settings", st, &f)) {
      if (!v.name[0]) strlcpy(v.name, st["name"] | "", sizeof v.name);
      int id = 0; for (JsonVariant r : st["relays"].as<JsonArray>()) { if (v.outs >= 4) break; Out& o = v.out[v.outs++]; o.kind = 's'; o.id = id++; strlcpy(o.name, r["name"] | "", sizeof o.name); }
      id = 0;     for (JsonVariant r : st["lights"].as<JsonArray>()) { if (v.outs >= 4) break; Out& o = v.out[v.outs++]; o.kind = 'l'; o.id = id++; strlcpy(o.name, r["name"] | "", sizeof o.name); }
    }
  }
  if (!v.outs) {                                                     // couldn't read them: keep what an earlier search found
    if (at >= 0) return;
    v.outs = 1; v.out[0].kind = 's'; v.out[0].id = 0;                // or assume one switch
  }
  if (at >= 0) devs[at] = v;
  else { devs[devCount] = v; devCount++; }
}

inline void task(void*) {
  // 0. the ones found before: asked directly, with time to answer (a sleepy device can miss the sweep's short
  //    wait; seen on a real network: 4, 5 and 6 of 6 found on three runs)
  for (int i = 0; i < hintCount; i++) probe(hints[i]);
  // 1. the ones that announce themselves
  int n = MDNS.queryService("shelly", "tcp");
  for (int i = 0; i < n; i++) { IPAddress a = MDNS.IP(i); if ((uint32_t)a) probe((uint32_t)a); }
  // 2. sweep the rest of the /24: port 80, a few at a time, then ask what answered
  IPAddress me = WiFi.localIP();
  for (int start = 1; start <= 254; start += BATCH) {
    int fds[BATCH]; uint32_t ips[BATCH]; int count = 0, maxfd = -1;
    fd_set wset; FD_ZERO(&wset);
    for (int h = start; h < start + BATCH && h <= 254; h++) {
      IPAddress a(me[0], me[1], me[2], h);
      if (a == me) continue;
      int s = lwip_socket(AF_INET, SOCK_STREAM, 0);
      if (s < 0) { skipped++; continue; }                   // out of sockets this round: that address is skipped
      lwip_fcntl(s, F_SETFL, lwip_fcntl(s, F_GETFL, 0) | O_NONBLOCK);
      sockaddr_in sa = {}; sa.sin_family = AF_INET; sa.sin_port = htons(80); sa.sin_addr.s_addr = (uint32_t)a;
      lwip_connect(s, (sockaddr*)&sa, sizeof sa);
      fds[count] = s; ips[count] = (uint32_t)a; count++;
      FD_SET(s, &wset); if (s > maxfd) maxfd = s;
    }
    // Wait up to 1.2 s for EVERY address in the group (a Shelly dozing on Wi-Fi can be slow to answer the first
    // contact). One select() isn't enough: it returns as soon as any one address answers, even "nothing here",
    // and the slower ones in the same group were dropped (seen: the 2PM at .179 missing on some searches).
    (void)wset; (void)maxfd;
    bool done[BATCH] = {}, open[BATCH] = {}; int pending = count;
    uint32_t deadline = millis() + 1200;
    while (pending > 0) {
      int32_t left = (int32_t)(deadline - millis());
      if (left <= 0) break;
      fd_set w; FD_ZERO(&w); int mx = -1;
      for (int i = 0; i < count; i++) if (!done[i]) { FD_SET(fds[i], &w); if (fds[i] > mx) mx = fds[i]; }
      timeval tv = {left / 1000, (left % 1000) * 1000};
      if (lwip_select(mx + 1, nullptr, &w, nullptr, &tv) <= 0) break;
      for (int i = 0; i < count; i++) {
        if (done[i] || !FD_ISSET(fds[i], &w)) continue;
        done[i] = true; pending--;
        int err = 0; socklen_t len = sizeof err;
        lwip_getsockopt(fds[i], SOL_SOCKET, SO_ERROR, &err, &len);
        open[i] = !err;
      }
    }
    for (int i = 0; i < count; i++) lwip_close(fds[i]);
    for (int i = 0; i < count; i++) if (open[i]) { answered++; probe(ips[i]); }   // then ask the ones that answered
    scanned = min(254, start + BATCH - 1);
  }
  state = 2;
  vTaskDelete(nullptr);
}

// Starts a search (unless one is running). keep: add to what earlier searches found ("Search again" catches a
// device that was slow to answer), else start the list afresh.
inline bool start(bool keep, const uint32_t* hint, int nHint) {
  if (state == 1 || WiFi.status() != WL_CONNECTED) return false;
  if (!keep) devCount = 0;
  hintCount = 0; for (int i = 0; i < nHint && hintCount < MAX_DEV; i++) if (hint[i]) hints[hintCount++] = hint[i];
  scanned = 0; skipped = 0; answered = 0; state = 1;
  if (xTaskCreate(task, "shellyfind", 8192, nullptr, 1, nullptr) != pdPASS) { state = 2; return false; }
  return true;
}

inline void toJson(JsonDocument& d) {
  d["state"] = state == 1 ? "searching" : state == 2 ? "done" : "idle";
  d["scanned"] = (int)scanned; d["total"] = 254; d["skipped"] = (int)skipped; d["answered"] = (int)answered;
  JsonArray a = d["devs"].to<JsonArray>();
  int n = devCount;
  for (int i = 0; i < n; i++) {
    const Dev& v = devs[i];
    JsonObject o = a.add<JsonObject>();
    o["ip"] = IPAddress(v.ip).toString(); o["gen"] = v.gen; o["model"] = v.model; o["app"] = v.app; o["name"] = v.name;
    JsonArray outs = o["outs"].to<JsonArray>();
    for (int k = 0; k < v.outs; k++) { JsonObject x = outs.add<JsonObject>(); x["k"] = String(v.out[k].kind); x["id"] = v.out[k].id; x["name"] = v.out[k].name; }
  }
}

}  // namespace shellyfind
