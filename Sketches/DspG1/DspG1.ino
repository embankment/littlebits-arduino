// dsp-G1 virtual analog synth for the littleBits w6 Arduino bit (ATmega32U4)
//
// Port of Jan Ostman's dsp-G1, a 5-note paraphonic synth with three oscillators
// per note, a resonant low-pass filter, two ADSR envelopes and an LFO.
//
// Original for the NXP LPC810: Copyright 2016 DSP Synthesizers Sweden.
// Author: Jan Ostman. See original/dspG1.c.
// The sample buffer follows his 2019 ATtiny85 article:
// https://web.archive.org/web/20190724010040/https://blog.dspsynth.eu/the-dsp-g1-synth-on-the-attiny85/
// Modified for the w6 in January 2027.
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It comes WITHOUT ANY WARRANTY. See the LICENSE file in this folder.
//
// Pins:  D0 MIDI in    A0 cutoff knob    A1 resonance knob
//        D9 audio out (switch on "pwm")
//        D5 filter envelope out (switch on "analog")

#pragma GCC optimize("O2")  // the sound engine needs the speed

#include <util/atomic.h>

//-------- Options -----------------------

#define DEMO 0          // 1 = play a chord loop by itself, no MIDI needed
#define MIDI_CHANNEL 1  // 1-16
#define OCTAVE 0        // 0 = standard MIDI tuning. The original code works out
                        // two octaves higher; set 2 for that.
#define GAIN 2          // 1 = original level, where one note uses a fifth of the
                        // range. 2 is louder and clips only on rare peaks.

//-------- Timing ------------------------

// The chip ran one sample every 1137 cycles of 48 MHz. The w6 gets the same 1137
// cycles at 16 MHz, so its sample rate is a third: 14072 Hz. Each sample lasts
// three PWM periods, which puts the PWM carrier at 42 kHz.
const uint16_t PWM_STEPS = 379;
const uint16_t SAMPLE_CYCLES = PWM_STEPS * 3;
const uint8_t ENV_SAMPLES = 86;  // between envelope steps. Chip: 257
const uint8_t LFO_STEPS = 4;     // envelope steps per LFO step

//-------- Synth parameters --------------

uint16_t cutoff = 65535;
uint16_t resonance = 0;
uint16_t attack0 = 0xFFFF, decay0 = 0xFFFF, sustain0 = 0xFFFF, release0 = 0xFFFF;  // amp
uint16_t attack1 = 0xFFFF, decay1 = 0xFFFF, sustain1 = 0xFFFF, release1 = 0xFFFF;  // filter
uint8_t detune = 1;
uint8_t range = 64;
uint8_t envMod = 0;
uint8_t lfoMod = 0;
uint8_t waveShape = 255;  // 0 triangle, 127 square, 255 saw
uint8_t wrap = 0;
uint8_t lfoRate = 0;
uint8_t lfoWave = 0;
uint8_t gated = 0;        // release time was set, so notes ring on

const uint16_t OUT_SCALE = GAIN * 1626;  // filter range to PWM steps
uint16_t volume = OUT_SCALE;

//-------- Engine state ------------------

struct Osc
{
	uint8_t phase[3];  // 24-bit, top byte indexes the wavetable
	uint8_t step[3];
};
Osc osc[15];
uint8_t held[5];   // note of the key holding each voice, 0 if free
uint8_t pitch[5];  // note each voice is sounding, 0 if silent

uint8_t idleOscs = 15;  // oscillators with no pitch, parked at wave[0]

uint8_t wave[256] __attribute__((aligned(256)));  // signed samples + 128
uint16_t waveSum = 0;                             // all 256 entries added up

int16_t stage[8];  // filter, from the input at [7] to the output at [0]
uint16_t filterCoef = 65535;
uint16_t loopMix = 65535;

bool trig = false;  // any key down
uint8_t state0 = 0, state1 = 0;
uint16_t volume0 = 0, volume1 = 0;
uint16_t volumeSmooth = 0;
uint8_t envCount = 1, lfoCount = 1;
uint8_t lfoPhase = 0;

//-------- Sample buffer -----------------

const uint8_t BUFFER = 32;
volatile uint16_t buffer[BUFFER];
volatile uint8_t readIndex = 0;
volatile uint8_t writeIndex = 0;

ISR(TIMER3_OVF_vect)
{
	uint8_t r = readIndex;
	if (r != writeIndex)
	{
		OCR1A = buffer[r & (BUFFER - 1)];
		readIndex = r + 1;
	}
}

