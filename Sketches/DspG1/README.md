# dsp-G1 synth for the w6

A port of Jan Ostman's dsp-G1, an analog-style MIDI synth: five notes at once, three oscillators per note, a resonant low-pass filter, two envelopes and an LFO.

It compiles for the w6's chip and has been checked in a chip simulator against the original code. It hasn't run on a real w6 yet.

## Hooking it up

| w6 | Use | Switch |
| --- | --- | --- |
| D0 | MIDI in, channel 1 | |
| A0 | Filter cutoff knob (optional) | |
| A1 | Filter resonance knob (optional) | |
| D9 | Audio out | **pwm** |
| D5 | Filter envelope out, to drive another bit (optional) | **analog** |

- **MIDI:** D0 needs MIDI at 5 V logic level, so a MIDI jack needs the usual optocoupler circuit in front of it.
- **No MIDI handy:** set `DEMO` to 1 at the top of the sketch and it plays a chord loop by itself.
- **Knobs:** a knob takes over from MIDI once you turn it. The next MIDI cutoff or resonance message takes it back.
- **Audio:** the PWM carrier is at 42 kHz, above hearing. If an amp or recorder dislikes it, add a low-pass filter at around 5 kHz, such as 3.3k and 10 nF.

## MIDI controls

These are the original chip's numbers.

| CC | Control | CC | Control |
| --- | --- | --- | --- |
| 76 | Wave: triangle, square, saw | 73 | Amp attack |
| 4 | Wave wrap, like pulse width for any wave | 75 | Amp decay |
| 21 | Pitch of oscillators 2 and 3 (0 unison, 64 octave up) | 31 | Amp sustain |
| 93 | Detune of oscillators 2 and 3 | 72 | Amp release |
| 74 | Filter cutoff | 82 | Filter attack |
| 71 | Filter resonance | 83 | Filter decay |
| 81 | Filter envelope amount | 28 | Filter sustain |
| 1 | LFO amount, to the filter | 29 | Filter release |
| 16 | LFO rate | 7 | Volume |
| 20 | LFO wave: 0-63 triangle, 64-127 random | | |

Notes stop dead when released until CC 72 is above 0. The chip did the same. For most envelope controls, higher values are slower. Velocity is ignored.

## Where it came from

- [original/dspG1.c](original/dspG1.c) is Jan's complete source for the NXP LPC810 version, unchanged. It was saved from a [gist](https://gist.github.com/anonymous/2e3e1421afbd7ce3a0969e152b5d35db), and [tiefpunkt's notes](https://notes.tiefpunkt.com/library/janostman-synths/) has an identical copy. Its three include files weren't in either.
- His [ATtiny85 article](https://web.archive.org/web/20190724010040/https://blog.dspsynth.eu/the-dsp-g1-synth-on-the-attiny85/) covers the PWM, MIDI input and sample buffer, then stops at the heading "The dsp-G1 synth engine". The copies compared, from March, July, September and November 2019, all end there. The buffer idea is used here; the engine comes from the NXP source.

## What changed from the chip

- **Sample rate:** 14 kHz instead of 42 kHz. Both versions get 1137 clock cycles per sample, but the w6 runs at a third of the speed. Expect a darker sound with nothing above 7 kHz, and some grit on high notes.
- **Resolution:** 379 output levels, against about 1024.
- **Filter:** reworked so that cutoff and resonance land close to the chip's at the lower rate. In simulation the resonant peak was within about 15% of the chip's pitch.
- **Pitch:** standard MIDI tuning. The original code works out two octaves higher. Set `OCTAVE` to 2 for that.
- **Constant offset removed:** in the original code, silent oscillators push the output off center and use up range. Taking that out leaves room for `GAIN` 2, which doubles the level.

The sketch uses about 9 KB of the 28 KB flash and about 88% of the processor, so there is room for more code but not for more oscillators.

## License

GPL version 3 or later, like Jan's original. See [LICENSE](LICENSE). This folder is separate from the MIT license that covers the rest of the repository.
