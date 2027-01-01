#!/usr/bin/env python3
"""Draw labeled front/back SVGs of the littleBits w6 from its EAGLE board file.

Usage: python3 draw_w6.py path/to/LB_BIT_w6_ARDUINO-v03(4-5)OHW.brd [output_dir]

Positions come from the board file, and labels are attached by net name, so a
label can only land on a pad that is really wired to that signal.
"""
import math
import os
import sys
import xml.etree.ElementTree as ET
from html import escape

S = 40                      # pixels per mm
MARGIN_X, MARGIN_Y = 25, 4  # mm around the board, for labels
TOP = 5                     # extra mm for the title
COL = {"power": "#c0392b", "gnd": "#555b66", "analog": "#1b7f4d",
       "digital": "#1f5fbf", "pwm": "#b35c00", "spi": "#7a3db8", "info": "#3a4250"}


class Board:
    def __init__(self, path):
        b = ET.parse(path).getroot().find(".//board")
        self.plain, self.signals = b.find("plain"), b.find("signals")
        self.pkgs = {(l.get("name"), p.get("name")): p
                     for l in b.find("libraries") for p in l.iter("package")}
        self.net = {(c.get("element"), c.get("pad")): s.get("name")
                    for s in self.signals for c in s.iter("contactref")}
        self.parts = {}
        for e in b.find("elements"):
            if not (-35 < float(e.get("x")) < 50 and 5 < float(e.get("y")) < 40):
                continue  # drawing frame, logos, legend
            r = e.get("rot") or "R0"
            self.parts[e.get("name")] = dict(
                e=e, pkg=self.pkgs[e.get("library"), e.get("package")],
                mir="M" in r, ang=float(r.lstrip("SMR")), x=float(e.get("x")), y=float(e.get("y")))

    @staticmethod
    def place(p, x, y):
        """Package coordinates to board coordinates: rotate first, then mirror."""
        a = math.radians(p["ang"])
        x, y = x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)
        return p["x"] + (-x if p["mir"] else x), p["y"] + y

    def pads(self, name):
        """Yield (pad element, x, y, net)."""
        p = self.parts[name]
        for t in p["pkg"]:
            if t.tag in ("pad", "smd"):
                yield (t, *self.place(p, float(t.get("x")), float(t.get("y"))),
                       self.net.get((name, t.get("name"))))

    def find(self, name, net):
        hits = [(x, y) for _, x, y, n in self.pads(name) if n == net]
        assert len(hits) == 1, (name, net, hits)
        return hits[0]