//-------- Math --------------------------

// (a * b) >> 16, rounded. Leaves out the product of the two low bytes, which can
// only shift the result by one.
static inline __attribute__((always_inline)) int16_t mulHigh(int16_t a, uint16_t b)
{
	int16_t result;
	uint8_t low;
	asm(
		"mulsu %B[a], %B[b] \n\t"
		"movw  %A[r], r0    \n\t"
		"mul   %A[a], %B[b] \n\t"
		"mov   %[low], r0   \n\t"
		"add   %A[r], r1    \n\t"
		"clr   r1           \n\t"
		"adc   %B[r], r1    \n\t"
		"mulsu %B[a], %A[b] \n\t"
		"sbci  %B[r], 0     \n\t"  // borrow if the product was negative
		"add   %[low], r0   \n\t"
		"adc   %A[r], r1    \n\t"
		"clr   r1           \n\t"
		"adc   %B[r], r1    \n\t"
		"lsl   %[low]       \n\t"
		"adc   %A[r], r1    \n\t"
		"adc   %B[r], r1    \n\t"
		: [r] "=&d" (result), [low] "=&r" (low)
		: [a] "a" (a), [b] "a" (b));
	return result;
}

static inline uint16_t addSat(uint16_t a, uint16_t b)
{
	uint16_t sum = a + b;
	return sum < a ? 0xFFFF : sum;
}

static inline uint16_t subSat(uint16_t a, uint16_t b)
{
	return a > b ? a - b : 0;
}

uint8_t nextNoise()
{
	static uint16_t noise = 1;
	for (uint8_t i = 0; i < 8; i++) noise = (noise >> 1) ^ (-(noise & 1) & 0xB400);
	return noise;
}

//-------- Oscillators -------------------

// Advances one oscillator and adds its wavetable entry to the sum. 25 cycles.
// Z points at osc[], X at the wavetable.
#define OSC_STEP(n) \
	"ldd r0, Z+" #n "*6+0 \n\t"  "ldd r18, Z+" #n "*6+3 \n\t" \
	"add r0, r18          \n\t"  "std Z+" #n "*6+0, r0  \n\t" \
	"ldd r0, Z+" #n "*6+1 \n\t"  "ldd r18, Z+" #n "*6+4 \n\t" \
	"adc r0, r18          \n\t"  "std Z+" #n "*6+1, r0  \n\t" \
	"ldd r26, Z+" #n "*6+2 \n\t" "ldd r18, Z+" #n "*6+5 \n\t" \
	"adc r26, r18         \n\t"  "std Z+" #n "*6+2, r26 \n\t" \
	"ld  r18, X           \n\t" \
	"add %A[sum], r18     \n\t" \
	"adc %B[sum], r1      \n\t"

static inline int16_t runOscillators()
{
	uint16_t sum = 0;
	Osc* o = osc;
	uint8_t* w = wave;
	asm volatile(
		OSC_STEP(0) OSC_STEP(1) OSC_STEP(2) OSC_STEP(3) OSC_STEP(4)
		OSC_STEP(5) OSC_STEP(6) OSC_STEP(7) OSC_STEP(8) OSC_STEP(9)
		"adiw r30, 60 \n\t"
		OSC_STEP(0) OSC_STEP(1) OSC_STEP(2) OSC_STEP(3) OSC_STEP(4)
		: [sum] "+r" (sum), "+z" (o), "+x" (w)
		:
		: "r18", "memory");

	// Take out the constant part, so idle oscillators add nothing and every shape
	// swings around the middle. The chip left it in, which cost it headroom.
	uint8_t active = 15 - idleOscs;
	uint16_t center = idleOscs * wave[0] + active * (uint8_t)(waveSum >> 8)
		+ ((uint16_t)(active * (uint8_t)waveSum) >> 8);
	return (int16_t)(sum - center) * 4;  // leaves headroom for resonance
}

//-------- Filter ------------------------

static inline __attribute__((always_inline)) int16_t pole(uint8_t i, int16_t in)
{
	int16_t t = stage[i];
	t += mulHigh(in - t, filterCoef);
	stage[i] = t;
	return t;
}

