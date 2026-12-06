#include "../BTL_Macropad/ws_proto.h"
#include "../BTL_Macropad/panel_logic.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace ws;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
std::vector<uint8_t> serverFrame(uint8_t op, const std::string& s) {   // unmasked, like WLED sends
  std::vector<uint8_t> f = {(uint8_t)(0x80 | op)};
  if (s.size() < 126) f.push_back((uint8_t)s.size());
  else if (s.size() < 65536) { f.push_back(126); f.push_back(s.size() >> 8); f.push_back(s.size() & 0xFF); }
  else { f.push_back(127); for (int i = 7; i >= 0; i--) f.push_back((uint64_t)s.size() >> (8 * i)); }
  f.insert(f.end(), s.begin(), s.end());
  return f;
}
int main() {
  // Client frame: masked, decodes back to the original
  uint8_t out[300]; const char* cmd = "{\"on\":true,\"bri\":128}";
  size_t n = encode(out, sizeof out, OP_TEXT, (const uint8_t*)cmd, strlen(cmd), 0x37FA213D);
  CHECK(n == 2 + 4 + strlen(cmd));
  CHECK(out[0] == 0x81 && out[1] == (0x80 | strlen(cmd)));
  Decoder d; int r = -1;
  for (size_t i = 0; i < n; i++) r = d.feed(out[i]);
  CHECK(r == OP_TEXT && strcmp(d.msg, cmd) == 0);
  // RFC 6455 example: "Hello" masked with 37 fa 21 3d
  n = encode(out, sizeof out, OP_TEXT, (const uint8_t*)"Hello", 5, 0x37FA213D);
  const uint8_t rfc[] = {0x81, 0x85, 0x37, 0xfa, 0x21, 0x3d, 0x7f, 0x9f, 0x4d, 0x51, 0x58};
  CHECK(n == sizeof rfc && memcmp(out, rfc, n) == 0);
  // 16-bit length
  std::string big(300, 'x');
  uint8_t out2[400]; n = encode(out2, sizeof out2, OP_TEXT, (const uint8_t*)big.data(), big.size(), 1);
  CHECK(out2[1] == (0x80 | 126) && out2[2] == 1 && out2[3] == 44 && n == 4 + 4 + 300);
  CHECK(encode(out, 10, OP_TEXT, (const uint8_t*)big.data(), big.size(), 1) == 0);    // doesn't fit
  // Server pushes WLED state (~2 KB, 16-bit length); parse brightness out of it
  std::string state = "{\"state\":{\"on\":true,\"bri\":77,\"transition\":7,\"ps\":-1,\"pl\":-1,\"lor\":0,\"seg\":[{\"id\":0,\"start\":0,\"stop\":300,\"fx\":6,\"sx\":140}]},\"info\":{\"ver\":\"16.0.1\",\"leds\":{\"count\":300},\"pad\":\"" + std::string(1800, 'p') + "\"}}";
  auto f = serverFrame(OP_TEXT, state); Decoder d2; r = -1;
  for (auto b : f) { int x = d2.feed(b); if (x >= 0) r = x; }
  CHECK(r == OP_TEXT && d2.msgLen == state.size() && !d2.truncated);
  panel::LightState st; CHECK(panel::parseState(d2.msg, st));
  CHECK(st.on && st.bri == 77 && st.speed == 140 && st.fx == 6 && st.playlist == -1);
  // Back-to-back frames: ping then text
  auto p = serverFrame(OP_PING, "hi"); auto t = serverFrame(OP_TEXT, "{\"on\":false,\"bri\":5}");
  std::vector<uint8_t> both = p; both.insert(both.end(), t.begin(), t.end());
  Decoder d3; std::vector<int> ops;
  for (auto b : both) { int x = d3.feed(b); if (x >= 0) ops.push_back(x); }
  CHECK(ops.size() == 2 && ops[0] == OP_PING && ops[1] == OP_TEXT && strcmp(d3.msg, "{\"on\":false,\"bri\":5}") == 0);
  // Oversized frame (64-bit length) is skipped safely, next frame still decodes
  std::string huge(8000, 'z'); auto hf = serverFrame(OP_TEXT, huge); auto nx = serverFrame(OP_TEXT, "ok");
  Decoder d4; std::vector<int> o4; bool trunc = false;
  for (auto b : hf) { int x = d4.feed(b); if (x >= 0) { o4.push_back(x); trunc = d4.truncated; } }
  for (auto b : nx) { int x = d4.feed(b); if (x >= 0) o4.push_back(x); }
  CHECK(o4.size() == 2 && trunc && strcmp(d4.msg, "ok") == 0);
  // Empty close frame
  auto cl = serverFrame(OP_CLOSE, ""); Decoder d5; r = -1; for (auto b : cl) r = d5.feed(b);
  CHECK(r == OP_CLOSE);
  printf(fails ? "%d FAILED\n" : "all websocket tests passed\n", fails);
  return fails != 0;
}
