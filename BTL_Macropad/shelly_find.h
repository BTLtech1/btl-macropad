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
const int BATCH = 6;            // addresses tried at once (the pad has 16 sockets in all; the web page and WLED use some)
volatile int state = 0;         // 0 never run, 1 searching, 2 done
volatile int scanned = 0;       // addresses swept so far, of 254
Dev devs[MAX_DEV];
volatile int devCount = 0;      // entries are filled in completely before this goes up, so the page can read them as they come

inline bool known(uint32_t ip) { for (int i = 0; i < devCount; i++) if (devs[i].ip == ip) return true; return false; }

inline bool getJson(IPAddress ip, const char* path, JsonDocument& doc, JsonDocument* filter = nullptr) {
  WiFiClient c; HTTPClient http;
  http.setConnectTimeout(500); http.setTimeout(1200);
  if (!http.begin(c, String("http://") + ip.toString() + path)) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) ok = filter ? !deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter)) : !deserializeJson(doc, http.getStream());
  http.end();
  return ok;
}

// Is there a Shelly at ip? If so, read its model, name and outputs (with the names given in the Shelly app).
inline void probe(uint32_t ip32) {
  if (devCount >= MAX_DEV || known(ip32)) return;
  IPAddress ip(ip32);
  JsonDocument d;
  if (!getJson(ip, "/shelly", d) || d["mac"].isNull()) return;      // not a Shelly
  Dev& v = devs[devCount];
  v = Dev(); v.ip = ip32; v.gen = d["gen"] | 1;
  strlcpy(v.model, d["model"] | (d["type"] | ""), sizeof v.model);
  strlcpy(v.app, d["app"] | "", sizeof v.app);                      // "PlugUSG4", "S2PMG4": the page makes a friendly name of it
  strlcpy(v.name, d["name"] | "", sizeof v.name);
  if (v.gen >= 2) {
    // each switch, then each light, until the device says there's no such one
    const char* kinds[2] = {"Switch", "Light"};
    for (int k = 0; k < 2 && v.outs < 4; k++)
      for (int id = 0; id < 4 && v.outs < 4; id++) {
        char path[48]; snprintf(path, sizeof path, "/rpc/%s.GetConfig?id=%d", kinds[k], id);
        JsonDocument c;
        if (!getJson(ip, path, c) || c["id"].isNull()) break;
        Out& o = v.out[v.outs++]; o.kind = k ? 'l' : 's'; o.id = (uint8_t)id; strlcpy(o.name, c["name"] | "", sizeof o.name);
      }
  } else {
    JsonDocument f; f["name"] = true; f["relays"][0]["name"] = true; f["lights"][0]["name"] = true;
    JsonDocument s;
    if (getJson(ip, "/settings", s, &f)) {
      if (!v.name[0]) strlcpy(v.name, s["name"] | "", sizeof v.name);
      int id = 0; for (JsonVariant r : s["relays"].as<JsonArray>()) { if (v.outs >= 4) break; Out& o = v.out[v.outs++]; o.kind = 's'; o.id = id++; strlcpy(o.name, r["name"] | "", sizeof o.name); }
      id = 0;     for (JsonVariant r : s["lights"].as<JsonArray>()) { if (v.outs >= 4) break; Out& o = v.out[v.outs++]; o.kind = 'l'; o.id = id++; strlcpy(o.name, r["name"] | "", sizeof o.name); }
    }
  }
  if (!v.outs) { v.outs = 1; v.out[0].kind = 's'; v.out[0].id = 0; }   // couldn't read them: assume one switch
  devCount++;
}

inline void task(void*) {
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
      if (s < 0) continue;                                  // out of sockets this round: that address is skipped
      lwip_fcntl(s, F_SETFL, lwip_fcntl(s, F_GETFL, 0) | O_NONBLOCK);
      sockaddr_in sa = {}; sa.sin_family = AF_INET; sa.sin_port = htons(80); sa.sin_addr.s_addr = (uint32_t)a;
      lwip_connect(s, (sockaddr*)&sa, sizeof sa);
      fds[count] = s; ips[count] = (uint32_t)a; count++;
      FD_SET(s, &wset); if (s > maxfd) maxfd = s;
    }
    timeval tv = {0, 700000};                               // 0.7 s: a Shelly dozing on Wi-Fi can be slow to answer
                                                            // the first contact (seen: an occasional miss at 0.4 s)
    if (count && lwip_select(maxfd + 1, nullptr, &wset, nullptr, &tv) > 0) {
      for (int i = 0; i < count; i++) {
        if (!FD_ISSET(fds[i], &wset)) continue;
        int err = 0; socklen_t len = sizeof err;
        lwip_getsockopt(fds[i], SOL_SOCKET, SO_ERROR, &err, &len);
        if (!err) { lwip_close(fds[i]); fds[i] = -1; probe(ips[i]); }
      }
    }
    for (int i = 0; i < count; i++) if (fds[i] >= 0) lwip_close(fds[i]);
    scanned = min(254, start + BATCH - 1);
  }
  state = 2;
  vTaskDelete(nullptr);
}

// Starts a search (unless one is running). keep: add to what earlier searches found ("Search again" catches a
// device that was slow to answer), else start the list afresh.
inline bool start(bool keep) {
  if (state == 1 || WiFi.status() != WL_CONNECTED) return false;
  if (!keep) devCount = 0;
  scanned = 0; state = 1;
  if (xTaskCreate(task, "shellyfind", 8192, nullptr, 1, nullptr) != pdPASS) { state = 2; return false; }
  return true;
}

inline void toJson(JsonDocument& d) {
  d["state"] = state == 1 ? "searching" : state == 2 ? "done" : "idle";
  d["scanned"] = (int)scanned; d["total"] = 254;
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