// Eight one-pole stages with feedback, as on the chip. There, every stage waited
// one sample, so the feedback loop was 8 samples long. At a third of the rate it
// has to be much shorter: 4 samples at low cutoff settings, sliding to 3 at high
// ones, keeps the resonant peak within about 15% of the chip's pitch.
static inline int16_t runFilter(int16_t in)
{
	static int16_t older = 0;
	int16_t newer = stage[0];
	int16_t feedback = older + mulHigh(newer - older, loopMix);
	older = newer;

	int16_t t = in - mulHigh(feedback, resonance);
	if (t > 16383) t = 16383;
	if (t < -16383) t = -16383;

	// Last stages first, so that stage[2] and stage[5] are one sample old.
	int16_t out = pole(0, pole(1, stage[2]));
	pole(2, pole(3, pole(4, stage[5])));
	pole(5, pole(6, pole(7, t)));
	return out;
}

// freq is the chip's filter setting, 0-65535. One step here stands for three of
// the chip's, so what is left over after a step is cubed.
void setFilter(uint16_t freq)
{
	uint16_t rest = 65535 - freq;
	uint16_t cube = ((uint32_t)rest * rest) >> 16;
	cube = ((uint32_t)cube * rest) >> 16;
	filterCoef = 65535 - cube;

	if (freq <= 32768) loopMix = 0;
	else if (freq >= 32768 + 24576) loopMix = 65535;
	else loopMix = (freq - 32768) / 3 * 8;
}

//-------- Envelopes and LFO -------------

void runEnvelope(uint8_t& state, uint16_t& level, uint16_t a, uint16_t d, uint16_t s, uint16_t r)
{
	if (!trig)
	{
		level = subSat(level, r);
		return;
	}
	if (state == 1)
	{
		level = subSat(level, d);
		if (s > level)
		{
			level = s;
			state = 2;
		}
	}
	if (state == 0)
	{
		level = addSat(level, a);
		if (level == 0xFFFF) state = 1;
	}
}

void runEnvelopes()
{
	runEnvelope(state0, volume0, attack0, decay0, sustain0, release0);
	runEnvelope(state1, volume1, attack1, decay1, sustain1, release1);

	uint16_t duty = ((uint32_t)volume1 * SAMPLE_CYCLES) >> 16;
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { OCR3A = duty; }
}

void applyFilterMod(int16_t lfo)
{
	int32_t freq = (int32_t)lfo * lfoMod + (uint16_t)(volume1 >> 8) * envMod + (int32_t)cutoff;
	if (freq > 65535) freq = 65535;
	if (freq < 0) freq = 0;
	setFilter(freq);
}

void runLfo()
{
	lfoPhase += lfoRate;
	if (lfoWave < 64)
	{
		uint8_t tri = lfoPhase & 127;
		if (lfoPhase & 128) tri = 127 - tri;
		applyFilterMod(127 - (int16_t)(tri << 1));
	}
	else if (lfoPhase & 128)  // sample and hold: a new random value each cycle
	{
		applyFilterMod(nextNoise());
		lfoPhase = 0;
	}
}

//-------- Notes -------------------------

// Oscillator steps for MIDI notes 36-47 (C2 to B2)
#define STEP(hz) ((uint32_t)((hz) * 16777216.0 * SAMPLE_CYCLES / F_CPU + 0.5))
const uint32_t STEPS[12] = {
	STEP(65.4064), STEP(69.2957), STEP(73.4162), STEP(77.7817), STEP(82.4069), STEP(87.3071),
	STEP(92.4986), STEP(97.9989), STEP(103.826), STEP(110.000), STEP(116.541), STEP(123.471)};

uint32_t noteStep(uint8_t note)
{
	uint32_t step = STEPS[note % 12];
	int8_t octave = note / 12 - 3 + OCTAVE;
	return octave < 0 ? step >> -octave : step << octave;
}

void setStep(Osc& o, uint32_t step)
{
	if (step >> 23) step = 0;  // above half the sample rate, so keep it silent
	bool wasIdle = !(o.step[0] | o.step[1] | o.step[2]);
	o.step[0] = step;
	o.step[1] = step >> 8;
	o.step[2] = step >> 16;

	if (step && wasIdle) idleOscs--;
	if (!step && !wasIdle)
	{
		o.phase[2] = 0;
		idleOscs++;
	}
}

void tuneVoice(uint8_t voice)
{
	uint32_t base = noteStep(pitch[voice]);
	if (base >> 24) base = 1UL << 24;  // too high to play, and the math below would overflow
	uint32_t upper = base + ((base * range) >> 6);
	uint32_t spread = (((base * detune) >> 8) * 41) >> 10;  // up to 2%
	Osc* o = &osc[voice * 3];
	setStep(o[0], base);
	setStep(o[1], upper + spread);
	setStep(o[2], upper - spread);
}

