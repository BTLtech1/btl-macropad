// BTL Macropad: firmware updates over Wi-Fi from the GitHub Pages build.
//
// Every push to main builds the firmware on GitHub and publishes it next to the
// web installer, with version.json naming the commit it was built from. The pad
// knows its own commit (FW_BUILD, written into build_id.h by the build), so
// "check" compares the two and "run" downloads the app image into the spare
// update slot. Wi-Fi, lights, dials and keys are untouched.
//
// TLS is not verified (no CA bundle on the board), the same as the Ripe-O-Matic:
// someone already on your Wi-Fi could in principle serve a fake image.
#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include "build_id.h"

#define UPDATE_SITE "https://btltech1.github.io/btl-macropad/"

class Updater {
 public:
  volatile int pct = -1;
  char state[12] = "";      // "", checking, uptodate, available, downloading, done, failed
  char latest[64] = "";     // the published build, e.g. "1.3.0 · 2026-12-07 · 36c1cce"
  char latestId[12] = "";
  char err[72] = "";
  // A stored pattern playing takes the memory a secure connection needs (seen: "GitHub answered -1" every time
  // while Candle played, fine once it stopped). Set by the caller; an install stops the pattern first.
  volatile bool patternPlaying = false;

  // ownVersion: FW_VERSION. Never offers an older version than the one running.
  bool check(const char* ownVersion) {
    set("checking"); err[0] = 0;
    WiFiClientSecure c; c.setInsecure(); c.setHandshakeTimeout(15);
    HTTPClient http;
    if (!http.begin(c, UPDATE_SITE "version.json")) return fail("couldn't reach GitHub");
    http.setTimeout(10000);
    int code = http.GET();
    if (code <= 0 && patternPlaying) { http.end(); return fail("can't reach GitHub while a pattern plays; stop it, then check again"); }
    if (code <= 0) { http.end(); snprintf(err, sizeof err, "couldn't reach GitHub (%d)", code); set("failed"); return false; }
    if (code != 200) { http.end(); snprintf(err, sizeof err, "GitHub answered %d", code); set("failed"); return false; }
    String body = http.getString();
    http.end();
    if (!field(body, "build_id", latestId, sizeof latestId)) return fail("the published build has no build_id yet");
    char ver[16] = "", build[32] = "";
    field(body, "version", ver, sizeof ver);
    field(body, "build", build, sizeof build);
    snprintf(latest, sizeof latest, "%s%s%s", ver, (ver[0] && build[0]) ? " · " : "", build[0] ? build : latestId);
    int cmp = compareVersions(ver, ownVersion);
    set(cmp > 0 || (cmp == 0 && strcmp(latestId, FW_BUILD) != 0) ? "available" : "uptodate");
    return true;
  }

