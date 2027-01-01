#!/usr/bin/env python3
"""Draws the 80x24 title art of every theme and writes src/art.h (Videotex bytes).
Usage: make_art.py [folder for preview PNGs]
Shades: 0 = black ... 7 = white. Each 2x3 cell may hold at most 2 shades."""
import math, os, sys
W, H = 80, 24
px = []

def clear():
    global px
    px = [[0] * W for _ in range(H)]

def dot(x, y, s):
    if 0 <= x < W and 0 <= y < H: px[y][x] = s

def box(x, y, w, h, s):
    for j in range(y, y + h):
        for i in range(x, x + w): dot(i, j, s)

def cells(rows, cx, cy, shades):
    """Pattern where each character is one whole 2x3 cell."""
    for r, line in enumerate(rows):
        for c, ch in enumerate(line):
            if ch != '.': box((cx + c) * 2, (cy + r) * 3, 2, 3, shades[r])

FONT = {'M':["X...X","XX.XX","X.X.X","X...X","X...X"], 'I':["X"]*5,
        'S':["XXX","X..","XXX","..X","XXX"], 'T':["XXX",".X.",".X.",".X.",".X."],
        'R':["XXX","X.X","XX.","X.X","X.X"], 'A':["XXX","X.X","XXX","X.X","X.X"],
        'L':["X..","X..","X..","X..","XXX"], 'O':["XXX","X.X","X.X","X.X","XXX"],
        'C':["XXX","X..","X..","X..","XXX"], 'E':["XXX","X..","XX.","X..","XXX"],
        'P':["XXX","X.X","XXX","X..","X.."]}

def word(text, cx, shades):
    for ch in text:
        cells(FONT[ch], cx, 1, shades)
        cx += len(FONT[ch][0]) + 1

def two_shades():
    """Reduces every cell to its best two shades, for drawings with soft shading."""
    for cy in range(0, H, 3):
        for cx in range(0, W, 2):
            spots = [(cx + i, cy + j) for j in range(3) for i in range(2)]
            v = [px[y][x] for x, y in spots]
            if len(set(v)) <= 2: continue
            near = lambda p, a, b: a if abs(p - a) <= abs(p - b) else b
            a, b = min(((a, b) for a in set(v) for b in set(v) if a < b),
                       key=lambda ab: sum((p - near(p, *ab)) ** 2 for p in v))
            for x, y in spots: px[y][x] = near(px[y][x], a, b)

# ---------------------------------------------------------------- MISTRAL: wind and a Minitel

def mistral():
    # thin streaks (x, y, length, shade), one shade per cell row and area
    for x, y, l, s in [(26,1,20,2),(52,1,24,3),(34,19,30,3),(68,19,10,3),
                       (26,22,16,2),(46,22,34,2)]:
        box(x, y, l, 1, s)
    # curled ends of two gusts
    for x, y, s in [(46,0,2),(47,0,2),(76,0,3),(77,0,3),(64,18,3),(65,18,3)]: dot(x, y, s)
    box(1, 1, 20, 17, 4)                       # case, 11 cells wide
    dot(1, 1, 0); dot(20, 1, 0)                # rounded corners
    box(2, 3, 14, 12, 0)                       # screen
    cells(["X...X", "XX.XX", "X.X.X", "X...X"], 2, 1, [7, 6, 5, 4])
    for y in (4, 7, 10): box(18, y, 2, 1, 0)   # vents
    box(0, 18, 22, 6, 5)                       # keyboard
    for y in (19, 21):
        for x in range(2, 20, 2): dot(x, y, 0)
    box(6, 23, 10, 1, 0)
    word("MISTRAL", 13, [7, 6, 5, 4, 3])       # like a sunset fading out

# ---------------------------------------------------------------- ORACLE: a crystal ball

def sparkle(x, y, s):
    """A small four-pointed star, x and y are its centre."""
    box(x - 1, y, 3, 1, s); box(x, y - 1, 1, 3, s)

def oracle():
    cx, cy, rx, ry = 10.5, 8.5, 9.5, 8.8       # ball
    for y in range(H):
        for x in range(W):
            dx, dy = (x - cx) / rx, (y - cy) / ry
            d = dx * dx + dy * dy
            if d > 1: continue
            shade = 5 if d > 0.80 else 3 if d > 0.55 else 2
            # mist turning inside: two spiral arms
            turn = math.atan2(dy, dx) - 4.5 * math.sqrt(d)
            if d < 0.62 and math.sin(2 * turn) > 0.35: shade = 6 if d < 0.25 else 4
            dot(x, y, shade)
    box(4, 3, 2, 3, 7); box(6, 3, 2, 1, 7)     # reflection
    box(5, 18, 12, 2, 6); box(3, 20, 16, 1, 6) # stand
    box(1, 21, 20, 3, 4)
    for x in range(2, 20, 4): box(x, 22, 2, 1, 0)
    # crescent moon at the right edge
    for y in range(15):
        for x in range(70, W):
            if ((x - 75) / 4.6) ** 2 + ((y - 7) / 6.6) ** 2 <= 1 and \
               ((x - 77.6) / 4.0) ** 2 + ((y - 5.8) / 5.9) ** 2 > 1: dot(x, y, 6)
    for x, y, s in [(28,1,4),(58,1,5),(36,21,3),(50,20,5),(66,21,4),(77,5,7)]: sparkle(x, y, s)
    for x, y, s in [(24,1,2),(43,1,3),(48,0,2),(25,21,5),(30,19,2),(43,22,2),(57,22,3),(61,19,2),(73,19,3),(77,22,2)]: dot(x, y, s)
    word("ORACLE", 11, [7, 6, 5, 4, 3])

