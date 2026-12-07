// BTL Macropad - minimal WebSocket framing for talking to WLED at ws://<light>/ws.
// One always-open connection: commands go out instantly and WLED pushes its state back.
// Pure logic (PC-testable). The TCP part lives in the firmware.
#pragma once
#include <stdint.h>
#include <string.h>

namespace ws {

enum Op : uint8_t { OP_CONT = 0x0, OP_TEXT = 0x1, OP_BIN = 0x2, OP_CLOSE = 0x8, OP_PING = 0x9, OP_PONG = 0xA };

// Client frames must be masked. Returns frame size, or 0 if it doesn't fit.
inline size_t encode(uint8_t* out, size_t cap, uint8_t op, const uint8_t* data, size_t len, uint32_t maskKey) {
  size_t hdr = 2 + (len >= 126 ? 2 : 0) + 4;
  if (len > 65535 || hdr + len > cap) return 0;
  size_t p = 0;
  out[p++] = 0x80 | (op & 0x0F);                 // FIN + opcode
  if (len < 126) out[p++] = 0x80 | (uint8_t)len;
  else { out[p++] = 0x80 | 126; out[p++] = (uint8_t)(len >> 8); out[p++] = (uint8_t)len; }
  uint8_t m[4] = {(uint8_t)(maskKey >> 24), (uint8_t)(maskKey >> 16), (uint8_t)(maskKey >> 8), (uint8_t)maskKey};
  memcpy(out + p, m, 4); p += 4;
  for (size_t i = 0; i < len; i++) out[p + i] = data[i] ^ m[i & 3];
  return p + len;
}

// Server -> client frames, fed one byte at a time.
// feed() returns the opcode when a whole frame has arrived (payload in msg[0..msgLen)),
// or -1 while incomplete. Text frames longer than the buffer are skipped (truncated=true).
struct Decoder {
  enum S : uint8_t { H0, H1, LEN16, LEN64, MASK, BODY };
  S s = H0;
  uint8_t op = 0, lenBytes = 0, maskBytes = 0, mask[4] = {0};
  bool masked = false, fin = true;
  uint64_t need = 0, got = 0;
  static const size_t CAP = 6144;
  char msg[CAP + 1];
  size_t msgLen = 0;
  bool truncated = false;

  void reset() { s = H0; msgLen = 0; truncated = false; need = got = 0; }   // reuse in place (the buffer is 6 KB)

  int done() {
    s = H0;
    if (msgLen <= CAP) msg[msgLen] = 0;
    return op;
  }
  int feed(uint8_t b) {
    switch (s) {
      case H0: fin = b & 0x80; op = b & 0x0F; s = H1; msgLen = 0; truncated = false; return -1;
      case H1:
        masked = b & 0x80; need = b & 0x7F; got = 0; lenBytes = 0; maskBytes = 0;
        if (need == 126) { need = 0; s = LEN16; }
        else if (need == 127) { need = 0; s = LEN64; }
        else s = masked ? MASK : BODY;
        if (s == BODY && need == 0) return done();
        return -1;
      case LEN16:
        need = (need << 8) | b;
        if (++lenBytes == 2) { s = masked ? MASK : BODY; if (s == BODY && need == 0) return done(); }
        return -1;
      case LEN64:
        need = (need << 8) | b;
        if (++lenBytes == 8) { s = masked ? MASK : BODY; if (s == BODY && need == 0) return done(); }
        return -1;
      case MASK:
        mask[maskBytes++] = b;
        if (maskBytes == 4) { s = BODY; if (need == 0) return done(); }
        return -1;
      case BODY: {
        uint8_t v = masked ? (b ^ mask[got & 3]) : b;
        if (msgLen < CAP) msg[msgLen++] = (char)v; else truncated = true;
        if (++got >= need) return done();
        return -1;
      }
    }
    return -1;
  }
};

}  // namespace ws
