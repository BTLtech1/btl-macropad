// BTL Macropad - Improv Wi-Fi over USB serial (what the web installer uses to ask for Wi-Fi).
// Spec: https://www.improv-wifi.com/serial/  Pure logic, PC-testable.
#pragma once
#include <stdint.h>
#include <string.h>

namespace improv {

enum State : uint8_t { STOPPED = 0x00, READY = 0x02, PROVISIONING = 0x03, PROVISIONED = 0x04 };
enum Error : uint8_t { ERR_NONE = 0x00, ERR_INVALID_RPC = 0x01, ERR_UNKNOWN_RPC = 0x02, ERR_UNABLE_TO_CONNECT = 0x03, ERR_UNKNOWN = 0xFF };
enum Type  : uint8_t { TYPE_STATE = 0x01, TYPE_ERROR = 0x02, TYPE_RPC = 0x03, TYPE_RPC_RESULT = 0x04 };
enum Cmd   : uint8_t { CMD_WIFI = 0x01, CMD_STATE = 0x02, CMD_INFO = 0x03, CMD_SCAN = 0x04 };

// A complete, checksum-verified command from the browser
struct Command {
  uint8_t cmd = 0;
  char ssid[33] = "";
  char pass[65] = "";
};

// Feeds bytes one at a time. Returns 1 when `out` holds a valid command,
// -1 on a bad packet (checksum / malformed), 0 otherwise.
struct Parser {
  uint8_t buf[256];
  uint16_t pos = 0;

  int feed(uint8_t c, Command& out) {
    static const char H[] = "IMPROV";
    if (pos < 6) {
      if (c == (uint8_t)H[pos]) { buf[pos++] = c; return 0; }
      pos = (c == 'I') ? 1 : 0;
      if (pos) buf[0] = c;
      return 0;
    }
    buf[pos++] = c;
    if (pos == 7 && buf[6] != 1) { pos = 0; return 0; }          // version must be 1
    if (pos < 9) return 0;
    uint8_t len = buf[8];
    if (pos < (uint16_t)(9 + len + 1)) {
      if (pos >= sizeof(buf)) { pos = 0; return -1; }
      return 0;
    }
    // full frame: header(6) ver type len data[len] checksum
    uint8_t sum = 0;
    for (uint16_t i = 0; i < 9 + len; i++) sum += buf[i];
    uint8_t type = buf[7];
    bool ok = (sum == buf[9 + len]);
    pos = 0;
    if (!ok) return -1;
    if (type != TYPE_RPC) return 0;
    return parseRpc(buf + 9, len, out) ? 1 : -1;
  }

  static bool parseRpc(const uint8_t* d, uint8_t len, Command& out) {
    if (len < 2) return false;
    out = Command();
    out.cmd = d[0];
    uint8_t dlen = d[1];
    if (2 + dlen > len) return false;
    if (out.cmd == CMD_WIFI) {
      if (dlen < 1) return false;
      uint8_t sl = d[2];
      if (3 + sl > 2 + dlen || sl > 32) return false;
      memcpy(out.ssid, d + 3, sl); out.ssid[sl] = 0;
      if (3 + sl < 2 + dlen) {
        uint8_t pl = d[3 + sl];
        if (4 + sl + pl > 2 + dlen || pl > 64) return false;
        memcpy(out.pass, d + 4 + sl, pl); out.pass[pl] = 0;
      }
    }
    return true;
  }
};

// Builds a serial frame. Returns its size.
inline int frame(uint8_t* out, uint8_t type, const uint8_t* data, uint8_t len) {
  memcpy(out, "IMPROV", 6);
  out[6] = 1; out[7] = type; out[8] = len;
  memcpy(out + 9, data, len);
  uint8_t sum = 0;
  for (int i = 0; i < 9 + len; i++) sum += out[i];
  out[9 + len] = sum;
  return 10 + len;
}

inline int stateFrame(uint8_t* out, State s) { uint8_t d = s; return frame(out, TYPE_STATE, &d, 1); }
inline int errorFrame(uint8_t* out, Error e) { uint8_t d = e; return frame(out, TYPE_ERROR, &d, 1); }

// RPC result: [cmd][total len][len s1][s1]...[len sN][sN]
inline int resultFrame(uint8_t* out, uint8_t cmd, const char* const* strs, int n) {
  uint8_t d[250]; int p = 2;
  for (int i = 0; i < n; i++) {
    size_t l = strlen(strs[i]); if (l > 60) l = 60;
    if (p + 1 + (int)l > (int)sizeof(d)) break;
    d[p++] = (uint8_t)l; memcpy(d + p, strs[i], l); p += (int)l;
  }
  d[0] = cmd; d[1] = (uint8_t)(p - 2);
  return frame(out, TYPE_RPC_RESULT, d, (uint8_t)p);
}

}  // namespace improv