# ---------------------------------------------------------------- ESPACE: a planet and a station

def espace():
    for x, y, s in [(25,1,3),(31,0,5),(39,1,2),(47,0,4),(55,1,6),(61,0,2),(67,1,4),(27,19,4),(33,22,2),
                    (41,20,5),(47,23,3),(53,19,2),(23,9,3),(23,14,5),(1,1,4),(3,22,3),(21,22,5),(0,16,2)]: dot(x, y, s)
    cx, cy, rx, ry = 11.5, 11.5, 7.6, 8.6        # planet, lit from the upper left
    for y in range(H):
        for x in range(W):
            dx, dy = (x - cx) / rx, (y - cy) / ry
            if dx * dx + dy * dy > 1: continue
            light = -0.62 * dx - 0.45 * dy + 0.64 * math.sqrt(1 - dx * dx - dy * dy)
            dot(x, y, max(1, min(6, round(1 + 5.4 * light))))
    for y in range(H):                         # ring, in front of the planet only below the middle
        for x in range(24):
            u, v = x - cx, (y - cy) + 0.36 * (x - cx)
            r = math.sqrt((u / 11.6) ** 2 + (v / 3.4) ** 2)
            behind = v < 0 and (u / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1
            if behind: continue
            if 0.74 <= r <= 1.02: dot(x, y, 7)
            elif 0.60 < r < 0.74 or 1.02 < r < 1.16:
                if px[y][x] and (u / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1: dot(x, y, 0)
    # space station below the title: solar panels, truss and modules
    for x in (52, 57, 70, 75):
        box(x, 19, 4, 5, 3)
        box(x, 21, 4, 1, 0)
    box(51, 21, 29, 1, 6)
    box(63, 19, 5, 5, 6)
    dot(64, 20, 0); dot(66, 20, 0); dot(64, 22, 0); dot(66, 22, 0)
    box(65, 18, 1, 1, 6)
    word("ESPACE", 13, [7, 6, 5, 4, 3])

# ---------------------------------------------------------------- Videotex

CODE = [0, 4, 1, 5, 2, 6, 3, 7]                # shade -> Videotex colour number
BITS = [1, 2, 4, 8, 16, 64]                    # block -> bit in the G1 character

def encode(name):
    out = bytearray()
    for r in range(8):
        out += bytes([0x1F, 0x41 + r, 0x41, 0x0E])   # position row, graphics set
        fg, bg, last, run = 7, 0, None, 0
        def flush():
            nonlocal run
            while run > 0:
                n = min(run, 63)
                out.extend([0x12, 0x40 + n] if n > 2 else [last] * n); run -= n
        for c in range(40):
            v = [px[r*3 + j][c*2 + i] for j in range(3) for i in range(2)]
            s = sorted(set(v))
            assert len(s) <= 2, f"{name}: cell row {r+1} col {c+1} has shades {s}"
            if len(s) == 1:                    # solid: use what is already selected if possible
                if s[0] == bg: nf, nb, on = fg, bg, bg + 100
                else: nf, nb, on = s[0], bg, s[0]
            else:
                nb, nf = (s[1], s[0]) if s[1] == bg else (s[0], s[1]); on = nf
            b = 0x20 + sum(BITS[k] for k in range(6) if v[k] == on)
            if b == 0x7F: b = 0x5F
            if (nf, nb) != (fg, bg) or b != last:
                flush()
                if nf != fg: out += bytes([0x1B, 0x40 + CODE[nf]])
                if nb != bg: out += bytes([0x1B, 0x50 + CODE[nb]])
                fg, bg, last = nf, nb, b
                out.append(b)
            else: run += 1
        flush()
    return out

here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, '..', 'src', 'art.h'), 'w') as f:
    f.write("// Generated by tools/make_art.py. Do not edit by hand.\n#pragma once\n#include <Arduino.h>\n")
    for draw in (mistral, oracle, espace):
        clear()
        draw()
        two_shades()
        name = draw.__name__
        out = encode(name)
        f.write(f"\nconst uint8_t ART_{name.upper()}[] = {{\n")
        for i in range(0, len(out), 16): f.write("  " + ", ".join(f"0x{b:02X}" for b in out[i:i+16]) + ",\n")
        f.write("};\n")
        print(f"{name}: {len(out)} bytes, {len(out)/480:.1f} s at 4800 baud")
        if len(sys.argv) > 1:
            from PIL import Image
            im = Image.new('L', (W, H)); im.putdata([[0,75,110,140,170,200,228,255][s] for row in px for s in row])
            im.resize((W*10, H*8), 0).save(os.path.join(sys.argv[1], name + '.png'))