class View:
    """Portrait view: USB at the top. Front has the inputs on the left."""

    def __init__(self, board, back):
        self.b, self.back, self.out = board, back, []
        self.w = (26.3 + 2 * MARGIN_X) * S
        self.h = (73.25 + 2 * MARGIN_Y + TOP) * S

    def pt(self, x, y):
        px = (y - 9.1) if self.back else (35.4 - y)
        return (MARGIN_X + px) * S, (TOP + MARGIN_Y + 44.2 - x) * S

    def add(self, s):
        self.out.append(s)

    def line(self, x1, y1, x2, y2, width, color, curve=None, op=1):
        (a, b), (c, d) = self.pt(x1, y1), self.pt(x2, y2)
        if curve:
            cu = float(curve)
            r = math.hypot(c - a, d - b) / (2 * math.sin(math.radians(abs(cu)) / 2))
            sweep = int((cu > 0) == self.back)
            path = f"M{a:.1f} {b:.1f}A{r:.1f} {r:.1f} 0 {int(abs(cu) > 180)} {sweep} {c:.1f} {d:.1f}"
        else:
            path = f"M{a:.1f} {b:.1f}L{c:.1f} {d:.1f}"
        self.add(f'<path d="{path}" fill="none" stroke="{color}" stroke-width="{width * S:.1f}" '
                 f'stroke-linecap="round" opacity="{op}"/>')

    def rect(self, x1, y1, x2, y2, fill, r=0.0, stroke="none", op=1):
        (a, b), (c, d) = self.pt(x1, y1), self.pt(x2, y2)
        self.add(f'<rect x="{min(a, c):.1f}" y="{min(b, d):.1f}" width="{abs(a - c):.1f}" '
                 f'height="{abs(b - d):.1f}" rx="{r * S:.1f}" fill="{fill}" stroke="{stroke}" '
                 f'stroke-width="3" opacity="{op}"/>')

    def circle(self, x, y, d, fill):
        a, b = self.pt(x, y)
        self.add(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="{d / 2 * S:.1f}" fill="{fill}"/>')

    def text(self, px, py, s, size, fill="#fff", anchor="middle", weight=600):
        self.add(f'<text x="{px:.1f}" y="{py:.1f}" font-size="{size}" fill="{fill}" '
                 f'text-anchor="{anchor}" font-weight="{weight}" dominant-baseline="central">{escape(s)}</text>')

    def near(self, x, y, s, dx=0, dy=0, size=40, fill="#fff"):
        """Text on the board beside a pad; dx is in image mm, mirrored on the back."""
        a, b = self.pt(x, y)
        self.text(a + (-dx if self.back else dx) * S, b + dy * S, s, size, fill)

    def box(self, name, w, h, fill, r=0.2, op=1):
        """Component body, w by h in package coordinates."""
        p = self.b.parts[name]
        self.rect(*self.b.place(p, -w / 2, -h / 2), *self.b.place(p, w / 2, h / 2), fill, r, "#0006", op)

    def board(self):
        side, other = ("16", "1") if self.back else ("1", "16")
        self.rect(-29.05, 13.65, 44.2, 30.85, "#1d3b4f", 0.2)
        for n, p in self.b.parts.items():
            if "BITSNAP" in p["pkg"].get("name"):
                self.rect(*Board.place(p, 0.205, 0.21), *Board.place(p, 13.005, 4.7), "#1d3b4f")
        for layer, col in ((other, "#274c63"), (side, "#35657f")):
            for w in self.b.signals.iter("wire"):
                if w.get("layer") == layer:
                    self.line(*(float(w.get(k)) for k in ("x1", "y1", "x2", "y2", "width")), col, w.get("curve"))
        for v in self.b.signals.iter("via"):
            self.circle(float(v.get("x")), float(v.get("y")), 0.55, "#4b7f9a")
        for w in self.b.plain.iter("wire"):
            if w.get("layer") == "20":
                self.line(*(float(w.get(k)) for k in ("x1", "y1", "x2", "y2")), 0.08, "#0d2230")
        for n, p in self.b.parts.items():
            for w in p["pkg"].iter("wire"):
                if w.get("layer") == "20":
                    self.line(*Board.place(p, float(w.get("x1")), float(w.get("y1"))),
                              *Board.place(p, float(w.get("x2")), float(w.get("y2"))), 0.08, "#0d2230", w.get("curve"))

    def components(self):
        here = {n: p for n, p in self.b.parts.items() if p["mir"] == self.back}
        for n, p in here.items():
            for t, x, y, net in self.b.pads(n):
                if t.tag != "smd":
                    continue
                dx, dy = float(t.get("dx")), float(t.get("dy"))
                a = math.radians(p["ang"] + float((t.get("rot") or "R0").lstrip("R")))
                w = abs(dx * math.cos(a)) + abs(dy * math.sin(a))
                h = abs(dx * math.sin(a)) + abs(dy * math.cos(a))
                self.rect(x - w / 2, y - h / 2, x + w / 2, y + h / 2, "#d9c27a", 0.08)
        for n, p in here.items():
            k, v = p["pkg"].get("name"), p["e"].get("value")
            if v == "DNP" or v == "NM":
                continue
            if k == "AYZ0202":
                self.box(n, 7.2, 3.5, "#aeb6bd")
                self.box(n, 3.4, 1.5, "#20262c")
            elif k.startswith("USB"):
                self.box(n, 7.5, 5.0, "#b9c0c6")
            elif k == "QFN44ML7X7":
                self.box(n, 7, 7, "#14181c")
            elif k.startswith("CRYSTAL"):
                self.box(n, 5, 3.2, "#b9c0c6")
            elif k == "SOT23-5":
                self.box(n, 2.9, 1.6, "#14181c")
            elif k == "LED-1206":
                self.box(n, 2.0, 1.5, "#f3d33c")
            elif k.startswith(("CAP-", "RES-", "0805", "CT/", "PTC", "MINIMELF")):
                big = k in ("PTC-1206", "MINIMELF")
                small = k.endswith("0603")
                self.box(n, 1.9 if big else 0.8 if small else 1.1, 1.6 if big else 0.8 if small else 1.25,
                         "#b08a5a" if k.startswith("CAP") else "#20262c", 0.05)
        for n, p in self.b.parts.items():  # holes go through both sides
            for t in p["pkg"]:
                if t.tag not in ("pad", "hole"):
                    continue
                x, y = Board.place(p, float(t.get("x")), float(t.get("y")))
                d = float(t.get("drill"))
                if t.tag == "pad":
                    self.circle(x, y, float(t.get("diameter") or d + 0.7), "#d9c27a")
                elif not self.back and ("USB" in p["pkg"].get("name") or p["pkg"].get("name") == "AYZ0202"):
                    continue  # hidden under the part
                self.circle(x, y, d, "#0b1318")

    def callouts(self, items):
        """items: (x, y, column 'L'/'R' as seen on the front, name, note, colour)."""
        for side in "LR":
            col = [i for i in items if (i[2] == side) != self.back]
            col.sort(key=lambda i: self.pt(i[0], i[1])[1])
            want = [self.pt(i[0], i[1])[1] for i in col]
            gap, ys = 2.45 * S, []
            for y in want:
                ys.append(max(y, ys[-1] + gap) if ys else y)
            for _ in range(200):  # relax the pushed-down labels back around their pads
                for k in range(len(ys)):
                    lo = ys[k - 1] + gap if k else 0
                    hi = ys[k + 1] - gap if k + 1 < len(ys) else self.h
                    ys[k] = min(max(want[k], lo), hi) if lo <= hi else ys[k]
                    if k + 1 < len(ys) and ys[k + 1] - ys[k] <= gap + 1 and want[k] < ys[k] + 1 and want[k + 1] < ys[k + 1] - 5:
                        ys[k] = max(lo, ys[k] - 4)
            edge = (MARGIN_X - 3.0) * S if side == "L" else self.w - (MARGIN_X - 3.0) * S
            sgn = -1 if side == "L" else 1
            for (x, y, _, name, note, kind), ly in zip(col, ys):
                px, py = self.pt(x, y)
                c = COL[kind]
                bw = max(3.2 * S, len(name) * 27 + 36)
                knee = edge - sgn * 2.0 * S
                for stroke, sw in (("#fff", 9), (c, 5)):
                    self.add(f'<path d="M{px:.1f} {py:.1f}L{knee:.1f} {ly:.1f}L{edge:.1f} {ly:.1f}" '
                             f'fill="none" stroke="{stroke}" stroke-width="{sw}"/>')
                self.add(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="11" fill="{c}" stroke="#fff" stroke-width="4"/>')
                bx = edge - bw if side == "L" else edge
                self.add(f'<rect x="{bx:.1f}" y="{ly - 33:.1f}" width="{bw:.1f}" height="66" rx="12" fill="{c}"/>')
                self.text(bx + bw / 2, ly, name, 44)
                self.text(edge + sgn * (bw + 14), ly, note, 32, "#222a33", "end" if side == "L" else "start", 500)

    def save(self, path, title, sub):
        self.text(self.w / 2, 2.6 * S, title, 76, "#111820")
        self.text(self.w / 2, 5.0 * S, sub, 38, "#4a5560", weight=500)
        self.text(self.w / 2, self.h - 1.6 * S,
                  "Drawn from littleBits board file LB_BIT_w6_ARDUINO-v03(4-5), CERN OHL v1.2. Not a photo.",
                  30, "#4a5560", weight=500)
        with open(path, "w") as f:
            f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.w:.0f} {self.h:.0f}" '
                    f'width="{self.w:.0f}" height="{self.h:.0f}" font-family="Inter, Helvetica, Arial, sans-serif">'
                    f'<rect width="100%" height="100%" fill="#fff"/>{"".join(self.out)}</svg>\n')


