#include "../BTL_Macropad/improv.h"
#include <cstdio>
#include <vector>
using namespace improv;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
// What the browser (ESP Web Tools) sends: IMPROV 01 03 len [cmd dlen data] checksum
std::vector<uint8_t> rpc(uint8_t cmd, std::vector<uint8_t> data) {
  std::vector<uint8_t> p = {'I','M','P','R','O','V',1,TYPE_RPC,0, cmd, (uint8_t)data.size()};
  p.insert(p.end(), data.begin(), data.end());
  p[8] = (uint8_t)(2 + data.size());
  uint8_t s = 0; for (auto b : p) s += b; p.push_back(s);
  return p;
}
int run(Parser& P, const std::vector<uint8_t>& bytes, Command& c) {
  int r = 0; for (auto b : bytes) { int x = P.feed(b, c); if (x) r = x; } return r;
}
int main() {
  Parser P; Command c;
  // Wi-Fi settings, spec example layout
  std::vector<uint8_t> d = {12}; const char* ss = "MyWirelessAP"; d.insert(d.end(), ss, ss + 12);
  d.push_back(16); const char* pw = "mysecurepassword"; d.insert(d.end(), pw, pw + 16);
  CHECK(run(P, rpc(CMD_WIFI, d), c) == 1);
  CHECK(c.cmd == CMD_WIFI && strcmp(c.ssid, "MyWirelessAP") == 0 && strcmp(c.pass, "mysecurepassword") == 0);
  // Open network (no password)
  std::vector<uint8_t> o = {4,'c','a','f','e',0};
  CHECK(run(P, rpc(CMD_WIFI, o), c) == 1 && strcmp(c.ssid, "cafe") == 0 && c.pass[0] == 0);
  // State / info requests
  CHECK(run(P, rpc(CMD_STATE, {}), c) == 1 && c.cmd == CMD_STATE);
  CHECK(run(P, rpc(CMD_INFO, {}), c) == 1 && c.cmd == CMD_INFO);
  // Mixed in with log text and junk
  std::vector<uint8_t> noisy; const char* junk = "WiFi connected\nIMPRO hello\n";
  noisy.insert(noisy.end(), junk, junk + strlen(junk));
  auto r = rpc(CMD_INFO, {}); noisy.insert(noisy.end(), r.begin(), r.end());
  CHECK(run(P, noisy, c) == 1 && c.cmd == CMD_INFO);
  // Bad checksum rejected
  auto bad = rpc(CMD_STATE, {}); bad.back() ^= 0x55;
  CHECK(run(P, bad, c) == -1);
  // Parser recovers after a bad packet
  CHECK(run(P, rpc(CMD_STATE, {}), c) == 1);
  // Truncated SSID length is rejected, not overrun
  std::vector<uint8_t> trunc = {40, 'a', 'b'};
  CHECK(run(P, rpc(CMD_WIFI, trunc), c) == -1);

  // Frames we send back verify with the same checksum rule
  uint8_t out[300];
  int n = stateFrame(out, PROVISIONED);
  CHECK(n == 11 && memcmp(out, "IMPROV", 6) == 0 && out[6] == 1 && out[7] == TYPE_STATE && out[8] == 1 && out[9] == PROVISIONED);
  uint8_t s = 0; for (int i = 0; i < n - 1; i++) s += out[i]; CHECK(s == out[n - 1]);
  const char* info[] = {"BTL Macropad", "1.0.0", "ESP32", "BTL Macropad 3f2a"};
  n = resultFrame(out, CMD_INFO, info, 4);
  CHECK(out[7] == TYPE_RPC_RESULT && out[9] == CMD_INFO);
  CHECK(out[10] == 12 + 5 + 5 + 17 + 4);            // total string bytes incl. length bytes
  CHECK(out[11] == 12 && memcmp(out + 12, "BTL Macropad", 12) == 0);
  s = 0; for (int i = 0; i < n - 1; i++) s += out[i]; CHECK(s == out[n - 1]);
  const char* url[] = {"http://192.168.1.160/"};
  n = resultFrame(out, CMD_WIFI, url, 1);
  CHECK(out[8] == 2 + 1 + 21);
  printf(fails ? "%d FAILED\n" : "all improv tests passed\n", fails);
  return fails != 0;
}
