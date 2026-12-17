# BTL Music

A small Windows app that listens to whatever the computer is playing, works out what's in it, and draws each thing differently on WLED lights. It can play on the lights directly (no pad needed), or tell a BTL Macropad, whose **Music** toy mode draws the same thing.

## What it picks out

| It hears | How | On the lights |
|---|---|---|
| Bass hit (kick) | sudden rise in the lows that carries a real share of the sound | two pulses run outward from the middle |
| Clap / snare | the whole 1.5-6 kHz range jumps at once (noise, not a note) | a few soft pastel blooms at random places |
| Hi-hat | sudden rise at the very top | single LEDs twinkle |
| Soft note | new energy at frequencies where there was none | one slow bloom |
| Chord change | the last third of a second stops resembling the last few seconds | a new colour sweeps along the strip |
| Swell | loudness trending up or down over a second or two | the glow brightens or dims |
| The beat | tempo from the rhythm of the last 6 s (searched over 80-160 BPM; a slow song is then followed at its true, halved tempo when its strong hits clearly fall on every second step; faster songs are followed at half time), then each beat is predicted and called about 30 ms early | two pulses run from the middle to the ends in one beat, bigger on the bar's first beat; bass hits become a thump in the middle |

## Use it

Download `BTL-Music.exe` from the [install page](https://btltech1.github.io/btl-macropad/#music), open it, and play music. Without a pad: under **Play on your lights** press **Find my lights** and tick the box; the lights are taken over while music plays and go back to normal a few seconds after it stops. **Music bars** draws the sound as level bars instead: the strip split into sections with dark gaps, one bar per pitch range from bass to treble. The same card can also play the modes that run by themselves (Beams, Fusion, Pac-Man, Swarm, Rain, Rain vs Fire). With a pad: pick the **Music** mode on it. It sits in the tray by the clock: click its icon to open the page, right-click it to quit when you're not using it. A page opens in your browser with a lamp for each kind of sound, a "how much it picks up" slider, and a delay for Bluetooth speakers.

The modes you play (Ball, Pinball, Pong and the rest) are there too: click the "Play with your mouse" box and the mouse wheel is the toy's dial, Shift + wheel or the A and D keys the second one. Two buttons flip the direction of the lights' own WLED effects. Each choice has sliders for what the pad's two dials would set (how tall the bars reach and how many there are, the beams' speed and number, and so on), and a tick box to flip the picture end for end. Under the mode list, **Where the toy plays on each light, and its corners** limits the toy to part of each strip and marks the corners, which Music bars treat as walls (shared out across them, or repeated on each). The **LED finder** mode lights one LED you move with the mouse wheel and shows its number, with buttons to fill it in.

**The pad simulator.** It has the same key actions as the real pad (presets, saving a preset, cycling presets, all lights on/off, one light, brightness, colour, effects, palettes, toy modes, sleep timer, pause, which light, mirror, web addresses, custom commands), with a separate action when a key is held. Dials turn by dragging round their edge (a click per 18 degrees, like a real dial's detents), and a click pushes them in: the toy dial then steps to the next mode, as on the pad.

**The on-screen pad.** The page's Pad card is a macropad for your lights: click a key, scroll over a dial. Keys can load a WLED preset, set an effect, palette, colour or brightness, switch lights on and off, start a toy mode, or pick which light the pad acts on (the picked light winks). Dials turn brightness, effect, palette, speed or the toy's dials. With **Number pad** switched on (the button, or Ctrl+Alt+numpad * from anywhere), the keyboard's number-pad keys press the pad's keys and + and - turn the first dial; while it's on, the number pad doesn't type numbers. NumLock has to be on.

It's also for trying a layout before building a real pad. Tick **Arrange and set up**, add keys and dials, drag them where you want them (positions are in millimetres, keys 19.05 mm apart by default), and it counts the pins a real board would need. **Save drawing** writes an SVG or DXF at real size, with a 14 mm square hole per key switch and a 7 mm hole per dial, to import into CAD as a sketch. See `btl_music/pad.py`.

The page shows the app's version. It checks the install page a few times a day, and when a newer version is out it installs it by itself and restarts (a few seconds; untick "Install new versions by itself" to be asked instead, with an **Update now** button). The download is checked against the published size and SHA-256 before it replaces anything; see `btl_music/update.py`.

## How it's built

- `btl_music/dsp.py`: the detector. Plain numpy, no audio device, so it's tested on made-up tracks.
- `btl_music/beat.py`: the beat tracker (classical: autocorrelation for tempo, a nudged clock for phase; no neural network).
- `btl_music/link.py`: the 27-byte message broadcast on UDP port 21555 about 47 times a second. The pad's side is `BTL_Macropad/music_link.h`; keep the two in step.
- `btl_music/app.py`: capture (the default speaker's loopback, via the `soundcard` package), sending (out of every network the computer is on, so a VPN can't swallow it), and the control page on `http://127.0.0.1:8777`.
- `btl_music/lights.py` and `native/`: playing on the lights directly. `native/btl_toy.cpp` wraps the pad's own `BTL_Macropad/toy_logic.h` into a small library (`python native/build.py`, needs g++), so the app draws exactly what the pad would; frames go to WLED's realtime UDP port.
- `btl_music/synth.py`: the made-up test tracks, also used by `--demo`.

## Run from source

```
pip install numpy soundcard
cd pc-app
python native/build.py       # the light engine (needs g++)
python -m btl_music            # the real thing
python -m btl_music --demo     # plays a made-up drum track to the pad: tests the link without any music
python tests/test_dsp.py && python tests/test_beat.py && python tests/test_link.py && python tests/test_app.py && python tests/test_lights.py && python tests/test_pad.py
```

`--target=192.168.1.50` sends straight to one address instead of broadcasting. `--background` starts without opening the page.

The detector is tuned on synthetic tracks. Real music is messier; the thresholds in `dsp.py` have the measurements they were chosen from next to them.