def snaps(v, items):
    b = v.b
    for part, net, side, name, note, kind in (
            ("W6BSM1", "N$4", "L", "D0", "input snap, RX", "digital"),
            ("W6BSM2", "A0", "L", "A0", "input snap", "analog"),
            ("W6BSM3", "A1", "L", "A1", "input snap", "analog"),
            ("W6BSF1", "D1/TX", "R", "D1", "output snap, TX", "digital"),
            ("W6BSF2", "N$16", "R", "D5", "output snap, PWM", "pwm"),
            ("W6BSF3", "N$17", "R", "D9", "output snap, PWM", "pwm")):
        items.append((*b.find(part, net), side, name, note, kind))
        for net2, s in (("VCC", "V"), ("GND", "G")):
            v.near(*b.find(part, net2), s, 1.45 if side == "L" else -1.45, 0, 34, "#ffd9d2" if s == "V" else "#d5dbe2")


def headers(v, items):
    b = v.b
    for net, name in (("A2", "A2"), ("A3", "A3"), ("A4", "A4")):
        items.append((*b.find("W6JP2", net), "L", name, "pad, analog in", "analog"))
    for net, name in (("IO10*", "D10"), ("IO11*", "D11"), ("IO13*", "D13")):
        items.append((*b.find("W6JP1", net), "R", name, "pad, PWM", "pwm"))
    for net, s, dx in (("GND", "GND", -2.2), ("MOSI", "MOSI", -2.3), ("VCC", "VCC", -2.2),
                       ("RESET", "RST", 2.2), ("SCK", "SCK", 2.2), ("MISO", "MISO", 2.3)):
        v.near(*b.find("W6J1", net), s, dx, 0, 36)


