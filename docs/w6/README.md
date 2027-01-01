# w6 Arduino bit: front and back

Both views have USB at the top. These are drawings made from littleBits' own board file, not photos, so colors and part shapes are approximate. The pad positions and wiring come straight from the file. The front layout and labels match a [product photo of the real board](https://www.adafruit.com/product/1888); the back hasn't been compared with a photo.

Open the [front](w6-front.png) or [back](w6-back.png) at full size, or use the SVGs ([front](w6-front.svg), [back](w6-back.svg)) to zoom without blur.

## Front

![w6 front, labeled](w6-front.png)

## Back

![w6 back, labeled](w6-back.png)

## Worth knowing for music

These come from the schematic and have not been measured on a real board.

- **I2C pads:** D2 (SDA) and D3 (SCL) have two bare pads on the front, handy for a small OLED. The pull-up resistors next to them were left off, so the display needs its own.
- **Analog mode is a low filter:** with the D5 or D9 switch on "analog", the output passes through a three-stage filter that starts cutting at about 154 Hz. That suits envelopes and control voltages. Use "pwm" for audio.
- **Raw D5 and D9:** both snaps go through an op amp in either switch position. The pads marked "D5 raw" and "D9 raw" on the back are the direct chip signals.
- **D6 and D8:** these have no labeled pad, but each reaches a capacitor pad on the back. The 1 nF capacitor to VCC there slows fast signals unless it's removed.
- **USB PWR jumper:** bridging it ties USB power to the snap power rail. It's open by default, so don't bridge it while a power bit is also connected.

V and G beside the snap pins are VCC and ground.

## Source and license

Drawn by [draw_w6.py](draw_w6.py) from `LB_BIT_w6_ARDUINO-v03(4-5)OHW.brd` in [littlebitselectronics/eagle-files](https://github.com/littlebitselectronics/eagle-files/tree/bf0eef574955c6eb809f0bfe21496f3248c0aa91/WIRE/LB_BIT_w6_ARDUINO) (commit `bf0eef5`). littleBits publishes that design under the [CERN Open Hardware License v1.2](https://scancode-licensedb.aboutcode.org/cern-ohl-1.2.html), and the four images here are under the same license rather than this repository's MIT license. The littleBits logo, font and color scheme are reserved by littleBits, so they aren't reproduced. Your board could be a different revision.
