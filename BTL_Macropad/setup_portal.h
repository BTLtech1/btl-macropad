// BTL Macropad - first-time setup over Wi-Fi.
// With no saved Wi-Fi (or when Dial 1 is held down at power-up, or Wi-Fi can't connect),
// the pad makes its own network "BTL-Macropad-xxxx". Join it on a phone; the setup page opens
// (or browse to 192.168.4.1). Enter your Wi-Fi and WLED IP(s), press Save, and it restarts.
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

namespace setup_portal {

const int MAX_HOSTS = 4;

struct Config {
  String ssid, pass;
  String hosts[MAX_HOSTS];
  int hostCount = 0;
};

// "192.168.1.50, 192.168.1.51" -> hosts[]
inline void splitHosts(const String& csv, Config& c) {
  c.hostCount = 0;
  int start = 0;
  while (start <= (int)csv.length() && c.hostCount < MAX_HOSTS) {
    int comma = csv.indexOf(',', start);
    if (comma < 0) comma = csv.length();
    String h = csv.substring(start, comma);
    h.trim();
    if (h.length()) c.hosts[c.hostCount++] = h;
    start = comma + 1;
  }
}

inline String joinHosts(const Config& c) {
  String s;
  for (int i = 0; i < c.hostCount; i++) { if (i) s += ", "; s += c.hosts[i]; }
  return s;
}

inline bool load(Config& c) {
  Preferences p;
  p.begin("btl", true);
  c.ssid = p.getString("ssid", "");
  c.pass = p.getString("pass", "");
  String h = p.getString("hosts", "");
  p.end();
  splitHosts(h, c);
  return c.ssid.length() > 0;
}

inline void save(const String& ssid, const String& pass, const String& hosts) {
  Preferences p;
  p.begin("btl", false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.putString("hosts", hosts);
  p.end();
}

inline String esc(const String& in) {
  String o;
  for (size_t i = 0; i < in.length(); i++) {
    char ch = in[i];
    if (ch == '&') o += "&amp;"; else if (ch == '<') o += "&lt;";
    else if (ch == '>') o += "&gt;"; else if (ch == '"') o += "&quot;"; else o += ch;
  }
  return o;
}

// Blocks until settings are saved (then restarts) or timeoutMs passes (then restarts to retry Wi-Fi).
// idle() runs every loop (used for Wi-Fi setup over USB). hostName is shown after saving.
inline void run(const char* apName, int8_t ledPin, uint32_t timeoutMs, void (*idle)() = nullptr, const char* hostName = "",
                void (*afterRadioOn)() = nullptr) {
  Config cur; load(cur);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName);
  if (afterRadioOn) afterRadioOn();                    // e.g. lower power on weak-antenna boards
  delay(200);
  IPAddress ip = WiFi.softAPIP();

  // Nearby networks for the drop-down
  String options;
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 20; i++) options += "<option value=\"" + esc(WiFi.SSID(i)) + "\">";

  DNSServer dns;
  dns.start(53, "*", ip);
  WebServer server(80);

  String page =
    "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>BTL Macropad setup</title>"
    "<style>body{font-family:system-ui,sans-serif;max-width:420px;margin:24px auto;padding:0 16px}"
    "label{display:block;margin:14px 0 4px;font-weight:600}input{width:100%;padding:10px;font-size:16px;box-sizing:border-box}"
    "button{margin-top:20px;width:100%;padding:12px;font-size:17px;font-weight:600}small{color:#555}</style>"
    "<h2>BTL Macropad setup</h2>"
    "<form method=post action=/save>"
    "<label>Wi-Fi name (2.4 GHz)</label><input name=ssid list=nets required value=\"" + esc(cur.ssid) + "\">"
    "<datalist id=nets>" + options + "</datalist>"
    "<label>Wi-Fi password</label><input name=pass type=password placeholder=\"(unchanged if left blank)\">"
    "<label>WLED light IP(s) (optional)</label><input name=hosts placeholder=\"Found automatically\" value=\"" + esc(joinHosts(cur)) + "\">"
    "<small>Leave blank and the pad uses the first WLED light it finds. Several: separate with commas, e.g. 192.168.1.50, 192.168.1.51</small>"
    "<button>Save &amp; restart</button></form>";

  bool saved = false;
  server.on("/", [&]() { server.send(200, "text/html", page); });
  server.on("/save", HTTP_POST, [&]() {
    String pass = server.arg("pass");
    if (pass.length() == 0) pass = cur.pass;          // keep the old password if blank
    save(server.arg("ssid"), pass, server.arg("hosts"));
    server.send(200, "text/html",
      "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
      "<body style='font-family:system-ui;max-width:420px;margin:24px auto;padding:0 16px'>"
      "<h2>Saved</h2><p>The macropad is restarting and joining your Wi-Fi.</p>"
      "<p>Then switch your phone back to your home Wi-Fi and open <a href='http://" + String(hostName) + ".local'><b>http://" + String(hostName) + ".local</b></a> "
      "to set up the buttons. (If that address doesn't open, look for the macropad's IP in your router.)</p>");
    saved = true;
  });
  server.onNotFound([&]() {                             // captive portal: send everything to the form
    server.sendHeader("Location", String("http://") + ip.toString() + "/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();
  Serial.printf("Setup portal: join Wi-Fi \"%s\", open http://%s\n", apName, ip.toString().c_str());

  uint32_t start = millis(), blink = 0;
  while (true) {
    dns.processNextRequest();
    server.handleClient();
    if (ledPin >= 0 && millis() - blink > 900) { blink = millis(); digitalWrite(ledPin, !digitalRead(ledPin)); }  // slow blink = setup
    if (idle) idle();
    if (saved) { delay(1500); ESP.restart(); }
    if (millis() - start > timeoutMs) ESP.restart();
    delay(2);
  }
}

}  // namespace setup_portal
