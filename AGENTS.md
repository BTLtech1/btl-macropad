# Notes for AI coding assistants (and humans in a hurry)

Read [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) first: it maps every file and has step-by-step recipes for the common changes (new toy mode, new key action, new board).

## What this is

Firmware for an ESP32 pad with 2 dials and up to 15 keys that controls WLED lights over Wi-Fi. Arduino sketch in `BTL_Macropad/`, PC unit tests in `tests/`, public install page in `web/`. Users are hobbyists, many of them beginners: keep all user-facing text plain and jargon-free.

## Build and test

Toolchain (versions are pinned in `.github/workflows/build.yml`; match them):

```bash
arduino-cli core install esp32:esp32@2.0.9 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install ArduinoJson@7.4.2
```

Before every commit:

```bash
# 1. Unit tests (needs g++; pass ArduinoJson's src folder if it isn't in ~/Arduino/libraries)
tests/run.sh

# 2. Both boards must compile
arduino-cli compile --fqbn esp32:esp32:esp32 BTL_Macropad
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc BTL_Macropad

# 3. Stack check: must print no "frame size" warnings for files in BTL_Macropad/
arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all \
  --build-property "compiler.cpp.extra_flags=-Wframe-larger-than=2048" BTL_Macropad 2>&1 | grep "BTL_Macropad/.*frame size"

# 4. If you touched web_page.h: syntax-check its JavaScript
python3 -c "import re;open('/tmp/page.js','w').write(re.search(r'<script>(.*)</script>',open('BTL_Macropad/web_page.h').read(),re.S).group(1))" && node --check /tmp/page.js
```

## Releasing

- Bump `FW_VERSION` at the top of `BTL_Macropad.ino` for every change that reaches users.
- Pushing to `main` **is** the release: the workflow builds, publishes to GitHub Pages, and every pad offers the update within a day. There is no staging step, so don't push anything untested.
- Don't edit `build_id.h`; the workflow overwrites it with the commit id.

## Traps that have already bitten

