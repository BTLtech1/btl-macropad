#pragma once
// Makes the firmware smaller (about 35 KB), so new things still fit on the classic ESP32.
//
// The ESP32's ready-made libraries bring along parts the pad never uses. A library part is only put in the
// firmware when something asks for one of its functions by name. The small stand-ins below answer to those
// names first, so the big originals stay out. Every function of a part that anything asks for must be here:
// if one is missing, the build stops with "multiple definition" (it can't make a pad that half works).
//
// Include this from BTL_Macropad.ino only.

#include <stdio.h>
#include "esp_err.h"
#include "esp_event.h"
#include "mbedtls/error.h"
#include "mbedtls/ssl.h"

extern "C" {

// Error numbers as English sentences (mbedtls, 15 KB). They only go to the debug log, which is switched off.
void mbedtls_strerror(int err, char *buf, size_t len) { if (len) snprintf(buf, len, "TLS error -0x%04x", (unsigned)-err); }
const char *mbedtls_high_level_strerr(int) { return nullptr; }
const char *mbedtls_low_level_strerr(int) { return nullptr; }

// The names of the ESP32's own error numbers (7 KB). The number itself is still printed on the USB port.
const char *esp_err_to_name(esp_err_t err) { return err == ESP_OK ? "ESP_OK" : "error"; }
const char *esp_err_to_name_r(esp_err_t err, char *buf, size_t len) {
  if (len) snprintf(buf, len, "error 0x%x", (unsigned)err);
  return buf;
}

// Being an https server (8 KB). The pad only opens https pages (updates), its own page is plain http.
int mbedtls_ssl_handshake_server_step(mbedtls_ssl_context *) { return MBEDTLS_ERR_SSL_FEATURE_UNAVAILABLE; }

// Espressif's phone app for Wi-Fi setup. The pad has its own (setup_portal.h and improv.h). The Wi-Fi library
// listens for this app's messages, which now never come.
void wifi_prov_mgr_deinit(void) {}

}
ESP_EVENT_DEFINE_BASE(WIFI_PROV_EVENT);