void silenceVoice(uint8_t voice)
{
	pitch[voice] = 0;
	for (uint8_t i = 0; i < 3; i++) setStep(osc[voice * 3 + i], 0);
}

// Retuning every voice takes longer than a sample, so a detune or range change
// only asks for it, and the background work does one voice at a time.
uint8_t nextRetune = 5;

void retune()
{
	if (nextRetune == 5) return;
	if (pitch[nextRetune]) tuneVoice(nextRetune);
	nextRetune++;
}

void noteOff(uint8_t note)
{
	bool anyHeld = false;
	for (uint8_t i = 0; i < 5; i++)
	{
		if (held[i] == note)
		{
			held[i] = 0;
			if (!gated) silenceVoice(i);
		}
		if (held[i]) anyHeld = true;
	}
	if (!anyHeld) trig = false;
}

void noteOn(uint8_t note)
{
	if (!trig && gated)
		for (uint8_t i = 0; i < 5; i++) silenceVoice(i);

	for (uint8_t i = 0; i < 5; i++)
	{
		if (held[i]) continue;
		held[i] = pitch[i] = note;
		tuneVoice(i);
		if (!trig)
		{
			trig = true;
			state0 = state1 = 0;
		}
		return;
	}
}

//-------- MIDI --------------------------

const uint16_t ENV_RATES[32] = {
	16383, 15385, 14386, 13387, 12388, 11389, 10390, 9391, 8392, 7393, 6394, 5395, 4396, 3397, 2398, 1399,
	400, 375, 351, 327, 303, 279, 255, 231, 207, 183, 159, 135, 111, 87, 63, 39};

void controlChange(uint8_t cc, uint8_t value)
{
	uint16_t level = (uint16_t)value << 9;
	uint16_t rate = ENV_RATES[value >> 2];
	switch (cc)
	{
		case 74: cutoff = level; break;
		case 71: resonance = level; break;
		case 82: attack1 = rate; break;
		case 83: decay1 = rate; break;
		case 28: sustain1 = level; break;
		case 29: release1 = rate; break;
		case 81: envMod = value << 1; break;
		case 1: lfoMod = value << 1; break;

		case 76: waveShape = value << 1; break;
		case 4: wrap = value << 1; break;
		case 21: range = value; nextRetune = 0; break;
		case 93: detune = value; nextRetune = 0; break;

		case 73: attack0 = rate; break;
		case 75: decay0 = rate; break;
		case 31: sustain0 = level; break;
		case 72: release0 = rate; gated = value; break;
		case 7: volume = ((uint32_t)level * OUT_SCALE) >> 16; break;

		case 16: lfoRate = (value >> 1) + 1; break;
		case 20: lfoWave = value; break;
	}
}

void handleMidi(uint8_t in)
{
	static uint8_t status = 0, data1 = 0;
	static bool haveData1 = false;

	if (in >= 0xF8) return;  // clock and other real-time bytes
	if (in & 0x80)
	{
		status = in < 0xF0 ? in : 0;
		haveData1 = false;
		return;
	}
	if (!status) return;

	uint8_t type = status & 0xF0;
	if (type == 0xC0 || type == 0xD0) return;  // one data byte, not used
	if (!haveData1)
	{
		data1 = in;
		haveData1 = true;
		return;
	}
	haveData1 = false;
	if ((status & 0x0F) != MIDI_CHANNEL - 1) return;

	if (type == 0x90 && in) noteOn(data1);
	else if (type == 0x80 || type == 0x90) noteOff(data1);
	else if (type == 0xB0) controlChange(data1, in);
}

//-------- Background work ---------------

// Redraws the wavetable one entry at a time, sliding toward the chosen shape.
void drawWave()
{
	static uint8_t i = 0;
	int8_t tri = i & 127;
	if (i & 128) tri = 127 - tri;
	int8_t square = i & 128 ? 127 : -127;
	int8_t saw = i - 127;

	int16_t sum;
	uint8_t shape = waveShape;
	if (shape < 128) sum = tri * ((127 - shape) * 2) + square * (shape * 2);
	else sum = square * ((255 - shape) * 2) + saw * ((shape - 128) * 2);

	int8_t target = i <= wrap ? -sum >> 8 : sum >> 8;
	uint8_t now = wave[i];
	uint8_t next = ((int8_t)(now - 128) + target + 256) >> 1;
	wave[i] = next;
	waveSum += next - now;
	i++;
}

