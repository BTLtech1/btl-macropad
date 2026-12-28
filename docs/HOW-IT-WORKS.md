# How the BTL Macropad works

A guide to the code for people (and AI assistants) who want to change it. For what the pad *does*, see the [README](../README.md). For build commands and pitfalls, see [AGENTS.md](../AGENTS.md).

## The big picture

The pad is an ESP32 with dials and keys wired to it. It joins your Wi-Fi and talks to [WLED](https://kno.wled.ge/) lights on the same network. It never talks to a cloud service, except to download its own updates from GitHub Pages.

```
 dials + keys ──► ESP32 firmware ──► WLED light(s) over Wi-Fi
                    │    ▲
                    ▼    │
         settings page in your browser (served by the pad itself)
```

It reaches a WLED light three ways:

| Way | Used for | Where |
|---|---|---|
| **WebSocket** `ws://<light>/ws` | Commands to the main light (light 1), and hearing its state back (brightness, effect, on/off) | `WledLink live` in the `.ino`, frames in `ws_proto.h` |
| **HTTP** `POST /json/state` | Commands to every other light, and the fallback when the WebSocket is down | `postOne()`, `postEverywhere()` |
| **UDP realtime** port 21324 (WLED's "DNRGB" format) | The light toy: about 50 full pictures of the strip per second | `sendStrip()`, `toy::buildDnrgb()` |

## Where things live

All firmware is in `BTL_Macropad/`. Most logic sits in header files that **don't use any Arduino functions**, so they compile and run on a PC for testing.

| File | What it holds | Tested on a PC? |
|---|---|---|
| `BTL_Macropad.ino` | The glue: pins, Wi-Fi, the main loop, sending to WLED, the web server | No (needs the board) |
| `toy_logic.h` | The light toy: physics and drawing for every mode | Yes |
| `config.h` | Settings: the list of actions, dial roles, boards and their pins, reading/writing settings as JSON | Yes |
| `panel_logic.h` | Small helpers: counting dial clicks, button press/hold, reading WLED's state, building WLED commands | Yes |
| `web_page.h` | The whole settings page (HTML, CSS and JavaScript) as one text block | Syntax-checked |
| `ws_proto.h` | WebSocket frame encoder and decoder | Yes |
| `improv.h` | Improv protocol: the web installer hands over Wi-Fi details over USB | Yes |
| `setup_portal.h` | The pad's own Wi-Fi network and setup page, for when it has no Wi-Fi | No |
| `updater.h` | Checking for and installing updates over Wi-Fi | No |
| `build_id.h` | The commit the firmware was built from (`"dev"` locally; the GitHub build overwrites it) | – |

Outside the firmware:

- `web/`: the public install page (`index.html`) and the installer's manifest.
- `tests/`: PC unit tests. Run them with `tests/run.sh`.
- `.github/workflows/build.yml`: runs the tests, builds both boards, and publishes the install page and update files to GitHub Pages.

## The main loop

`loop()` in the `.ino` runs about a thousand times a second and never waits on anything for long. Each pass:

1. `handleDials()`: collects dial clicks and acts on them.
2. `handleButtons()`: checks the dial pushes and the keys.
3. `sendPending()`: sends brightness/speed/effect changes, rate-limited.
4. `runToy()`: if the toy is playing, advances it one frame and sends it.
5. `live.poll()`: reads anything the main light sent over the WebSocket.
6. `server.handleClient()`: answers the settings page.
7. Housekeeping: LED blinks, Wi-Fi watchdog, daily update check, finding new lights.

**Rule: nothing in the loop may block.** A `delay()` or a slow network call there makes the pad miss dial clicks. LED blinks, for example, are done by `ledLoop()` a step at a time, and update checks run in their own task (`updTaskFn`).

## What happens when you turn a dial

1. **Interrupt.** Each dial's two pins (A and B) trigger `encISR()` on every change. It feeds the pin states to `panel::DetentCounter`, which turns the raw signal into whole clicks. It handles contact bounce, and "half-step" dials that only make half a signal cycle per click.
2. **Collect.** `handleDials()` takes the clicks counted since last time, flips the sign if the dial is set to "reverse", and applies `panel::accelSteps()`: clicks arriving quickly count double or quadruple.
3. **Act on the dial's role** (`cfg::Role`):
   - **Brightness / Speed / Effect / Palette:** update the local copy of the light's state and mark it to be sent. `sendPending()` sends it a moment later, so a fast spin becomes a few messages, not hundreds.
   - **Toy:** start the toy if needed and pass the clicks to `game.input()`.
   - **The other dial while the toy plays:** `game.input2()` (see "Both dials" below).

Turns from the settings page's "Play with your mouse" box arrive at `/api/turn` and are added to `webClicks[]`, which `handleDials()` picks up the same way, minus the acceleration.

## Keys, pushes and actions

`panel::Button` debounces a pin and reports a **short press** or a **hold**. Every key and dial push has two `cfg::Action`s, one for each.

An `Action` is a type (`cfg::Act`: preset, color, toy mode, sleep timer, web address…) plus a number and some text. `runAction()` in the `.ino` is one big `switch` that carries them out. Most build a small WLED JSON command with `cfg::wledBody()` and send it.

Multi-click handling lives in `handleButtons()`:

- **Toy dial:** each push steps to the next mode at once. Two or three quick pushes then undo those steps and do "next light" or "reset" instead (settings `toyLightClicks`, `toyResetClicks`).
- **The other dial while the toy plays:** a single push waits 350 ms to see if it becomes a double-click (which hands the dial back to its normal job).

## The light toy

The toy is a tiny game engine in `toy_logic.h`, in three parts:

```
game.input(clicks)   ──►  changes targets / speeds for the current mode
game.step(dt)        ──►  moves everything forward by dt seconds
toy::render(game, frame, dt)  ──►  draws the strip into an RGB buffer
```

`runToy()` calls `step` and `render` about 50 times a second, then `sendFrame()` sends the picture.

- **State.** One `toy::Toy` object (`game`) holds everything: `pos`, `vel`, `target` for the main dot, plus arrays for sparks, particles and per-LED "heat" that different modes reuse.
- **Modes.** `toy::Mode` lists them. Each mode has a branch in `input()`, usually its own `stepXxx()` function, and either its own `renderXxx()` or the shared dot-with-trail renderer at the end of `render()`.
- **Trails.** The frame buffer is kept between frames. Most modes fade it a little each frame and draw on top, which is what makes trails.
- **Self-play.** With `conf.selfPlay` on, `stepBot()` in `toy_logic.h` plays the games `canSelfPlay()` lists, using the same moves a dial or a key makes. `hands[0]` and `hands[1]` count the seconds since each dial was turned (a key counts as the first dial): under 15 that part is a person's. Nothing may flash more than 3 times a second while it plays itself (BTL-Patterns' tests measure it).
- **Room.** The classic ESP32's update slot is nearly full. `smaller.h` keeps library parts the pad never uses (error texts, being an https server, Espressif's Wi-Fi setup app) out of the firmware, which saves about 35 KB.
- **Ending.** The toy stops 8 seconds after the last input, once `game.moving()` says everything is still. WLED then returns to its normal effect by itself, because each UDP packet carries a short timeout.

