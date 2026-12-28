# BTL Macropad

A Wi-Fi knob-and-button pad for [WLED](https://kno.wled.ge) lights, with a built-in light toy.
Every button is set up from your phone, so there's no code to edit.

**Install from your browser: [btltech1.github.io/btl-macropad](https://btltech1.github.io/btl-macropad/)**
Plug in the board, click Install, and it asks for your Wi-Fi when it's done.

- **Boards:** ESP32 DevKit (30 or 38 pin) or ESP32-C3 SuperMini
- **Parts:** EC11 rotary encoders (with push), keyboard-style switches, hookup wire. No resistors.

![Light toy modes, simulated](images/toy-modes.png)

## Features

- **Settings page on the pad** (`http://btl-macropad-xxxx.local`): each key gets a press action and a hold action, and each dial gets turn, push and hold actions.
  - Actions: WLED preset, save the current look to a preset, cycle through presets, all WLED lights on/off (optionally your Shelly plugs too, under Settings → Other lights), one light on/off, sleep timer, pause, set color, effect or palette, brightness, start/stop/next toy mode, toy next light, custom WLED JSON, and call web addresses (several per key: Shelly plugs, Home Assistant and more, see [Beyond WLED](#beyond-wled-smart-plugs-home-assistant-and-more)). **+ And also** gives a press or hold more than one action.
  - Dials can turn: brightness, the light toy, effect speed, step through effects or palettes, or one of the effect's other settings (intensity, custom 1-3). For WLED's PS Hourglass, "custom 1" with 32 per click steps through its colour modes.
  - A **Test** button next to every action. Preset, effect and palette names are read from your light.
- **Finds WLED lights** on your network automatically. "All lights on/off" reaches every one.
- **Instant response:** the pad keeps a live connection (WebSocket) to your main light, so turning a dial goes out immediately, and WLED pushes its state back.
- **Light toy:** the pad draws the animation itself and streams it to WLED's realtime mode at 50 fps. Running WLED playlists pause while you play and restart afterwards.
  - **Plays on** one light, all lights with the same picture (scaled to each strip), or all lights joined end to end as one long strip. A "Toy: next light (or all)" key switches while you play.
- **Sleep timer:** one press and every WLED light fades out and turns off after a set time (45 min by default, up to 255). It runs on the lights themselves (WLED nightlight); press again to cancel.
- **Pause:** hold Dial 1 to freeze all motion: the light toy stops where it is and every WLED light's effect freezes. Hold again (or turn the toy dial, or press any key) to carry on.
- **Works with both kinds of EC11 dial:** "half-step" dials that would otherwise skip every other click are detected after you've turned them a little, and every click counts from then on.
- **Wiring checker:** shows live which pin each switch is really on. A wrong pin is a setting, not a resolder.
- **Wi-Fi setup three ways:** over USB right after installing, a phone setup network (`BTL-Macropad-xxxx`), or Settings → Change Wi-Fi. Hold Dial 1 while plugging in to get the phone setup network back.
- **Play with your mouse:** on the settings page, click the "Play with your mouse" box and your mouse wheel becomes the toy dial (Shift + scroll = the other dial, click = next mode, or drag on a phone). Try the light toy before you've wired a single dial. On a phone there are two drag boxes, so two people can play at once (tick **Reverse this box** for whoever faces the other way).
- **BTL Patterns library (preview):** light patterns you can try on a virtual strip, with a strobe check and a power estimate for each, and share as a file or a link. [Open the library](https://btlstudios.org/patterns/) · [source and how patterns work](https://github.com/BTLtech1/BTL-Patterns)
- **Patterns on your lights:** the settings page has a **Patterns** section with the [BTL Patterns](https://github.com/BTLtech1/BTL-Patterns) library. Pick a pattern, press **Play on my lights**, and it plays where your light toy plays (needs internet; keep the page open while it plays). The pattern runs sealed off in your browser; the pad only passes its colours on to WLED. **Play on my lights** on the patterns website opens your pad's page at that pattern.
- **Pad simulator:** the settings page also shows the pad itself. Tap a key, hold it for its hold action, drag round a dial to turn it, tap it to push. Works from any phone on your Wi-Fi, no computer needed.
- **Where the toy plays, and corners:** for each light, the settings page can limit the toy to part of the strip (say, up to a corner; the rest stays dark while it plays) and list the LED numbers where the strip turns a corner. Music bars treat the corners as walls: either the bars are shared out across the walls with none going round a corner, or every wall shows all the bars. The LED finder mode finds the numbers.
- **Which light:** the keys and dials normally act on all your lights at once. Give a key the "Which light: step to the next" action and each press narrows that to one light, then the next, then back to all; effects, presets, colours and brightness then go to just that light. The light that's picked winks, so the room tells you which it is. Hold the key and every other light dims for as long as it's held; hold it and press key 1-9 to jump straight to that light. "Which light: pick one" puts a fixed light (or all) on a key of its own, and the settings page has the same choice as a drop-down.
- **Notepad:** give a key the "Notepad: remember this look" action and the pad writes down what the light is showing (effect, palette, colours, speed, brightness, or the toy mode). The list is on the settings page, survives unplugging, and each note has a **Show it** button.
- **Music mode:** give a key the "Music mode" action and one press switches every light to a sound-reactive WLED effect; press again and they go back to what they were showing. The first press also turns on "receive sound" in each light's own WLED settings (AudioReactive, sync mode Receive), so nobody has to open them. The sound has to come from somewhere on the network: an app on a computer that streams what it is playing (for example [WledSRServer](https://github.com/Victoare/SR-WLED-audio-server-win) on Windows), or a WLED light with a microphone set to send. Needs WLED 0.15 or newer on an ESP32.
- **Presets are safe:** saving a preset from the pad needs Dial 1 pushed in while you hold the key, so a leaned-on key can't overwrite one.
- **Map my pad:** built your own layout? Click **Map my pad**, press every key in order, then turn and push each dial, and the pins are filled in for you. **Detect pin** does the same for one key.
- **Your pad at a glance:** the settings page draws your dials and keys as seen from the front, with what each one does and which pin it's wired to, and lights them up as you press them. Lights show the names you gave them in the WLED app. Change a strip's length in the WLED app and the toy picks it up the next time it starts.
- **Wi-Fi power setting:** full, automatic (as low as the signal allows), medium, low or lowest.
- **Easy to find:** every pad answers to `http://btl-macropad.local` as well as its own `btl-macropad-xxxx.local`, and the install page has an **Open my pad** button.
- **Updates over Wi-Fi:** the pad checks GitHub once a day and the settings page shows **Update ready**; tap **Update now** and it downloads and installs the new version itself, keeping your settings (or Settings → Update firmware → Check for updates). Optional page password. Hold both dials 10 s to erase everything.

## Light toy modes

Push the toy dial to start the toy, where you left it; each push after that steps to the next mode (the blue LED blinks the mode number). Turning the toy dial only plays the toy while it is on. With the toy off, turning it shifts the colour of whatever is showing: a pattern the pad is playing has its whole picture turned round the colour wheel, and a WLED look has its main colour turned (looks that take their colours from a palette don't change). One extra, **Swing** (a pendulum you pump by turning in rhythm), is off the dial because it plays much like Spring: start it from a key or from "More toys" on the website.

| Mode | How to play |
|---|---|
| Ball | Flick the dial: it flies, slows and bounces off the ends |
| Follow | The light tracks the dial exactly |
| Paint | Leaves a rainbow trail that stays |
| Fireworks | Flick to launch (harder = higher), turn to steer, it bursts into sparks |
| Spring | Turn to stretch the band; stop and it snaps back and wobbles |
| Bounce | LED 0 is the floor: turn one way to throw the ball up, the other way to slam it down so it bounces higher |
| Campfire | Turn to stoke the fire; it dies down if you stop |
| Rain | Drops twinkle; the dial blows the wind |
| Swarm | Fireflies chase the dial position |
| Rain vs Fire | Blue from one end, red from the other; the dial moves where they clash, with bigger explosions near the ends |
| Draw & erase | Turn to draw a rainbow trail; go back over it and it erases from the tip |
| Laser pointer | One red LED, no trail: flick to make it dart, creep it with the second dial (cats chase it) |
| Pac-Man | Plays by itself, modelled on the WLED effect: Pac-Man runs up the strip eating dots with four ghosts in a tight row behind him; a power dot turns them blue and he chases them back to the start. The toy dial speeds him up one way (up to a third faster, enough to catch one or two; everything pauses for a second and the eaten ghost runs home as a pair of eyes) and gently slows him down the other way (keep at it and the ghosts catch him and the game restarts). The second dial hurries the ghosts |
| Beams | Plays by itself: beams in random colours, lengths and speeds cross the strip from both ends. Where two overlap they blend into a new colour (never white), and some of them slow down while passing through each other (the rest go straight through). The toy dial sets their speed, the second dial how many |
| Fusion | Plays by itself until you join in: big balls bounce and blend colour with every bump (sparks show the colour they are heading for); two close enough in colour merge, and a ball that grows to five turns unstable: it only bounces from then on, and shatters at once or after one or two more hits. Turn the toy dial to take over a ball (white core) and ram the others to absorb them. The second dial sets how fast the rest drift |
| Pinball | Each dial is a paddle (white, red edges) at one end. Knock the balls about. Force a paddle back into its corner to wind up the plunger, then turn it back out to fire: the ball it launches goes hot and flies through the others, mixing colours; if it reaches the far paddle still hot, a new ball pops out. Pack all the balls into one block and it explodes into white light and specks of colour that dissolve |
| Pong | A bouncy ball between a paddle at each end. Flick your dial out to swing as the ball arrives: the harder the swing the faster it flies back, and it slows as it rolls. Ball too fast? Turn your dial back into your own wall twice to fire an ice shard: if it meets the ball, the ball slows right down and stays pale blue and slow for a few seconds (then it recharges). Miss and the other side scores; first to 5. The computer plays the far end until someone turns the second dial |
| Music | Follows what a computer is playing, using the BTL Music app (`pc-app/`) on the same Wi-Fi. Bass hits, claps, hi-hats, soft notes and chord changes each get their own light, over a glow in the chord's colour. Calm by design: no white flashes, everything fades in and out, each kind of event at most about three times a second. The toy dial sets how big the hits are, the second dial the glow |
| Music bars | The BTL Music app again, as level bars: the strip is split into sections with dark gaps, one bar per pitch range from bass to treble, each with a peak marker that sinks slowly. The toy dial sets how tall the bars reach, the second dial how many bars (2 to 8) |
| Matrix | Plays by itself: green code rain. Pale-green heads fall along the strip leaving green trails that fade and flicker. The toy dial sets the speed, the second dial how many drops; click the second dial and it sets the trail length instead |
| LED finder | For setting up: one bright LED that the toy dial moves one LED a click (the second dial ten; click it for a red light instead of white), with a faint mark every 50 LEDs. The settings page shows its number, with buttons that fill it in as where the toy starts or ends, or where the strip turns a corner |
| Colour drop | Bars of random lengths fall onto a stack at the start of the strip, in four colours. Turn the toy dial to change the falling bar's colour: land it on the same colour and both pop (they fade out, no flash). The second dial drops it faster. The stack reaching the top ends the game, and a new one starts |

**Games that play themselves.** Every game plays on its own once started, missing now and then like a person would: Pong, Pinball (on 60 LEDs or more), Colour drop, Stacker, Simon, Rhythm, Breakout, Invaders, Missile command, Jump, Tug of war, Lander, Kaboom and Egg catch. (Pac-Man and Fusion always have.) Turn a dial, or press a key in the games played on keys, and you're playing straight away; leave it alone for 15 seconds and the game carries on by itself. In Pong, Pinball and Tug of war each dial has its own side, so with one dial you play against the pad. They keep going until you stop them. Switch it off under the toy's settings ("Games play themselves until you join in"); a pad with a battery starts with it off, because sending all that time drains the battery.

**Both dials play.** While the toy plays, the other dial (brightness) becomes a second controller: a second player from the far end in Follow; an eraser head in Draw & erase (click it to switch to trail length); how long the paint lasts in Paint; a second swarm; a second firework launcher at the far end; dousing the campfire; where the Spring is tied; tail length in Ball and Swing; gravity in Bounce; how much rain or fire. When the toy stops it controls brightness again, and while playing you can double-click it to switch (setting: "While the toy plays, the other dial plays too").

**Your order.** On the settings page, tick the modes the toy dial's push steps through and put them in any order with ↑/↓ (the blue LED blinks each mode's number in your list). Quick pushes of the toy dial: 2 pushes = play on the next light (or all), 3 pushes = back to the first mode, started fresh (both changeable or off).

The toy ends 8 s after you stop (once it's still). Ambient modes keep going until you hold the toy dial or press a preset key.

![Fireworks, simulated](images/toy-fireworks.png)
![Draw & erase, simulated](images/toy-draw-erase.png)

## Played patterns (toys people make)

A pattern on the BTL Patterns website can read the dials, which makes it a toy anyone can write and try. Press **Play on my lights** on one: it runs on the pad's page (keep it open) and its frames go to your lights. While it plays, the pad hands it the dials it asks for: the toy dial, and the other dial too if the pattern uses a second one, which then stops doing its usual job (brightness, say) until the pattern stops. The dials on the page's pad picture work as well. Pressing a key that picks a look, or closing the page, ends it and the dials go back to normal. A played pattern can't be stored on the pad; the ones worth keeping get built in as toys.

## USB keyboard (ESP32-S3 pads)

A pad built on an **ESP32-S3** (an S3 SuperMini, an S3 DevKit) shows up on the computer it's plugged into as a
USB keyboard. No driver and no app. Keys and dial pushes get three more actions, and dials one more job:

- **Keyboard: press a shortcut**: `ctrl+shift+m`, `win+d`, `alt+f4`, `f13`. Join keys with `+`.
- **Keyboard: type text**: up to 190 characters, typed as on a US keyboard.
- **Keyboard: volume / media key**: volume up and down, mute, play/pause, next, previous, stop.
- Dial job **Computer volume**: turn for louder and quieter.

The lights, toys and patterns keep working alongside over Wi-Fi. Only a real press on the pad sends keys: the
settings page's Test button and its pad simulator don't, so nobody else on the network can make the pad type.
If no computer is listening on the cable (a charger, a power bank), the pad's LED blinks three times.

The classic ESP32 and the ESP32-C3 can't do this: they have no USB of their own that can be a keyboard, and the
keyboard actions aren't offered on them. Not tried on a real S3 yet (December 2026).

## Running on a battery

A pad on a battery is a wireless remote for the lights. **Settings, Sleep when idle** makes a cell last: after
the set time with no press, the pad switches its Wi-Fi off and sleeps. Any key or dial wakes it; it starts up
fresh, takes a few seconds to rejoin Wi-Fi, and that first press does nothing else. It never sleeps while a toy
or pattern is playing, in set-up mode, or while a computer is using it as a keyboard. Off by default.

**Battery level (optional).** Settings, **Battery level pin**: the top of the pad's page shows a rough percentage
and the cell's voltage, and when the pin measures the board's 5V pin it also stays awake while on USB power. It needs two
100 kΩ resistors in a row from the 5V pin to GND, with the point between them wired to a measuring pin (S3:
GPIO 1-10, C3: GPIO 0-4, classic ESP32: GPIO 32-39). Boards with a battery reading built in pick "the battery
itself" instead and need no resistors.

**LILYGO T-Energy-S3** (18650 holder and charger on the board; tried, the pad runs from its cell): pick it under
**Which board is this?** on the pad's page, then Save. That turns on the battery level (GPIO 3) and moves Keys 6 and 7
to GPIO 1 and 2, because the board has no GPIO 15 or 16 to solder to.
Running from the battery, its **5V** pin gives only the battery's voltage (about 3 to 4.2 V).

One way to wire it on an S3 SuperMini: an 18650 in a holder, a TP4056 USB-C charging module "with protection"
(cell to its B+ and B-, its OUT+ and OUT- to the B+ and B- pads on the back of the SuperMini). Check the
polarity before the cell goes in. Not tried on a real board yet (December 2026).

## Patterns stored on the pad

The pad can keep up to 12 light patterns from the [BTL Patterns](https://btlstudios.org/patterns/) library and play them by itself: no page open, no internet.

- **A new pad comes with eight:** Candle, Aurora, Amber Ember, Fireflies, Ocean Waves, Rainbow Comet, Rolling Wipe and BTL Hourglass (a classic ESP32 has less room: it gets Candle, Aurora, Fireflies and Ocean Waves). They go on once, the first time a blank or erased pad starts. An update never adds them to a pad you already use, and one you remove stays removed. (They're in `BTL_Macropad/starters.h`, made by `tools/make-starters.mjs` in BTL-Patterns.)
- **The BOOT button (new ESP32-C3 and S3 pads):** press = lights on/off, press twice quickly = next stored pattern, hold = stop. It works before you've wired anything, and you can change it on the pad's page like any other key.
- **Save one:** on a pattern's page on the website, press **Copy for my pad**, then paste it into the **Paste** box on your pad's page (quickest). Or press **Save to my pad**: your pad's page opens and stores it. With no internet where the pad is, download the pattern's **Board file (.btlp)** on the website first and load it on the pad's page (Patterns and toys, **Load a board file**).
- **Save a whole list at once, for a place with no internet:** on the website, star the patterns you like, open **Favourites** and press **One file for my pad**. You get one file with up to 12 patterns in it. Later, on the lights' own Wi-Fi, open your pad's page and load that file with **Load a board file**. If they don't all fit, the page asks what to take off first.
- **Play one:** press **Play** next to it on the pad's page, or give a key the action **Next stored pattern** to step through them from the pad.
- It plays where the light toy plays (same light, same part of the strip). A key for another look, the toy, or Stop ends it.
- The pad and the lights still need to be on the same Wi-Fi network: the pad sends the picture to WLED over it.
- **Lights that have the pattern themselves play it themselves.** A light running BTL's WLED build can hold patterns too (**Send to my WLED light** on the pattern's page). The pad can hand it over as well: play a stored pattern, and a light with that build and a free place for it (it holds 8) gets the file from the pad and keeps it. From then on the pad just tells it to play it: no picture over Wi-Fi, no dropouts, and it keeps playing if the pad is switched off, sleeps or runs out of battery. Other lights get the picture from the pad as before. (Only when the pattern plays on the whole light, not "one long strip" across lights, and not flipped.)

## Beyond WLED: smart plugs, Home Assistant and more

A key's **Call web addresses** action reaches anything on your home network that you can control by opening a
web address, so the pad isn't only for WLED. With **+ And also**, one press can do several of these at once.

- **Find Shelly devices:** a button under Call web addresses (and under Settings → Other lights) searches your
  network (about 30 seconds), lists every Shelly switch by the name you gave it in the Shelly app, and writes the
  off, on or toggle addresses for the ones you tick. No addresses to look up. One missing? Search again: a
  device that was dozing on Wi-Fi usually answers the second time.
- **Smart plugs and switches.** Shelly (`http://<ip>/rpc/Switch.Toggle?id=0`), Tasmota
  (`http://<ip>/cm?cmnd=Power%20Toggle`), ESPHome with its web page on (POST to `http://<ip>/switch/<name>/toggle`).
  The all-lights keys can switch your plugs too: Settings → Other lights.
- **Home Assistant: almost anything else.** In Home Assistant, make an automation with a **Webhook** trigger, then
  give a pad key **Call web addresses** with method **POST** to `http://homeassistant.local:8123/api/webhook/<your-id>`.
  That one key can now do whatever Home Assistant can: turn the TV off, set a Hue scene, change the thermostat,
  pause Sonos, open the garage, send your phone a message. Webhooks need no password, which is what makes this
  work. **Node-RED** (an "http in" node) or a small script on a computer works the same way.
- **More WLED.** Lights the pad doesn't list, or WLED commands it has no action for:
  `http://<light>/win&PL=3` (playlist 3), `&T=2` (on/off), `&A=60` (brightness).

Limits: plain `http://` on your home network only (no `https://`, so not cloud services like IFTTT), no passwords
(a device with login protection on won't answer), and the pad doesn't read the reply.

## Wiring

Every switch goes between its pin and a shared ground wire. On each encoder, the middle pin of the 3-pin side goes to ground; one of the 2 push pins goes to its pin and the other to ground.

**ESP32 DevKit default:**

| Control | Pins |
|---|---|
| Dial 1 (brightness, push = all lights on/off, hold = pause) | A → D32, B → D33, push → D25 |
| Dial 2 (light toy, push = next mode, hold = stop) | A → D26, B → D27, push → D14 |
| Keys 1-9 (press = preset 1-9; holds start empty) | D23, D22, D21, D19, D18, TX2 (17), RX2 (16), D4, D13 |

Avoid D34, D35, VP and VN: those pins have no built-in pull-up.

**ESP32-C3 SuperMini default:** Dial 1 = 0 / 1 / push 3, Dial 2 = 4 / 5 / push 6, Keys 1-4 = 7, 10, 20, 21.

**ESP32-S3 default:** Dial 1 = 4 / 5 / push 6, Dial 2 = 7 / 8 / push 9, Keys 1-9 = 10 to 18. On the S3 SuperMini, 14 to 18 are small pads on the back.

All pins can be changed on the settings page.

### How many dials and keys fit

Each dial uses 3 pins (A, B, push) and each key uses 1. The settings page shows how many pins are in use and free.

| Board | Safe pins | Fits |
|---|---|---|
| ESP32 DevKit | 15 | 2 dials + 9 keys, 1 dial + 12 keys, or 15 keys |
| ESP32-C3 SuperMini | 10 | 2 dials + 4 keys, 1 dial + 7 keys, or 10 keys |

**Want more keys than pins?** A key matrix (keys wired in a grid of rows and columns, with one 1N4148 diode per key) lets N pins read up to (N/2)×(N/2) keys:

| Board | No dials | 1 dial | 2 dials |
|---|---|---|---|
| ESP32 DevKit | 56 keys (7×8) | 36 keys (6×6) | 20 keys (4×5) |
| ESP32-C3 SuperMini | 25 keys (5×5) | 12 keys (3×4) | 4 keys (2×2, same as direct) |

Matrix wiring **isn't supported by the firmware yet**. If you'd use it, [open an issue](https://github.com/BTLtech1/btl-macropad/issues) and say how many keys you want.

**Diagrams:** [ESP32 DevKit](images/wiring-esp32.png) (below), [ESP32-C3 SuperMini](web/wiring-c3.svg), [ESP32-S3 SuperMini](web/wiring-s3-supermini.svg), [LILYGO T-Energy-S3](web/wiring-t-energy.svg). The pad's page links to the one for its board.

![Wiring diagram](images/wiring-esp32.png)
![One dial, close up](images/dial-wiring.png)

## WLED settings

- **Config → Sync Interfaces → Realtime → "Receive UDP realtime"** must be ticked (it is by default) for the light toy.
- If the WLED app shows "Live data" with an **Override** button while you play, leave it alone; the pad clears it automatically the next time the toy starts.
- **Config → LED & Hardware → "Maximum PSU Current"** (called LED Preferences in older WLED) is WLED's power limit, and it starts low (often 850 mA). On a long strip that is far below what the LEDs can use, so WLED keeps the strip dim and the brightness dial seems to do nothing until it's turned almost all the way down. Set it to your power supply's rating minus about 10% (a 20 A supply: about 18000 mA). Don't set it above what your supply and wires can carry; on a USB charger, leave it near the charger's rating.
- **Config → LED & Hardware → "Global brightness factor"** scales every light level down. If you lower it, the bottom of the pad's brightness dial can go black: raise **Lowest it goes** under the brightness dial on the pad's settings page until the lowest click still shows light. The dial never switches lights off by itself; a push does.

## Building from source

1. Arduino IDE 2 with **esp32 by Espressif** (core 2.0.9) and the **ArduinoJson** library (v7).
2. Open `BTL_Macropad/BTL_Macropad.ino`.
3. Board: **ESP32 Dev Module**, or **ESP32C3 Dev Module** with **USB CDC On Boot: Enabled**. Default partition scheme.
4. Upload.

The toy physics, settings, actions, Improv and WebSocket code live in header files with no Arduino calls, so they're unit-tested on a PC: `tests/run.sh`. GitHub runs the tests, builds both boards and publishes the installer page on every push (`.github/workflows/build.yml`).

## Files

| Path | What it is |
|---|---|
| `BTL_Macropad/BTL_Macropad.ino` | Firmware: inputs, actions, web server, Wi-Fi, toy streaming |
| `BTL_Macropad/config.h` | Settings, actions, board pin lists, defaults, validation |
| `BTL_Macropad/toy_logic.h` | Light toy physics and drawing, WLED realtime packets |
| `BTL_Macropad/panel_logic.h` | Encoder decoding, button debounce, WLED JSON helpers |
| `BTL_Macropad/improv.h` | Wi-Fi setup over USB (used by the web installer) |
| `BTL_Macropad/ws_proto.h` | WebSocket framing for the live link to WLED |
| `BTL_Macropad/setup_portal.h` | Phone setup network |
| `BTL_Macropad/web_page.h` | The settings page (edit this one) |
| `BTL_Macropad/web_page_gz.h` | The same page packed for the firmware: made by `tools/pack_page.py`, not edited by hand |
| `web/` | Installer page (ESP Web Tools) |
| `tests/` | PC unit tests |

## Changing the code

- [How it works](docs/HOW-IT-WORKS.md): a tour of the code, with checklists for adding a toy mode, a key action or a board.
- [Contributing](CONTRIBUTING.md): how to build, test and send changes.
- [AGENTS.md](AGENTS.md): build commands and known pitfalls, written for AI coding assistants.

## License

MIT. See `LICENSE`.