// A knob takes over from MIDI once it is turned. The pull-ups keep an input with
// nothing attached steady, so it never takes over.
void readKnobs()
{
	static uint8_t knob = 0;
	static uint16_t last[2] = {0xFFFF, 0xFFFF};
	if (ADCSRA & _BV(ADSC)) return;

	uint16_t value = ADC;
	uint16_t change = value > last[knob] ? value - last[knob] : last[knob] - value;
	if (last[knob] == 0xFFFF) last[knob] = value;
	else if (change > 7)
	{
		last[knob] = value;
		if (knob == 0) cutoff = value << 6;
		else resonance = value << 6;
	}

	knob ^= 1;
	ADMUX = _BV(REFS0) | (knob ? 6 : 7);  // A1 is ADC6, A0 is ADC7
	ADCSRA |= _BV(ADSC);
}

#if DEMO
void runDemo()  // called once per sample
{
	static const uint8_t CHORDS[4][4] = {{45, 60, 64, 67}, {41, 57, 60, 64}, {48, 55, 64, 71}, {43, 59, 62, 65}};
	static uint16_t count = 0;
	static uint8_t beat = 0;
	static bool ready = false;
	if (count++ == 0)
	{
		const uint8_t* chord = CHORDS[beat >> 2 & 3];
		uint8_t step = beat & 3;
		if (!ready)
		{
			ready = true;
			controlChange(74, 30);   // cutoff
			controlChange(71, 80);   // resonance
			controlChange(81, 90);   // filter envelope amount
			controlChange(83, 84);   // filter decay
			controlChange(28, 20);   // filter sustain
			controlChange(72, 90);   // amp release
			controlChange(93, 40);   // detune
		}
		if (step == 0) for (uint8_t i = 0; i < 4; i++) noteOn(chord[i]);
		if (step == 3) for (uint8_t i = 0; i < 4; i++) noteOff(chord[i]);
		beat++;
	}
	if (count >= 6000) count = 0;
}
#endif

//-------- Main --------------------------

void renderSample()
{
	if (!--envCount)
	{
		envCount = ENV_SAMPLES;
		runEnvelopes();
		if (!--lfoCount)
		{
			lfoCount = LFO_STEPS;
			runLfo();
		}
	}
	volumeSmooth += (volume0 >> 6) - (volumeSmooth >> 6);
	if (!(volume0 | (volumeSmooth >> 6))) volumeSmooth = 0;

	int16_t out = runFilter(runOscillators());
	out = mulHigh(mulHigh(out, volumeSmooth), volume) + PWM_STEPS / 2;
	if (out < 0) out = 0;
	if (out > (int16_t)PWM_STEPS - 1) out = PWM_STEPS - 1;

	uint8_t w = writeIndex;
	buffer[w & (BUFFER - 1)] = out;
	writeIndex = w + 1;
}

void setup()
{
	for (uint16_t i = 0; i < 256; i++) waveSum += wave[i] = i;

	pinMode(5, OUTPUT);
	pinMode(9, OUTPUT);
	pinMode(A0, INPUT_PULLUP);
	pinMode(A1, INPUT_PULLUP);
	analogRead(A0);  // the core sets up the ADC

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		GTCCR = _BV(TSM) | _BV(PSRSYNC);  // hold the timers so they start together

		// Timer1: audio PWM on D9. Fast PWM up to ICR1, no prescaler.
		TCCR1A = _BV(COM1A1) | _BV(WGM11);
		ICR1 = PWM_STEPS - 1;
		OCR1A = PWM_STEPS / 2;
		TCNT1 = 0;
		TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);

		// Timer3: sample clock, and envelope PWM on D5.
		TCCR3A = _BV(COM3A1) | _BV(WGM31);
		ICR3 = SAMPLE_CYCLES - 1;
		OCR3A = 0;
		TCNT3 = 0;
		TCCR3B = _BV(WGM33) | _BV(WGM32) | _BV(CS30);
		TIMSK3 = _BV(TOIE3);

		GTCCR = 0;
	}

	Serial1.begin(31250);
}

void loop()
{
	// Stay in here: going back to the Arduino core costs time on every pass.
	for (;;)
	{
		if (Serial1.available()) handleMidi(Serial1.read());

		if ((uint8_t)(writeIndex - readIndex) < BUFFER)
		{
#if DEMO
			runDemo();
#endif
			renderSample();
		}
		else
		{
			drawWave();
			retune();
			readKnobs();
		}
	}
}