  // boardId: "esp32", "c3" or "s3", picks the matching image.
  // Our own download, not httpUpdate's: that one waited many minutes on a download that had stalled (seen:
  // stuck at 16% with a strong signal while a computer fetched the same file in a second), then failed with no
  // reason. Here a download that goes quiet for STALL_MS is picked up again where it stopped (GitHub Pages
  // answers a Range request), a few times, and every failure says what happened.
  static const uint32_t STALL_MS = 12000;
  static const int TRIES = 6;
  bool run(const char* boardId) {
    set("downloading"); pct = 0; err[0] = 0;
    String url = String(UPDATE_SITE "firmware/btl-macropad-") + boardId + "-update.bin";
    uint8_t buf[1024];
    uint32_t total = 0, got = 0;
    bool begun = false;
    char why[40] = "";
    for (int t = 0; t < TRIES && (!begun || got < total); t++) {
      if (t) delay(1500);
      if (WiFi.status() != WL_CONNECTED) { strlcpy(why, "Wi-Fi dropped", sizeof why); continue; }
      WiFiClientSecure c; c.setInsecure(); c.setHandshakeTimeout(15);
      HTTPClient http;
      http.useHTTP10(true);                       // plain bytes, no chunks
      http.setConnectTimeout(10000);
      if (!http.begin(c, url)) return giveUp(begun, "couldn't reach GitHub");
      http.setTimeout(STALL_MS);
      if (got) http.addHeader("Range", String("bytes=") + got + "-");
      int code = http.GET();
      if (code <= 0) { snprintf(why, sizeof why, "couldn't reach GitHub (%d)", code); http.end(); continue; }
      if (code == 404) { http.end(); return giveUp(begun, "there's no update file for this board"); }
      if (code != 200 && code != 206) { http.end(); snprintf(why, sizeof why, "GitHub answered %d", code); return giveUp(begun, why); }
      int len = http.getSize();
      uint32_t skip = 0;
      if (!begun) {
        if (code != 200 || len <= 0) { http.end(); return giveUp(false, "GitHub didn't say how big the update is"); }
        total = (uint32_t)len;
        if (!Update.begin(total, U_FLASH)) { http.end(); return giveUp(false, Update.errorString()); }
        begun = true;
      } else if (code == 200) {
        skip = got;                               // the Range was ignored: read past what we already have
      }
      WiFiClient* s = http.getStreamPtr();
      uint32_t heard = millis();
      while (got < total) {
        int a = s->available();
        if (a <= 0) {
          if (!s->connected()) { strlcpy(why, "GitHub closed the connection", sizeof why); break; }
          if (millis() - heard > STALL_MS) { strlcpy(why, "the download stalled", sizeof why); break; }
          delay(5);
          continue;
        }
        int n = s->read(buf, a < (int)sizeof buf ? a : (int)sizeof buf);
        if (n <= 0) { delay(5); continue; }
        heard = millis();
        uint8_t* p = buf;
        if (skip) { uint32_t k = skip < (uint32_t)n ? skip : (uint32_t)n; skip -= k; p += k; n -= (int)k; if (!n) continue; }
        if (got + n > total) n = (int)(total - got);
        if (Update.write(p, n) != (size_t)n) { http.end(); return giveUp(true, Update.errorString()); }
        got += n;
        pct = (int)(100LL * got / total);
      }
      http.end();
    }
    if (!begun || got < total) {
      char m[72];
      if (begun) snprintf(m, sizeof m, "%s at %d%%, even after %d tries", why[0] ? why : "the download stopped", (int)pct, TRIES);
      else strlcpy(m, why[0] ? why : "couldn't reach GitHub", sizeof m);
      return giveUp(begun, m);
    }
    if (!Update.end()) return giveUp(false, Update.errorString());   // checks the whole image before it's used
    pct = 100; set("done");
    return true;
  }

 private:
  // "1.10.0" vs "1.9.2": -1, 0 or 1. A missing version counts as older.
 public:
  static int compareVersions(const char* a, const char* b) {
    if (!a[0]) return -1;
    for (int i = 0; i < 3; i++) {
      long x = strtol(a, (char**)&a, 10), y = strtol(b, (char**)&b, 10);
      if (x != y) return x > y ? 1 : -1;
      if (*a == '.') a++;
      if (*b == '.') b++;
    }
    return 0;
  }
 private:
  void set(const char* s) { strlcpy(state, s, sizeof state); }
  bool fail(const char* m) { strlcpy(err, m, sizeof err); set("failed"); return false; }
  bool giveUp(bool begun, const char* m) {   // the half-written copy is thrown away; the pad keeps running what it has
    if (begun) Update.abort();
    return fail(m && m[0] ? m : "unknown error");
  }
  // "key": "value" from a small, known JSON file
  static bool field(const String& j, const char* key, char* out, size_t n) {
    int i = j.indexOf(String("\"") + key + "\"");
    if (i < 0) return false;
    i = j.indexOf(':', i); if (i < 0) return false;
    i = j.indexOf('"', i); if (i < 0) return false;
    int e = j.indexOf('"', i + 1); if (e < 0) return false;
    strlcpy(out, j.substring(i + 1, e).c_str(), n);
    return true;
  }
};