def main():
    b = Board(sys.argv[1])
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.dirname(os.path.abspath(__file__))

    v, items = View(b, False), []
    v.board(); v.components(); snaps(v, items); headers(v, items)
    items += [(*b.find("W6J3", "D2/SDA"), "L", "D2", "pad, I2C SDA", "digital"),
              (*b.find("W6J3", "D3/SCL"), "L", "D3", "pad, I2C SCL", "digital"),
              (25.9, 22.0, "R", "PULL-UPS", "I2C, left empty", "info")]
    for part, s in (("W6LED1", "RX"), ("W6LED2", "TX"), ("W6J2", "USB PWR")):
        v.near(b.parts[part]["x"], b.parts[part]["y"], s, 0, 1.35, 34)
    for sw, n in (("W6SW1", "D5"), ("W6SW2", "D9")):
        x, y = b.parts[sw]["x"], b.parts[sw]["y"]
        items.append((x, y, "R", "SWITCH", f"{n}: up analog, down pwm", "info"))
    v.callouts(items)
    v.near(42.3, 22.5, "USB", 0, 0, 44, "#20262c")
    v.save(os.path.join(out, "w6-front.svg"), "littleBits w6 Arduino: front", "USB at the top, inputs on the left, outputs on the right")

    v, items = View(b, True), []
    v.board(); v.components(); snaps(v, items); headers(v, items)
    items += [(*b.find("W6R19", "D5*"), "L", "D5 raw", "before filter/op amp", "pwm"),
              (*b.find("W6R24", "IO9*"), "L", "D9 raw", "before filter/op amp", "pwm"),
              (*b.find("W6C28", "IO8"), "R", "D8", "1 nF to VCC", "digital"),
              (*b.find("W6C29", "D6*"), "R", "D6", "1 nF to VCC", "digital"),
              (b.parts["W6U6"]["x"], b.parts["W6U6"]["y"], "R", "OP AMP", "buffers D9", "info"),
              (b.parts["W6U7"]["x"], b.parts["W6U7"]["y"], "R", "OP AMP", "buffers D5", "info")]
    v.callouts(items)
    v.near(18.1, 22.5, "ATmega", 0, -0.6, 44)
    v.near(18.1, 22.5, "32U4", 0, 0.7, 44)
    v.near(25.7, 22.5, "16 MHz", 0, 0, 34, "#20262c")
    v.save(os.path.join(out, "w6-back.svg"), "littleBits w6 Arduino: back", "Flipped like a page: USB still at the top, inputs now on the right")


if __name__ == "__main__":
    main()
