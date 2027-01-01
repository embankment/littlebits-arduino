# OG wizards

People who squeezed real music out of tiny 8-bit chips, collected as source material for the littleBits w6 Arduino bit.

These notes come mostly from write-ups, readmes and product pages. The exceptions are Jan Ostman's own sketches, which were read and mostly test-compiled for size, the timer and audio code in Kastle and Bleep Drum, and the [Nano, Micro and Arduboy projects](#nano-micro-and-arduboy-projects), most of which were test-compiled for the w6's chip. Nothing here has been run on a w6 yet.

## What the w6 gives us

- ATmega32U4 at 16 MHz, Leonardo compatible, with about 28 KB of usable flash and 2.5 KB of RAM.
- D5 and D9 are the audio-capable output snaps. Each has a PWM/analog switch.
- Unpopulated pads add A2, A3, A4, D10, D11, D13 and SPI on the ICSP header ([pad details](http://sandsoftwaresound.net/add-spi-to-littlebits-3/)).
- **Main porting problem:** many Uno synths use Timer2, which the 32U4 doesn't have, so their audio output code needs rewriting.
- **Fast PWM:** the 32U4 has its own high-speed timer. See [porting notes](#porting-notes).

## Porting notes

### From the Uno (ATmega328)

Many of these projects set timer registers directly, and Timer2 is a common choice for audio. On the w6 that work has to move to Timer1, Timer3 or Timer4.

### From an ATtiny

The ATtiny85 has one thing the Uno lacks: a timer that can run from a 64 MHz PLL, four times faster than a 16 MHz CPU. That allows 8-bit PWM at 64 MHz / 256 = 250 kHz, against 62.5 kHz from a normal 16 MHz timer.

The w6 has a close match in **Timer4**, which also runs from a PLL:

- **Speed:** [187.5 kHz 8-bit PWM](https://r6500.blogspot.com/2014/12/fast-pwm-on-arduino-leonardo.html) has been shown on a Leonardo from a 48 MHz clock. The same math gives 250 kHz at 64 MHz.
- **Pins:** its main outputs are D13 (a pad on the w6), D10 (also a pad) and D6. The [datasheet](https://www.pjrc.com/teensy/atmega32u4.pdf) pinout also puts it on D5 and D9, as [inverted outputs](https://medesign.seas.upenn.edu/index.php/Guides/MaEvArM-timer4). Those are the two audio snaps.
- **USB:** the PLL is shared with USB, and careless changes to it can stop the board being recognized.
- **Still to test:** D5 and D9 go through an op amp that one builder found slow. The D10 and D13 pads may suit very fast PWM better.

Other differences to expect when coming from an ATtiny85:

- Timer registers have different names and layouts, so setup code is rewritten, not copied.
- Kastle's ATtiny85s run at 8 MHz and the w6 at 16 MHz, so anything timed from the CPU clock doubles in speed.
- The ATtiny85 has 8 KB of flash, 512 bytes of RAM, no hardware multiply and no serial port. The w6 has more of all of these, so code size and math should not be a problem.

Who uses an ATtiny here:

- **Jan Ostman's [CZ1](#cz1), [Drum8](#drum8) and [microBeat](#microbeat)** play audio through that 250 kHz PWM, so Timer4 is the natural place for their output.
- **Kastle** is the only Bastl or Bleep Labs project confirmed to use one. It uses the fast timer for pitch, not for audio output.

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
| [Solina](#solina) | Jan Ostman | String synth | Uno, Nano | Port, strong fit |
| [dsp-D8 and dsp-L8](#dsp-d8-and-dsp-l8) | Jan Ostman | Eight-voice drum and Latin percussion chips | Uno, Nano | Port, trim samples first |
| [O2 Minipops](#o2-minipops) | Jan Ostman | Korg Minipops 7 style rhythm box | Uno, Nano | Port, trim samples first |
| [CZ1](#cz1) | Jan Ostman | Phase distortion oscillator | ATtiny85 | Port, best first target |
| [Tiny-TS and micro-TS](#tiny-ts-and-micro-ts) | Jan Ostman | Mono synth with touch keys | ATmega328 | Port, strong fit |
| [Infinity37](#infinity37) | Jan Ostman | 37-note polyphonic synth | Nano | Port, needs MIDI keys |
| [Drum8](#drum8) | Jan Ostman | Eight drums in 6 KB of samples | ATtiny85, ATmega328 | Port, best-fitting drum box |
| [microBeat](#microbeat) | Jan Ostman | Tiny Minipops rhythm box | ATtiny85 | Port, good fit |
| [RMX-6 and XR10](#rmx-6-and-xr10) | Jan Ostman | Six drums, six outputs | ATmega328 | Borrow ideas |
| [GRAINS collection](#grains-collection) | Sean Luke | Dozens of small synth programs | Nano | Mostly builds as is, remap inputs |
| [abSynth-FM](#absynth-fm) | boochow | FM synth and step sequencer | Arduboy (32U4) | Builds as is, swap the controls |
| [MozziScout](#mozziscout) | Tod Kurt | Mono synth, chord organ, drums | ATmega328 | Builds as is, swap the keys |
| [303duino](#303duino) | treisti | TB-303 style MIDI synth | Nano | Builds as is, cut the knobs |
| [MOD1 sketches](#mod1-sketches) | HAGIWO, Rob Heel | LFOs, envelopes, random sequencers | Nano | Port, often needs a new timer |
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

- The sound chip uses the fast PLL timer to set pitch, by changing how often the audio interrupt runs. The audio itself is ordinary PWM from Timer0, at about 31 kHz.

**Thoughts:** a lot of character from very little, and it should leave plenty of room on the w6. Timer4 or Timer1 could take over the pitch job. The audio output should move off Timer0, which the Arduino core uses for `millis()`.

## Bleep Labs

### Bleep Drum

[User guide and hacking info](https://bleeplabs.com/bleep-drum-user-guide) · [code](https://github.com/BleepLabs/Bleep-Drum) · CC BY-SA 3.0

- Four-pad sample drum machine with a sequencer, noise mode and MIDI in.
- About 20 KB of samples at roughly 10 kHz.
- Sound goes out through an SPI DAC, not PWM. Timer2 only sets the sample rate.

**Thoughts:** the samples alone would use most of the w6's flash, so a port probably means fewer or shorter sounds. The audio side is simpler: a DAC on the SPI pads and a different timer. The [BleepDrum sketch](Sketches/BleepDrum/BleepDrum.ino) in this repo is set up to drive one over MIDI.

### Nebulophone

[Code and schematic](https://bleeplabs.com/?p=721) · [features](https://bleeplabs.com/?p=2284) · CC BY-SA 3.0

- Stylus synth with eight waveforms, six arpeggio modes, a sequencer and portamento.
- The low-pass filter is analog and light-controlled.

**Thoughts:** a littleBits filter could stand in for the analog one.

### Rad-Fi kits

[Arduino hacking page](https://bleeplabs.com/?p=6341) · [GitHub](https://github.com/BleepLabs)

- More Arduino-based kits with open code.

**Thoughts:** not looked at individually yet.

## Jan Ostman

[Code](https://github.com/hexagon5un/jan_ostmans_synths) · [Hackaday article](https://hackaday.com/2016/02/23/a-slew-of-open-source-synthesizers) · [where the rest survives](#where-the-code-survives)

Jan published a long run of small synths and drum chips, then took much of it down. What follows comes from people who kept copies. There are two groups: the four sketches from the Hackaday article, and [later synths](#later-synths), most of them smaller and under a clearer license.

### The Hackaday four

Solina, dsp-D8, dsp-L8 and O2 Minipops, each a single short sketch. The linked repo is Elliot Williams' version for the article, with the buttons and knobs swapped for single-key commands over the serial port.

How they all work:

- Timer1 sets the sample rate and Timer2 makes 8-bit PWM on D11. The w6 has no Timer2, so that output has to move to D5 or D9.
- The drum sketches mix sound in the main loop, which fills a 256-byte ring buffer. The interrupt only copies one byte out, so a slow moment elsewhere doesn't click.
- The drum sketches and Solina set up chip registers directly, so the pin and port code needs remapping too.

Sizes, compiled unchanged for the Uno, and for the 32U4 with stand-in names for the missing Timer2 registers (limit 28,672 bytes):

| Sketch | Samples | Uno build | 32U4 build |
|---|---|---|---|
| Solina | none | 5.9 KB | not built, needs serial port changes |
| dsp-D8 | 22.7 KB | 26.7 KB | 29.5 KB, about 0.9 KB over |
| dsp-L8 | 24.2 KB | 28.0 KB | 30.9 KB, about 2.2 KB over |
| O2 Minipops | 24.3 KB | 28.5 KB | 31.4 KB, about 2.7 KB over |

The 32U4 builds are bigger mainly because they carry USB code.

**License:** the three drum sketches say "Free for non commercial use". Solina states no license, and the repo has no license file.

### Solina

- Four-note string synth after the Eminent Solina: eight sawtooth oscillators in detuned pairs, at about 21 kHz.
- A 256-byte delay line swept by an LFO gives the phaser. Vibrato comes from nudging the sample rate itself, which costs almost nothing.
- No samples, and about 1 KB of RAM.

**Thoughts:** the best fit of the four, with room left for MIDI or a display. It already has a MIDI-style note handler. All the synthesis happens inside the interrupt, so check how much time that leaves for USB and MIDI. In this version the phaser mix is never turned up, because the knob code is commented out.

### dsp-D8 and dsp-L8

- Eight drum voices that can all sound at once, at 40 kHz. D8 is a standard kit and L8 is Latin percussion on the same engine.
- Each voice has its own playback speed. D8's crash and ride are stored at about 5 kHz, which buys over a second of crash for 5.4 KB.

**Thoughts:** storing cymbals at a low rate is the trick to steal. Dropping or shortening one cymbal would make D8 fit.

### O2 Minipops

- Eight sounds and 16 patterns after the Korg Minipops 7, including the 12-step Oxygene pattern.
- Each step is one byte, one bit per drum, so a pattern takes 16 bytes.
- Sends clock, reset and step-count signals out. The code comment says 40 kHz, but the timer setting works out to 20 kHz.

**Thoughts:** a finished rhythm box, and the clock output could drive other littleBits. The cymbal and quijada use 17 KB of the 24 KB of samples, so that is where to trim.

### Later synths

All of these are complete sketches. Most carry GPLv3 notices; XR10's sketch has MIT-style terms, though its page says LGPL. Sizes are Uno builds unless noted. None has been built for the 32U4 yet, so allow a few KB more for USB.

| Sketch | Chip | Samples | Flash | RAM |
|---|---|---|---|---|
| CZ1 | ATtiny85 | none | under 8 KB (chip limit) | under 512 bytes |
| Infinity37 | ATmega328 | none | 3.9 KB | 299 bytes |
| micro-TS | ATmega328 | none | 4.6 KB | 83 bytes |
| Tiny-TS | ATmega328 | none | 5.9 KB | 269 bytes |
| microBeat | ATtiny85 | 6.1 KB | under 8 KB (chip limit) | under 512 bytes |
| Drum8 | ATmega328 version | 6.0 KB | 9.2 KB | 453 bytes |
| XR10 | ATmega328 | 22.1 KB | 23.7 KB | 13 bytes |
| RMX-6 | ATmega328 | 22.5 KB | 24.2 KB | 21 bytes |

### CZ1

[Code](https://github.com/4-3is4-me/CZ1) · GPLv3

- A Casio CZ style phase distortion oscillator, which sounds like a saw wave going through a resonant low-pass filter. There is no actual filter.
- The trick: a second sine phase runs at its own speed and restarts with every cycle of the note. That speed sets the "resonance" pitch, and a falling ramp hides the click at each restart. It takes two sine table lookups and about ten lines of code.
- Runs at about 67 kHz, with 1V/octave pitch, one input for the resonance and one as a gate.

**Thoughts:** the best first port of Jan's work. Three inputs and one audio output is exactly the shape of a w6, and it leaves nearly all the flash free. Jan also made a bare [sine oscillator template](https://gist.github.com/DSP-Synthesizers/be8645694f62e0d2773de12e6b44aa32) for the same chip.

### Tiny-TS and micro-TS

[Tiny-TS code](https://gist.github.com/ramiabraham/b98fa11720477a7fc9fcfa2d833c9169) · [Tiny-TS build page](https://www.hackster.io/janost/tiny-ts-an-open-source-diy-touch-synthesizer-14ce7d) · micro-TS is in the [zip](#where-the-code-survives) · GPLv3

- Two detuned CZ1 oscillators plus an attack and release envelope on both volume and resonance, at about 35 kHz.
- Capacitive touch keys read straight from the chip's pins, with no extra parts. It counts how many instructions a pin takes to go high.
- Six knobs, 1V/octave pitch out and gate out.
- The larger mini-TS adds 25 keys and a small OLED menu on the same engine. The Breadboard-TS is a test bench with an oscilloscope display, not really a synth.

**Thoughts:** the CZ1 grown into a full instrument. The w6 doesn't have the pins for the keys and six knobs, so take the engine and play it from MIDI or a littleBits keyboard. The mini-TS is a good reference for a synth with an OLED menu.

### Infinity37

[Archive](https://notes.tiefpunkt.com/library/janostman-synths/), also in the [zip](#where-the-code-survives) · GPLv3

- 37 pulse-wave oscillators, one per key, each with its own envelope. All of them can sound at once.
- Silent keys are skipped, so time is only spent on notes you can hear.
- About 16.7 kHz sample rate, with an LFO on pulse width and MIDI in.

**Thoughts:** the most notes for the least code on this list. The sound code is one long run of near-identical blocks, easy to cut down to fewer keys. MIDI input needs moving to the w6's serial port registers.

### Drum8

[14-pin chip version](https://gist.github.com/dromer/f7e60e098c4d3fb56a8d83e6e288fa96) · [ATtiny85 version](https://gist.github.com/wyan/e636852c54530d1bc9e9c4975024bc27) · GPLv3

- Eight drums in 6 KB of samples, at 20 kHz.
- The first version has eight trigger inputs plus pitch and accent. The ATtiny85 version has one trigger, and a voltage picks the drum.

**Thoughts:** the easy answer to the size problem with D8, L8 and O2. It should fit on the w6 with room for patterns. The one-trigger version suits the w6's few inputs.

**Watch out:** the GitHub repo [4-3is4-me/Drum8](https://github.com/4-3is4-me/Drum8) holds the CZ1 sketch by mistake. Use the gists.

### microBeat

Listing on the saved blog page in the [zip](#where-the-code-survives) · GPLv3

- The O2 Minipops rhythm box, patterns included, squeezed into an ATtiny85's 8 KB.
- It fits because the samples are a quarter of the length: played at 5 kHz instead of 20 kHz.
- Knobs for tempo and pattern, plus clock out.

**Thoughts:** a middle ground would suit the w6: keep the drums at 20 kHz and use these short versions for the cymbal and quijada only.

### RMX-6 and XR10

[RMX-6 code](https://gist.github.com/anonymous/92c46cbea8e7cca0de256c69433e1d60) · [XR10 page](https://www.hackster.io/janost/xr10-open-source-drum-module-6b2b3f)

- Six drums, each with its own PWM output, trigger input and pitch knob. Same design, different sample sets.
- There is no mixing. Each of the six PWM pins plays one sound.

**Thoughts:** not a direct port, since the w6 has two audio snaps and too few pins. The idea is worth taking: kick on D5 and the rest on D9 would let each go through its own littleBits filter.

### Altered versions worth knowing

- [The Wee O3](https://github.com/mark-orion/The-Wee-O3): O2 Minipops on a Nano with voltage control of pitch, tempo and pattern, and a clock input. The readme says it works with the **littleBits output of the Korg SQ-1**. Free for non-commercial use.
- [o2-minipops](https://github.com/danielappelt/o2-minipops): adds MIDI clock sync.
- [Perculator Mini Pops](https://github.com/JuperTronic/Jupertronic_Perculator_Mini_Pops): built on the Wee O3 with new 1980s patterns and a display on a second Arduino.
- [ArduinoSolina](https://github.com/reaktanzstufe2000/ArduinoSolina): a cleaned-up, commented, MIDI-only Solina. The better starting point for a Solina port. Changes are CC BY-NC-SA 4.0.
- [GRAINS-Strings](https://github.com/duddex/GRAINS-Strings) and [GRAINS-O2Minipops](https://github.com/duddex/GRAINS-O2Minipops): versions for a small modular synth board. Not opened yet.

### Where the code survives

- [tiefpunkt's index](https://notes.tiefpunkt.com/library/janostman-synths/): the best starting point, with links to copies of most sketches.
- [Jan-Ostman-MCU-synth](https://github.com/xiaolaba/Jan-Ostman-MCU-synth): the repo is only a pointer to a [380 MB zip](https://drive.google.com/file/d/1-D_49Xt5H6MoAZn9cbzF6EJ3OYgIx0Qh/view) of sketches, saved blog pages and some board files. The original upload it credits is already gone.
- Not written for an AVR: the [dsp-G1](https://notes.tiefpunkt.com/library/janostman-synths/#dsp-g1--analog-modeling-synthesizer) analog modeling synth (NXP chip, source available) and the ESP8266 drum machines. A w6 port of the dsp-G1 is in [Sketches/DspG1](Sketches/DspG1), tested only in a simulator so far. Jan's ATtiny85 article about it never included the synth engine.
- **No code found yet:** Minimo (a Nano mono synth with a digital resonant filter), playWATCH and Camelion.

## Nano, Micro and Arduboy projects

Picked because they should move to the w6 with little work. "Builds" means it compiled for the Leonardo, which uses the w6's chip. None has been run on a w6.

**Arduboy tip:** this handheld game console has the w6's chip, and its speaker is wired to D5 and D13. D5 is a w6 output snap, so Arduboy music code is worth a look.

### GRAINS collection

[Code](https://github.com/eclab/grains) · mostly Apache 2.0, some GPL

- Dozens of programs for the AE Modular GRAINS module, which is a Nano with three knobs and one audio output.
- Sound comes out of D9, already a w6 output snap. Most sound programs use Mozzi, and need version 1.1.2, not 2.0.
- Of 18 programs tried, 15 built and fit with no code changes. Voice and Super were too big, and AKWF needs waveform files added first.

| Program | What it is | Share of w6 flash |
|---|---|---|
| DX | FM oscillator, two or three operators | 46% |
| Pluck | Plucked string | 69% |
| 808 | Sample player, TR-808 and other sounds included | 23% with its default sample |
| Booker | Hammond style organ | 51% |
| Byte | Bytebeat | 28% |
| Lattice | Drum patterns based on Mutable Instruments' [Grids](#grids) | 27% |

**Thoughts:** the best match found so far, and DX is a good first one to try. Most programs read five analog inputs (A0 to A4). The w6 has two on snaps, so the rest need the A2, A3 and A4 pads or fixed settings. Programs that use D8 as a trigger need that moved to D0.

### abSynth-FM

[Code](https://github.com/boochow/abSynth-FM) · no license stated

- FM synth with a 16-step sequencer and 16 stored sequences, for the Arduboy.
- Uses Timer4 for PWM at about 31 kHz on D5 and D13 together.
- Builds at 73% of the flash, screen code included.

**Thoughts:** a working example of Timer4 audio on the w6's own chip, useful even if the synth isn't ported. The Arduboy's screen and buttons need replacing. Ask the author about a license before reusing code.

### MozziScout

[Code](https://github.com/todbot/MozziScout) · MIT

- Mozzi sketches for the Oskitone Scout, a small keyboard kit.
- A two-oscillator mono synth with a resonant filter (49% of the flash), a five-oscillator chord organ (38%), and four drums plus a bass voice (93%).

**Thoughts:** clean, readable examples. The key scanning needs swapping for MIDI or a littleBits keyboard. Drums plus bass leaves almost no room for additions.

### 303duino

[Code](https://github.com/treisti/303duino) · no license stated

- TB-303 style MIDI synth with a resonant filter, envelope, glide, and saw or square wave, built on Mozzi.
- Builds at 80% of the flash. The author describes it as still in development.

**Thoughts:** eight knobs need cutting down or moving to MIDI. On the w6, its MIDI input has to move to the separate serial port, and that uses D0.

### MOD1 sketches

[Rob Heel's firmwares](https://github.com/rob-scape/hgw-mod1-firmwares) (MIT) · [a copy of HAGIWO's examples](https://github.com/ichingxs4all/MOD1-Hagiwo-examples)

- MOD1 is a Nano module by HAGIWO with three knobs, a button and four jacks.
- LFOs, envelopes, clock dividers, Euclidean rhythms, a Turing Machine style random sequencer and several chaos generators.

**Thoughts:** mostly control signals rather than sound, a good match for driving other littleBits. Many use Timer2, which the w6 lacks, so they won't compile until their output code is rewritten. The drum sequencer and Euclidean sketches don't, and built as they are.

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
