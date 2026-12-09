# Contributing

Fixes, new toy modes, new key actions and support for more boards are all welcome.

## Before you start

- **Read [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md).** It explains how the code fits together and has checklists for the most common changes.
- **Using an AI assistant?** Point it at [AGENTS.md](AGENTS.md). It lists the build commands and the mistakes that are easy to make in this code.
- **For anything big,** open an issue first so we can agree on the approach.

## Setting up

You need [arduino-cli](https://arduino.github.io/arduino-cli/) (or the Arduino IDE) and, for the tests, `g++`.

```bash
arduino-cli core install esp32:esp32@2.0.9 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install ArduinoJson@7.4.2
```

## Making a change

1. **Run the tests:** `tests/run.sh`. Most of the logic (toy physics, settings, dial counting) is tested on your computer, with no board needed. Add a test for what you changed.
2. **Compile for both boards:**
   ```bash
   arduino-cli compile --fqbn esp32:esp32:esp32 BTL_Macropad
   arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc BTL_Macropad
   ```
3. **Try it on a real pad** if you have one. Add `--output-dir build` to the compile command, then upload `build/BTL_Macropad.ino.bin` on the pad's settings page under **Settings → Update firmware → Or install from a file**. Your settings are kept. No dials wired yet? The **Play with your mouse** box on the settings page drives the toy from your mouse wheel.
4. **Bump the version:** `FW_VERSION` at the top of `BTL_Macropad/BTL_Macropad.ino`.

## Pull requests

- One change per pull request, with a short description of what it does and how you tested it (tests, which board, real pad or not).
- Keep text that users see simple: many builders are beginners.
- Existing pads update over Wi-Fi and keep their settings, so new settings need a default that leaves old pads behaving as before.

## How releases work

Every change merged to `main` is built by GitHub, published to the [install page](https://btltech1.github.io/btl-macropad/), and offered to every pad as an over-Wi-Fi update within a day. There are no separate release branches.

## License

By contributing you agree that your work is released under the project's [MIT license](LICENSE).