1. **Auto-generated prototypes.** Arduino inserts declarations for every function in the `.ino` near the top of the file, and newer `arduino-cli` versions (as on GitHub) put them *above* structs defined later. A free function in the `.ino` that takes or returns a struct defined in the `.ino` can compile locally and fail on GitHub. Make it a member function, or define the type in a header.
2. **8 KB loop stack.** `cfg::Config` is about 11 KB and `ws::Decoder` about 6 KB. Never create either as a local variable or pass by value; use the globals (`conf`, `confScratch`). The stack check above catches this.
3. **Never block the loop.** No `delay()` or long network calls in anything `loop()` calls: the pad drops dial clicks. Use a step-at-a-time state machine (see `ledLoop()`) or a task (see `updTaskFn`).
4. **Arduino macro clashes.** `BIN`, `HEX`, `DEC`, `LOW`, `HIGH` and friends are macros; `link` clashes with a POSIX function. Don't use them as names (see the `OP_*` enum in `ws_proto.h`, `live` instead of `link`).
5. **Mode numbers are saved.** `toy::Mode` and `cfg::Act` values are stored in users' settings. Only add new entries at the end, before `Count`. `Mode::Wander` is retired but keeps its number. Keep `cfg::TOY_MODES` equal to `toy::Mode::Count` (a `static_assert` enforces it), and keep the `TOYS` array in `web_page.h` in the same order.
6. **The settings page is one C++ raw string** (`R"BTLPAGE(...)BTLPAGE"` in `web_page.h`). It can't contain the text `)BTLPAGE"`, and it must work with no internet: no CDN scripts, fonts or images.
7. **Logic headers stay Arduino-free.** `toy_logic.h`, `config.h`, `panel_logic.h`, `ws_proto.h` and `improv.h` are compiled by g++ in the tests. `btlvm.h` (the board pattern player) is a copy of `btl-patterns/board/btlvm.h`: change it there and copy it over; Stored patterns (`/p/<id>.btlp` on LittleFS, `/api/patterns...`, the `patnext` action) are played by it through the same path as streamed frames; `/api/vmbench` times the stored ones. Don't include `Arduino.h` or call `millis()`, `Serial`, `String` etc. in them; pass values in.
8. **Settings must stay backward compatible.** Pads update over Wi-Fi and keep their old `/config.json`. New fields need a sensible default when missing, and `fromJson()` must clamp bad values rather than trust them.
9. **ESP32-C3 differences.** Fewer pins, LED on GPIO 8 (inverted), Wi-Fi transmit power lowered in `applyTxPower()` (the SuperMini's antenna needs it), bootloader at flash offset 0x0 instead of 0x1000.
10. **The update file is the app only.** Wi-Fi updates and the `…-update.bin` files contain just the app image (flash offset 0x10000). The full images on the install page also contain the bootloader and partition table and erase settings.
11. **WLED realtime limits.** UDP packets carry at most 489 LEDs (`toy::DNRGB_MAX`); frames are capped at `MAX_LEDS` (1200). WLED must have "Receive UDP realtime" on.
12. **Tests assert exact behavior.** Changing toy step sizes, mode counts or defaults will fail tests on purpose. Update the test with the change and say why in the commit.

## Conventions

- Comments explain *why*, in plain words, next to the code they describe.
- User-facing text (settings page, README, install page): short sentences, no jargon, say what the user sees ("the blue LED blinks twice").
- No new libraries without a strong reason: the firmware is at about 86% of the app partition on the ESP32.
- Don't put real IP addresses, Wi-Fi names or device ids in examples.

## Played patterns from the website

While the settings page streams a pattern that reads the dials, it adds `?dials=N` to each `/api/frame` (1 = the dial, 2 = the second dial). The pad then counts those dials in `streamTurn`, `streamTurn2` and `streamTap2` (see `streamDialOf`) instead of running their usual jobs, and returns them in the frame's reply as `d`, `d2`, `t2`. "The dial" is the toy dial, or the first dial when neither is the toy dial. Stored patterns never take the dials.

## USB keyboard (S3 only)

The S3 firmware is built with `USBMode=default` (TinyUSB), which makes `HAS_KB` 1 in the sketch. Key names and
the US typing table are plain look-ups in `config.h` (`parseKeys`, `asciiKey`, `mediaUsage`), tested in
`tests/test_config.cpp`. Keys go into a small queue (`kbPut`) and `kbLoop()` sends one report per pass, so typing
never blocks the loop. Rule to keep: keyboard actions run only from a real press or turn (`webAct` is set while
a page request runs, and `/api/test` and `/api/key` refuse them).

## Sleep when idle

`idleSleep()` in the sketch: light sleep with Wi-Fi off, woken by a level change on any assigned key or dial
pin, then `ESP.restart()` so it comes back through the normal start-up. On every board. The setting is `sleepMin` (0 = never).

## The settings page is stored packed

`BTL_Macropad/web_page.h` is the page as you edit it. The firmware includes `web_page_gz.h`, the same page
gzip-compressed (about 35 KB for 100 KB), and sends it with `Content-Encoding: gzip`. **After every change to
`web_page.h`, run `python3 tools/pack_page.py` and commit both files**; the GitHub build fails if they don't
match. This is what keeps the classic ESP32 build inside its 1,310,720-byte slot (about 65 KB spare in
December 2026), so every board gets every feature except the USB keyboard, which needs the S3's own USB.

## Battery level

`batPin` / `batMode` in the settings; `cfg::batRead()` and `cfg::batPercent()` in `config.h` turn a pin reading
into "on USB" or a cell voltage and percentage (tested in `tests/test_config.cpp`); `batLoop()` reads the pin.
`idleSleep()` doesn't sleep while `batRead().usb` is true.
