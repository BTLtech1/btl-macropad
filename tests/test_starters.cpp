// The patterns a brand new pad starts with: every one is a good board file that this pad's player can run.
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>
#include <cmath>
#include <ArduinoJson.h>
#include "../BTL_Macropad/btlvm.h"
#include "../BTL_Macropad/starters.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main() {
  CHECK(starters::COUNT == 8);                       // the pad keeps 12, so 4 places stay free
  std::set<std::string> ids; size_t total = 0;
  for (int i = 0; i < starters::COUNT; i++) {
    const starters::Starter& s = starters::ALL[i];
    total += s.len; ids.insert(s.id);
    for (const char* c = s.id; *c; c++) CHECK((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '-');   // the pad's rule for names (storedIdOk)
    CHECK(s.len > 24 && s.len <= 24 * 1024 && memcmp(s.data, "BTLP", 4) == 0 && s.data[4] == 1);
    size_t ml = s.data[5] | (s.data[6] << 8);
    JsonDocument meta; CHECK(7 + ml < s.len && !deserializeJson(meta, (const char*)s.data + 7, ml));
    CHECK(strcmp(meta["id"] | "", s.id) == 0 && strlen(meta["name"] | "") > 0 && !(meta["flashing"] | false));
    for (int leds : {1, 30, 150, 300}) {
      std::vector<uint32_t> mem(32768 / 4);          // the least memory the pad ever gives the player
      btl::Vm* vm = new btl::Vm();
      vm->begin(mem.data(), mem.size());
      bool ok = vm->load(s.data + 7 + ml, s.len - 7 - ml) && vm->setLayout(btl::STRIP, leds, nullptr, nullptr, 1, leds);
      for (JsonPair kv : meta["params"].as<JsonObject>()) vm->setParam(kv.key().c_str(), kv.value().as<float>());
      ok = ok && vm->start(7);
      float most = 0;
      for (int f = 0; ok && f < 300; f++) { ok = vm->frame(1.0f / 30, f / 30.0f); for (int k = 0; ok && k < leds * 3; k++) most = fmaxf(most, vm->leds[k]); }
      if (!ok || most <= 0) { fails++; printf("FAIL: %s on %d LEDs: %s\n", s.id, leds, vm->error ? vm->error : "stayed dark"); }
      delete vm;
    }
  }
  CHECK(ids.size() == (size_t)starters::COUNT);
  printf("%d starter patterns, %u bytes\n", starters::COUNT, (unsigned)total);
  printf(fails ? "test_starters: %d FAILED\n" : "test_starters: all passed\n", fails);
  return fails ? 1 : 0;
}
