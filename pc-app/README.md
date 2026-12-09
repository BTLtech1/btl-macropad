# BTL Music

A small Windows app for the BTL Macropad's **Music** toy mode. It listens to whatever the computer is playing, works out what's in it, and tells the pad, which draws each thing differently on the lights.

## What it picks out

| It hears | How | On the lights |
|---|---|---|
| Bass hit (kick) | sudden rise in the lows that carries a real share of the sound | two pulses run outward from the middle |
| Clap / snare | the whole 1.5-6 kHz range jumps at once (noise, not a note) | white blocks flash at random places |
| Hi-hat | sudden rise at the very top | single LEDs twinkle |
| Soft note | new energy at frequencies where there was none | one slow bloom |
| Chord change | the last third of a second stops resembling the last few seconds | a new colour sweeps along the strip |
| Swell | loudness trending up or down over a second or two | the glow brightens or dims |
| The beat | tempo from the rhythm of the last 6 s (searched over 80-160 BPM; a slow song is then followed at its true, halved tempo when its strong hits clearly fall on every second step; faster songs are followed at half time), then each beat is predicted and called about 30 ms early | two pulses run from the middle to the ends in one beat, bigger on the bar's first beat; bass hits become a thump in the middle |

## Use it

Download `BTL-Music.exe` from the [install page](https://btltech1.github.io/btl-macropad/#music), open it, play music, and pick the **Music** mode on the pad. A page opens in your browser with a lamp for each kind of sound, a "how much it picks up" slider, and a delay for Bluetooth speakers.

## How it's built

- `btl_music/dsp.py`: the detector. Plain numpy, no audio device, so it's tested on made-up tracks.
- `btl_music/beat.py`: the beat tracker (classical: autocorrelation for tempo, a nudged clock for phase; no neural network).
- `btl_music/link.py`: the 21-byte message broadcast on UDP port 21555 about 47 times a second. The pad's side is `BTL_Macropad/music_link.h`; keep the two in step.
- `btl_music/app.py`: capture (the default speaker's loopback, via the `soundcard` package), sending (out of every network the computer is on, so a VPN can't swallow it), and the control page on `http://127.0.0.1:8777`.
- `btl_music/synth.py`: the made-up test tracks, also used by `--demo`.

## Run from source

```
pip install numpy soundcard
cd pc-app
python -m btl_music            # the real thing
python -m btl_music --demo     # plays a made-up drum track to the pad: tests the link without any music
python tests/test_dsp.py && python tests/test_beat.py && python tests/test_link.py && python tests/test_app.py
```

`--target=192.168.1.50` sends straight to one address instead of broadcasting. `--background` starts without opening the page.

The detector is tuned on synthetic tracks. Real music is messier; the thresholds in `dsp.py` have the measurements they were chosen from next to them.