### Sending the picture

`sendFrame()` handles the three "Plays on" choices (`toyTarget`):

- **One light:** the frame goes to that light.
- **All lights, same picture:** the frame is stretched or squeezed to each light's LED count with `toy::scaleStrip()`. When shrinking, it keeps the brightest LED of each group so single dots don't vanish.
- **All lights as one long strip:** the toy runs at the combined length and each light gets its slice.

`sendStrip()` splits a frame into UDP packets of at most 489 LEDs (WLED's limit per packet).

Before the toy takes over a light, `prepareLight()` pauses a running playlist (remembering it for later), clears WLED's "live override", and turns the light on.

### Both dials

While the toy plays, the dial that isn't the toy dial calls `game.input2()`. What that does depends on the mode: a second player from the far end (Follow), a second swarm, a launcher at the far end (Fireworks), an eraser (Draw & erase), or a setting such as tail length, gravity or rain amount. `game.alt2` switches Draw & erase's second dial between eraser and trail length.

## Settings and storage

- **`cfg::Config`** (in `config.h`) is the whole configuration: lights, two dials, up to 15 keys, toy options.
- It's saved as JSON in **`/config.json`** on the board's flash file system (LittleFS). `cfg::toJson()` and `cfg::fromJson()` convert it, and `fromJson` cleans up anything out of range.
- **Wi-Fi name and password, the list of light addresses, and a few small values** (current toy mode, toy target, dial type) live in **Preferences** (namespace `btl`), because the setup page and installer write them too.
- `Config` is about 11 KB, so it is **never put on the stack**: there are two global copies, `conf` (in use) and `confScratch` (being edited by the settings page).
- Changing pins restarts the pad (`cfg::pinsChanged()`), because interrupts are attached at start-up.

## The settings page and its web addresses

`web_page.h` is a single page. The browser loads it once from `/`, then talks to the pad through small JSON endpoints, all defined in `setupWeb()`:

| Address | What it does |
|---|---|
| `GET /api/meta` | Board name, which pins are usable, limits |
| `GET /api/config` · `POST /api/config` | Read / save all settings |
| `GET /api/status` | Polled every few seconds: version, toy state, update state, found lights and their names |
| `POST /api/test` | Run one action now (the "Test" buttons, mode buttons) |
| `POST /api/turn` · `POST /api/push` | Turn or push a dial from the page ("Play with your mouse") |
| `POST /api/frame` (`?start=1` first) · `POST /api/frame/stop` | A BTL Patterns pattern running on the page: body is base64 RGB. Played like the toy (same light, toy part, flip); ends after 3 s without frames, when the toy starts, or when a key picks another look. Replies `{"ok":true,"len":N}` or `{"ok":false,"stopped":"why"}` |
| `POST /api/key` | Press a key (or its hold action) from the page's pad simulator: `{"k": index, "hold": bool}` |
| `GET /api/pins` | Live pin levels and change counts (Wiring checker, "Your pad" diagram) |
| `GET /api/debug` | Dial and toy diagnostics |
| `GET /api/looks` · `POST /api/looks` | Notepad: list remembered looks; show, delete or add one (stored in `/looks.json`) |
| `POST /api/discover` | Look for WLED lights again |
| `GET /api/wled?p=…` | Effect, palette and preset names from the main light, for the drop-downs |
| `POST /api/wifi` · `POST /api/reset` | Change Wi-Fi, factory reset |
| `POST /api/update/check` · `POST /api/update/run` | Check for / install an update over Wi-Fi |
| `POST /update` | Install an update from an uploaded file |

If a page password is set, every endpoint needs it (`authed()`, HTTP basic auth, user `btl`).

## First-time setup

1. **Web installer.** `web/index.html` uses ESP Web Tools to flash the board over USB, then sends the Wi-Fi name and password over the same cable using Improv (`improv.h`, `improvHandle()`).
2. **Or the pad's own network.** With no Wi-Fi saved (or Dial 1 held at power-up, or Wi-Fi failing), `runPortal()` starts a network called `BTL-Macropad-xxxx` with a setup page (`setup_portal.h`).
3. **Finding lights.** `discoverLights()` asks the network for WLED devices (mDNS `_wled._tcp`), and `fetchInfo()` asks each for its name and LED count.
4. **Finding the pad.** It answers to `btl-macropad-xxxx.local` and to plain `btl-macropad.local` (`genericName()`).

## Updates over Wi-Fi

1. Every push to `main` runs the GitHub workflow. It builds both boards and publishes to GitHub Pages: full images for the installer, app-only `…-update.bin` files, and `version.json` with the version and commit.
2. The pad fetches `version.json` once a day (`Updater::check()`). If the version is newer, or the same version from a different commit, the settings page shows **Update ready**. It never offers an older version.
3. **Update now** downloads the update file into the board's spare slot (`Updater::run()`) and restarts. Settings are kept because they live in a different part of the flash.

## Recipes

### Add a toy mode

1. `toy_logic.h`: add it to `enum class Mode` **before `Count`, at the end** (saved settings store the number, so never reorder).
2. `toy_logic.h`: handle it in `input()`; add a `stepXxx()` and call it from `step()` if it needs its own physics; add a `renderXxx()` case in `render()` or let it use the shared renderer; make sure `moving()` returns false when it's at rest. Optionally give the second dial a job in `input2()`.
3. `config.h`: bump `TOY_MODES` (a `static_assert` in the `.ino` checks it matches).
4. `web_page.h`: add its name to the `TOYS` array (same position as the enum), a line in the `SECOND` map, and a sentence in the Light toy help text.
5. Tests: add a case to `tests/test_modes.cpp` or `test_dual.cpp`, and update the mode-count checks in `test_modes.cpp` and `test_toy.cpp`.
6. Docs: the mode table in `README.md` and the list in `web/index.html`.

### Add a key action

1. `config.h`: add it to `enum class Act` (before `Count`) and to the action table next to it (id string and label). If it's a plain WLED command, add it to `wledBody()`.
2. `BTL_Macropad.ino`: add a `case` in `runAction()` if it needs more than a WLED command.
3. `web_page.h`: add it to the `ACTS` list, any extra input fields in `actEditor()`, and a short label in `actText()`.
4. Tests: `tests/test_config.cpp` checks that actions survive save and load.

### Support another board

1. `config.h`: add a pin list and a `BOARDS` entry (usable pins, risky pins, LED pin).
2. `BTL_Macropad.ino`: pick its `BOARD_ID` from the chip type near the top.
3. `.github/workflows/build.yml`: add a compile line, a `merge_bin` line (check that chip's bootloader offset) and the two files to copy.
4. `web/manifest.json`: add a build entry for the chip family. `updater.h` builds the download name from the board id.
5. `README.md` and `web/index.html`: list the board and its pins. `tools/make_wiring.py` draws the wiring diagrams in `web/` (all but the ESP32 DevKit's); run it again after changing a board's default pins.
