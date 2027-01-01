# OG wizards

People who squeezed real music out of tiny 8-bit chips, collected as source material for the littleBits w6 Arduino bit.

These notes come from write-ups, readmes and product pages. Nothing here has been compiled or run on a w6 yet.

## What the w6 gives us

- ATmega32U4 at 16 MHz, Leonardo compatible, with about 28 KB of usable flash and 2.5 KB of RAM.
- D5 and D9 are the audio-capable output snaps. Each has a PWM/analog switch.
- Unpopulated pads add A2, A3, A4, D10, D11, D13 and SPI on the ICSP header ([pad details](http://sandsoftwaresound.net/add-spi-to-littlebits-3/)).
- **Main porting problem:** many Uno synths use Timer2, which the 32U4 doesn't have, so their audio output code needs rewriting.
- **Possible trick:** the [datasheet](https://www.pjrc.com/teensy/atmega32u4.pdf) pinout also routes the fast Timer4 to D5 and D9. Both snaps go through an op amp that one builder found slow, so this needs a bench test.

## At a glance

| Program | Maker | What it is | Runs on | w6 outlook |
|---|---|---|---|---|
| [Lo-Fi Beat Box](#lo-fi-beat-box) | Sand, Software and Sound | Sample drum machine | w6 | Already there |
| [MIDI combo organ](#midi-combo-organ) | Sand, Software and Sound | Five-voice organ | w6 + DAC | Already there, needs SPI pads |
| [Mozzi](#mozzi) | Tim Barrass and contributors | Synthesis library | Many, incl. Leonardo | Good |
| [ATMlib2](#atmlib2) | moduscreate | Chiptune engine | Arduboy (32U4) | Good |
| [uClock](#uclock) | midilab | Clock and sequencer library | Many, incl. 32U4 | Good |
| [Trinity](#trinity) | Bastl Instruments | Five small music boxes | Arduino-based | Port, strong fit |
| [microGranny](#microgranny) | Bastl Instruments | Granular sampler | ATmega328P | Port, needs SD card |
| [Kastle](#kastle) | Bastl Instruments | Mini modular synth | Two ATtiny85s | Borrow ideas |
| [Bleep Drum](#bleep-drum) | Bleep Labs | Sample drum machine | Arduino-based | Port, tight on flash |
| [Nebulophone](#nebulophone) | Bleep Labs | Stylus synth | Arduino-based | Port, good fit |
| [Rad-Fi kits](#rad-fi-kits) | Bleep Labs | Assorted kits | Arduino-based | Not looked at yet |
| [Arduino MIDI Sound Module](#arduino-midi-sound-module) | DLehenbauer | 16-voice General MIDI synth | Uno | Port, ambitious |
| [play-v6](#play-v6) | Erix | Six-voice wavetable synth | ATmega328 | Borrow technique |
| [µsynth](#µsynth) | Jacajack | PPG-style wavetable synth | ATmega328 at 20 MHz | Needs trimming |
| [Freaq FM](#freaq-fm) | Meebleeps | FM synth and sequencer | Nano | Port |
| [Grids](#grids) | Mutable Instruments | Drum pattern generator | AVR | Borrow the pattern map |

## Already on the w6

### Lo-Fi Beat Box

[Write-up and code](http://sandsoftwaresound.net/arduino/arduino-lo-fi-beat-box/) · [all of the builder's littleBits posts](https://sandsoftwaresound.net/tag/littlebits/)

- Up to eight 8-bit drum samples at once, at 22,050 Hz.
- One timer (Timer1) does both the sample clock and the PWM, out of D9 into a small RC filter.
- Two dimmers set tempo and pattern.

**Thoughts:** the easiest proof that the w6 can do real audio. No soldering on the bit.

### MIDI combo organ

[How the organ works](http://sandsoftwaresound.net/arduino/60s-combo-organ-midivox/) · [adding SPI to the w6](http://sandsoftwaresound.net/add-spi-to-littlebits-arduino/)

- Five sampled voices played over MIDI, through an MCP4921 12-bit DAC on the SPI pads.
- Stores 12 waveforms, one per pitch class, and skips samples to reach higher octaves.

**Thoughts:** the sample-skipping is a cheap route to polyphony. Use D10 for the DAC's chip select: D5 and D9 were too slow, and D1 clashes with MIDI.

## Same chip or already supported

### Mozzi

[Site](https://sensorium.github.io/Mozzi/) · [AVR notes](https://sensorium.github.io/Mozzi/doc/html/hardware_avr.html)

- Synthesis library: oscillators, envelopes, filters, samples and more.
- Lists the Leonardo as tested on pins 9 and 10. D9 is already a snap; the 14-bit two-pin mode also needs the D10 pad.

**Thoughts:** the default starting point, and several projects below build on it. It takes over Timer1 in most modes.

### ATMlib2

[Code](https://github.com/moduscreate/atmlib2)

- Chiptune engine with three square channels and one noise channel, plus arpeggio, glissando and slide effects.
- About 2.3 KB of code.

**Thoughts:** tiny enough to sit beside a sequencer or a display. Check which pins it drives before wiring.

### uClock

[Code](https://www.github.com/midilab/uClock) · MIT

- Timer-driven clock with selectable PPQN, external sync and MIDI clock.
- Examples include an acid sequencer and a multitrack sequencer.

**Thoughts:** not a sound source, but the timing core for any sequencer here. Check its timer against the audio engine's.

## Bastl Instruments

### Trinity

[Overview](https://bastl-instruments.com/instruments/trinity) · [code](https://github.com/bastl-instruments/bastlTrinity) · software CC BY-SA 3.0

- [DRUM](https://bastl-instruments.com/instruments/trinity/drum): five sample voices plus a metronome.
- [SQNCR](https://bastl-instruments.com/instruments/trinity/sqncr): 32-step sequencer for three instruments, MIDI clock master or slave.
- MONO FM, POLY and XOR (a MIDI sound module).
- Arduino code that takes MIDI notes and CCs, with Mozzi listed as a library.

**Thoughts:** closest in spirit to this project: one box, one job. MONO FM and DRUM look like the best first ports.

### microGranny

[Product page](https://bastl-instruments.com/instruments/microgranny) · [compiling guide](https://www.instructables.com/Compile-the-Source-Code-for-Microgranny-Sampler)

- Monophonic granular sampler playing 22,050 Hz WAVs from a microSD card.
- Grain size and shift, loop, crush and envelope, with MIDI notes, CC and clock.

**Thoughts:** streaming from SD gets around the flash limit entirely. Needs an SD card on the SPI pads.

### Kastle

[Product page](https://bastl-instruments.com/instruments/kastle/kastle-synth) · [code](https://github.com/bastl-instruments/kastle) · [fork with extra firmwares](https://github.com/schollz/kastle) · [review](https://www.soundonsound.com/reviews/bastl-instruments-kastle?amp) · CC BY-SA

- Phase modulation, phase distortion and track-and-hold modes, plus an LFO and stepped generator.
- One ATtiny85 makes the sound and a second does the modulation. This is the original Kastle, not the newer Kastle 2.

**Thoughts:** a lot of character from very little. Code that fits an ATtiny85 should leave plenty of room on the w6.

## Bleep Labs

### Bleep Drum

[User guide and hacking info](https://bleeplabs.com/bleep-drum-user-guide) · [code](https://github.com/BleepLabs/Bleep-Drum) · CC BY-SA 3.0

- Four-pad sample drum machine with a sequencer, noise mode and MIDI in.
- About 20 KB of samples at roughly 10 kHz.

**Thoughts:** the samples alone would use most of the w6's flash, so a port probably means fewer or shorter sounds. The [BleepDrum sketch](Sketches/BleepDrum/BleepDrum.ino) in this repo is set up to drive one over MIDI.

### Nebulophone

[Code and schematic](https://bleeplabs.com/?p=721) · [features](https://bleeplabs.com/?p=2284) · CC BY-SA 3.0

- Stylus synth with eight waveforms, six arpeggio modes, a sequencer and portamento.
- The low-pass filter is analog and light-controlled.

**Thoughts:** a littleBits filter could stand in for the analog one.

### Rad-Fi kits

[Arduino hacking page](https://bleeplabs.com/?p=6341) · [GitHub](https://github.com/BleepLabs)

- More Arduino-based kits with open code.

**Thoughts:** not looked at individually yet.

## Other wizards

### Arduino MIDI Sound Module

[Code](https://github.com/DLehenbauer/arduino-midi-sound-module)

- 16 wavetable voices mixed at about 20 kHz, with 128 General MIDI instruments and 45 percussion sounds.
- Envelopes move amplitude, pitch and wavetable position.

**Thoughts:** the most ambitious synth on the list, and the best example of what this class of chip can do.

### play-v6

[Hackaday article](https://hackaday.com/2015/04/27/slick-six-voice-synth-for-avrs)

- Six 8-bit wavetable voices at 31.25 kHz.
- Polls a timer instead of using interrupts.

**Thoughts:** worth reading for the technique. Polling leaves little room for anything else to run.

### µsynth

[Code](https://www.github.com/Jacajack/usynth) · MIT

- PPG Wave 2.2 wavetables with envelopes, LFOs and a low-pass filter, through an MCP4921 DAC at about 28 kHz.
- Uses about 99% of its flash, on a chip running at 20 MHz.

**Thoughts:** won't fit as is. Trimmed down, it would pair well with a DAC on the SPI pads.

### Freaq FM

[Prototype code](https://github.com/alxndrdiaz/meebleeps-freaq-fm-synth) · CC BY-NC-SA 4.0

- Two 2-operator FM voices and a two-track generative sequencer, built on Mozzi.
- Volca-compatible sync in and out.

**Thoughts:** Mozzi does the audio, which should ease a port. The license rules out commercial use.

### Grids

[Source info](https://pichenettes.github.io/mutable-instruments-documentation/modules/grids/open_source/) · [MIdrum, an Arduino MIDI version](https://github.com/geertphg/MIdrum) · GPL

- Generates drum patterns by moving around a two-dimensional map of rhythms, with density and randomness controls.
- Makes triggers, not sound.

**Thoughts:** a natural brain for littleBits drums. Two knobs for the map would suit the w6's few inputs.

## Also seen

- [DrumKid](https://hackaday.io/project/164521-drumkid-aleatoric-drum-machine): a random-leaning drum machine on an ATmega328 with Mozzi.
- [MeeBlip](https://github.com/MeeBlip/meeblip-synth): open source synth written in assembly.
- [the_synth](https://github.com/dzlonline/the_synth): simple four-voice library at 20 kHz. Doesn't support the 32U4.
- [Gizmo](https://people.cs.gmu.edu/~sean/projects/gizmo/): MIDI arpeggiator, sequencer and utility box for the Uno and Mega.
- [Shruthi](https://pichenettes.github.io/mutable-instruments-diy-archive/shruthi/firmware): Mutable Instruments' hybrid synth on a larger ATmega644P.
