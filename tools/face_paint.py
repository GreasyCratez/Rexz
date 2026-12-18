"""The Rexz face print: the flat artwork tools/render_pedal.py lays on the 3D box.

    python tools/face_paint.py            writes tools/chassis/face.png (the texture)

Laid out like the polyrhythmic modulator it recreates (positions in face_geom.py), drawn by us from code:
- a cream enamel box with a deep navy printed panel inside a thin gold rule; every section boxed in thin gold lines;
- the top strip: VOL, three mode lamp plates, the glass window of the 4-digit display (its digits are live, drawn by
  make_skin.py), a cream strip of ten note-value cells under it, PRESET and TEMPO;
- the select box with the four shape pictures, and the four sections MOD / TREM / PAN / FILTER with their knob labels,
  mode lamps and button labels;
- the crown: our own acanthus scrollwork (leaves and volutes drawn from code, embossed gold) round the engraved cream
  and gold wordmark REXZ, the family logo (the Greasy.wtf mark, gc_mark.py) engraved above it, a 45 record on one side
  and a crown on the other.
Everything is drawn from code with fixed seeds. Nothing is traced or copied. MIT, (c) 2026 GreasyCratez.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import face_geom as G  # noqa: E402
import gc_mark  # noqa: E402  the family logo (Greasy.wtf mark)

MARK_W = 68.0                                        # the logo's width in face units (small; the wordmark stays the hero)
MARK_C = (300, 417.5)                                # its centre, above REXZ

K = 5                                                # texture pixels per face unit
FONT_ARCHIVO = os.path.join(HERE, "fonts", "ArchivoBlack-Regular.ttf")
FONT_SEMI = os.path.join(HERE, "fonts", "BarlowSemiCondensed-SemiBold.ttf")
FONT_MED = os.path.join(HERE, "fonts", "BarlowSemiCondensed-Medium.ttf")
FONT_SERIF = os.path.join(HERE, "fonts", "DejaVuSerif-Bold.ttf")
FONT_SCRIPT = os.path.join(HERE, "fonts", "SedgwickAve-Regular.ttf")

CREAM = (232, 226, 208)                              # the enamel (the 3D box's walls use the same colour)
CREAM_DEEP = (206, 196, 168)
NAVY = (24, 38, 106)                                 # the printed panel
NAVY_DEEP = (10, 18, 58)
GOLD = (208, 170, 86)
GOLD_HI = (248, 226, 156)
GOLD_LO = (122, 88, 34)
ORANGE = (238, 154, 56)                              # section titles
INK = (242, 240, 232)                                # the white print
INK_DIM = (196, 200, 216)


def value_noise(w, h, cell, rng):
    small = rng.random((h // cell + 3, w // cell + 3)).astype(np.float32)
    im = Image.fromarray((small * 255).astype(np.uint8), "L").resize((w + 2 * cell, h + 2 * cell), Image.BICUBIC)
    return np.asarray(im.crop((cell, cell, cell + w, cell + h)), np.float32) / 255.0


def font(path, size):
    return ImageFont.truetype(path, int(round(size * K)))


def P(pts):
    return [(x * K, y * K) for x, y in pts]


class Canvas:
    def __init__(self, base):
        self.im = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
        self.d = ImageDraw.Draw(self.im, "RGBA")

    def refresh(self):
        self.d = ImageDraw.Draw(self.im, "RGBA")

    def text(self, xy, s, size, fill=INK, path=FONT_SEMI, track=0.0, anchor="mm", alpha=255):
        f = font(path, size)
        ws = [self.d.textlength(ch, font=f) for ch in s]
        total = sum(ws) + track * K * (len(s) - 1)
        x = xy[0] * K - (total / 2 if anchor[0] == "m" else (total if anchor[0] == "r" else 0))
        for ch, w_ in zip(s, ws):
            self.d.text((x, xy[1] * K), ch, font=f, fill=tuple(fill) + (alpha,), anchor="l" + anchor[1])
            x += w_ + track * K
        return total / K

    def width(self, s, size, path=FONT_SEMI, track=0.0):
        f = font(path, size)
        return (sum(self.d.textlength(ch, font=f) for ch in s) + track * K * (len(s) - 1)) / K

    def line(self, pts, w=1.0, fill=INK, alpha=255):
        self.d.line(P(pts), fill=tuple(fill) + (alpha,), width=max(1, int(round(w * K))), joint="curve")

    def disc(self, cx, cy, r, fill, alpha=255):
        self.d.ellipse([(cx - r) * K, (cy - r) * K, (cx + r) * K, (cy + r) * K], fill=tuple(fill) + (alpha,))

    def ring(self, cx, cy, r, w, fill, alpha=255):
        self.d.ellipse([(cx - r) * K, (cy - r) * K, (cx + r) * K, (cy + r) * K], outline=tuple(fill) + (alpha,),
                       width=max(1, int(round(w * K))))

    def rrect(self, box, r, fill=None, outline=None, w=1.0, alpha=255):
        self.d.rounded_rectangle([v * K for v in box], radius=r * K, fill=None if fill is None else tuple(fill) + (alpha,),
                                 outline=None if outline is None else tuple(outline) + (alpha,), width=max(1, int(round(w * K))))

    def poly(self, pts, fill, alpha=255):
        self.d.polygon(P(pts), fill=tuple(fill) + (alpha,))

    def paste_mask(self, mask, xy, fill, alpha=255):
        layer = Image.new("RGBA", mask.size, tuple(fill) + (255,))
        layer.putalpha(mask.point(lambda v: v * alpha // 255))
        self.im.alpha_composite(layer, (int(round(xy[0])), int(round(xy[1]))))
        self.refresh()


# ----------------------------------------------------------------------------------------------------------------
# Ground: cream enamel, the navy panel in it
# ----------------------------------------------------------------------------------------------------------------
def ground():
    w, h = G.FW * K, G.FH * K
    rng = np.random.default_rng(90)
    peel = (value_noise(w, h, 3, rng) - 0.5) * 0.03 + (value_noise(w, h, 40, rng) - 0.5) * 0.04
    cream = np.array(CREAM, np.float32)[None, None, :] * (1.0 + peel)[..., None]
    v = np.linspace(0, 1, h, dtype=np.float32)[:, None]
    navy = np.array(NAVY, np.float32)[None, None, :] * (1.0 + peel * 1.3 - 0.10 * v)[..., None]
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle([G.PANEL[0] * K, G.PANEL[1] * K, G.PANEL[2] * K, G.PANEL[3] * K], radius=13 * K, fill=255)
    m = np.asarray(m, np.float32)[..., None] / 255.0
    return cream * (1 - m) + navy * m


# ----------------------------------------------------------------------------------------------------------------
# Small helpers: lamp bezels, buttons, waves, notes
# ----------------------------------------------------------------------------------------------------------------
def bezel(c, x, y, r):
    """The dark hole an LED or a button sits in (the 3D part stands in it)."""
    c.disc(x, y, r + 1.5, (3, 8, 26), 255)
    c.ring(x, y, r + 1.5, 0.55, GOLD, 200)


def label(c, x, y, s, size=12.5, col=INK, track=0.5, path=FONT_SEMI):
    return c.text((x, y), s, size, col, path=path, track=track)


def wave_icon(c, kind, cx, cy, w=14.0, h=9.0, lw=1.5, fill=INK):
    x0, x1, y0, y1 = cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2
    if kind == "saw_up":
        c.line([(x0, y1), (x1, y0), (x1, y1)], lw, fill)
    elif kind == "saw_dn":
        c.line([(x0, y1), (x0, y0), (x1, y1)], lw, fill)
    elif kind == "tri":
        c.line([(x0, y1), (cx, y0), (x1, y1)], lw, fill)
    elif kind == "square":
        c.line([(x0, y1), (x0, y0), (cx, y0), (cx, y1), (x1, y1), (x1, y0)], lw, fill)


def note_glyph(c, cx, cy, kind, col=NAVY_DEEP):
    """A tiny note symbol for the value strip: kind = whole, half, quarter, eighth, sixteenth + dotted / triplet."""
    base = kind.rstrip(".T")
    dotted, trip = kind.endswith("."), kind.endswith("T")
    hx, hy = cx - 1.0, cy + 3.4
    rx, ry = 2.7, 1.9
    hollow = base in ("whole", "half")
    ell = [(hx + rx * math.cos(a) * math.cos(-0.45) - ry * math.sin(a) * math.sin(-0.45),
            hy + rx * math.cos(a) * math.sin(-0.45) + ry * math.sin(a) * math.cos(-0.45)) for a in np.linspace(0, math.tau, 24)]
    c.poly(ell, col)
    if hollow:
        inner = [(hx + 0.55 * (px - hx), hy + 0.55 * (py - hy)) for px, py in ell]
        c.poly(inner, CREAM)
    if base != "whole":
        c.line([(hx + rx - 0.4, hy - 0.3), (hx + rx - 0.4, cy - 5.2)], 0.9, col)
    flags = {"eighth": 1, "sixteenth": 2}.get(base, 0)
    for i in range(flags):
        y = cy - 5.2 + i * 2.2
        c.line([(hx + rx - 0.4, y), (hx + rx + 2.4, y + 2.0), (hx + rx + 2.4, y + 3.8)], 0.9, col)
    if dotted:
        c.disc(hx + rx + 2.4, hy + 0.2, 0.9, col)
    if trip:
        c.text((cx + 0.5, cy - 7.2), "3", 6.2, col, path=FONT_SEMI)


# ----------------------------------------------------------------------------------------------------------------
# The top strip
# ----------------------------------------------------------------------------------------------------------------
def gold_box(c, box, r=6.0, w=1.1, alpha=255):
    c.rrect(box, r, outline=GOLD, w=w, alpha=alpha)


def top_strip(c):
    gold_box(c, G.STRIP, 7, 1.2)
    # mode lamp plates: cream with gold edges, the words in navy
    for (name, (u, v, _)), word in zip([(k, G.LEDS[k]) for k in ("mode_preset", "mode_tempo", "mode_div")], ("PRESET", "TEMPO", "DIVISIONS")):
        c.rrect([108, v - 10, 183, v + 10], 3.2, fill=CREAM, outline=GOLD, w=1.0)
        c.text((145.5, v + 0.3), word, 12.5, NAVY_DEEP, track=0.5)
        bezel(c, u, v, G.LED_R)
    # the display's glass window and the strip of note values
    x0, y0, x1, y1 = G.DISPLAY
    c.rrect([x0 - 2.5, y0 - 2.5, x1 + 2.5, y1 + 2.5], 5.5, fill=(4, 6, 16), outline=GOLD, w=1.0)
    c.rrect([x0, y0, x1, y1], 4, fill=(2, 4, 8))
    sx0, sy0, sx1, sy1 = G.NOTE_STRIP
    c.rrect([sx0, sy0, sx1, sy1], 3, fill=CREAM, outline=GOLD, w=1.0)
    cw = (sx1 - sx0) / 10.0
    kinds = ["whole", "half", "quarter.", "quarter", "quarterT", "eighth.", "eighth", "eighthT", "sixteenth"]
    for i in range(10):
        cx = sx0 + cw * (i + 0.5)
        if i:
            c.line([(sx0 + cw * i, sy0 + 2), (sx0 + cw * i, sy1 - 2)], 0.6, GOLD, 200)
        if i == 0:
            c.text((cx, sy0 + 7.5), "OFF", 7.8, NAVY_DEEP, track=0.0)
        else:
            note_glyph(c, cx, sy0 + 10.5, kinds[i - 1])
        c.text((cx, sy1 - 5.0), str(i), 9.5, NAVY_DEEP, path=FONT_SEMI)
    # the labels under the knobs
    label(c, 68, 108, "VOL", 13.5)
    label(c, 424, 97, "PRESET", 12.5)
    label(c, 424, 109, "SELECT/STORE", 10.8, INK_DIM, 0.3)
    label(c, 521, 109, "TEMPO", 13.5)
    bezel(c, *G.BUTTONS["Lock"], G.BTN_R)
    label(c, 562, 110, "LOCK", 10.8, INK_DIM, 0.4)


def select_box(c):
    gold_box(c, G.BOX_SELECT, 6, 1.1)
    bx, by = G.BUTTONS["Select"]
    bezel(c, bx, by, G.BTN_R)
    label(c, bx + 38, by + 0.5, "SELECT", 12.5)
    for i, kind in enumerate(("saw_up", "tri", "saw_dn", "square")):
        u, v, _ = G.LEDS["shape_%d" % i]
        wave_icon(c, kind, u, v - 14.5)
        bezel(c, u, v, G.LED_R)


# ----------------------------------------------------------------------------------------------------------------
# The four sections
# ----------------------------------------------------------------------------------------------------------------
def section_frames(c):
    for name, box in G.SECTIONS.items():
        gold_box(c, box, 6, 1.1)
    for name, (u, v) in G.SHAPE_WIN.items():
        hw, hh = G.SHAPE_WIN_W / 2.0, G.SHAPE_WIN_H / 2.0
        c.rrect([u - hw, v - hh, u + hw, v + hh], 3, fill=(4, 8, 24), outline=GOLD, w=0.9)
    titles = {"MOD": 0, "TREM": -6, "PAN": -6, "FILTER": 0}
    for name, box in G.SECTIONS.items():
        cx = (box[0] + box[2]) / 2.0 + titles[name]
        c.text((cx, 190), name, 16.0, ORANGE, path=FONT_ARCHIVO, track=0.7)


def knob_labels(c):
    for k, (u, v, r) in G.DIV_KNOBS.items():
        label(c, u, v + 36, "DIVISION", 12.5)
    names = {"ModDepth": "DEPTH", "ModFb": "FEEDBACK", "TremDepth": "DEPTH", "PanDepth": "DEPTH", "FiltDepth": "DEPTH", "FiltRes": "RES"}
    for k, (u, v, r) in G.SMALL_KNOBS.items():
        label(c, u, v + 23, names[k], 12.5)


def buttons_and_lamps(c):
    for k, (u, v) in G.BUTTONS.items():
        if k in ("Select", "Lock"):
            continue
        bezel(c, u, v, G.BTN_R)
    words = {"Type": "TYPE", "ModRInv": "R INV", "ModShape": "SHAPE", "TremShape": "SHAPE", "PanShape": "SHAPE",
             "Mode": "MODE", "FiltRInv": "R INV", "FiltShape": "SHAPE"}
    for k, w_ in words.items():
        u, v = G.BUTTONS[k]
        label(c, u, v + 17.5, w_, 11.8, INK, 0.4)
    # lamps and their words
    for k, (u, v, _) in G.LEDS.items():
        if k.startswith("type_") or k.startswith("mode_") and k[5:].isdigit():
            bezel(c, u, v, G.LED_R)
    for i, w_ in enumerate(("VIB", "FLN", "CHR", "PHS")):
        u, v, _ = G.LEDS["type_%d" % i]
        label(c, u, v - 13, w_, 11.5, INK, 0.5)
    for i, w_ in enumerate(("LPF", "HPF", "BPF")):
        u, v, _ = G.LEDS["mode_%d" % i]
        label(c, u, v - 13, w_, 11.5, INK, 0.5)
    for i in range(4):
        u, v, _ = G.LEDS["pulse_%d" % i]
        bezel(c, u, v, G.PULSE_R)
    for k in ("lamp_tap", "lamp_byp"):
        u, v, _ = G.LEDS[k]
        bezel(c, u, v, G.LAMP_R)


# ----------------------------------------------------------------------------------------------------------------
# The crown: our own acanthus, a 45 and a crowned crate, the engraved wordmark
# ----------------------------------------------------------------------------------------------------------------
def leaf(mask_d, base, ang, length, width, curl, lobes=3, n=28, S=1.0):
    """One acanthus leaf: a spine that curls, a width that swells and breaks into pointed lobes."""
    x, y = base
    left, right, spine = [], [], []
    step = length / n
    for i in range(n + 1):
        t = i / n
        a = ang + curl * t * t
        if i:
            x += step * math.cos(a)
            y += step * math.sin(a)
        swell = math.sin(math.pi * min(1.0, t * 1.04) ** 0.75)
        saw = 1.0 - 0.55 * (((t * lobes) % 1.0) ** 1.4)
        w = width * swell * (0.55 + 0.45 * saw) * (0.6 + 0.4 * (1 - t * 0.5))
        nx, ny = -math.sin(a), math.cos(a)
        spine.append((x, y))
        left.append((x + nx * w, y + ny * w))
        right.append((x - nx * w, y - ny * w))
    mask_d.polygon([(px * S, py * S) for px, py in left + right[::-1]], fill=255)
    if width > 5.5 and n >= 20:                   # a groove down the middle: the vein
        mask_d.line([(px * S, py * S) for px, py in spine[3:int(n * 0.82)]], fill=0, width=max(1, int(0.55 * S)))
    return (x, y)


def volute(mask_d, centre, r0, turns, a0, thick, S=1.0, direction=1):
    """A scroll stem spiralling in to its eye, tapering as it goes; returns points along it."""
    pts = []
    n = int(70 * turns)
    for i in range(n + 1):
        t = i / n
        a = a0 + direction * turns * math.tau * t
        r = r0 * (1.0 - 0.9 * t) ** 1.1
        pts.append((centre[0] + r * math.cos(a), centre[1] + r * math.sin(a), a, 1 - t))
    for x, y, a, rem in pts:
        w = thick * (0.35 + 0.65 * rem)
        mask_d.ellipse([(x - w) * S, (y - w) * S, (x + w) * S, (y + w) * S], fill=255)
    return pts


def acanthus_mask(side):
    """The scroll for one side (side -1 = left of the wordmark, +1 = right), as an L mask the size of the print."""
    S = K
    m = Image.new("L", (G.FW * S, G.FH * S), 0)
    d = ImageDraw.Draw(m)
    cx0 = G.WORD_C[0]
    mirror = side > 0

    def X(x):
        return 2 * cx0 - x if mirror else x

    class D:
        """Draw in left-side coordinates; mirror on the way in."""

        def polygon(self, pts, fill):
            d.polygon([((2 * cx0 * S - x) if mirror else x, y) for x, y in pts], fill=fill)

        def ellipse(self, box, fill):
            x0, y0, x1, y1 = box
            if mirror:
                x0, x1 = 2 * cx0 * S - x1, 2 * cx0 * S - x0
            d.ellipse([x0, y0, x1, y1], fill=fill)

        def line(self, pts, fill, width):
            d.line([((2 * cx0 * S - x) if mirror else x, y) for x, y in pts], fill=fill, width=width)

    dd = D()
    # one sprig: a wavy stem from the wordmark outward, leaves alternating up and down along it (shorter toward the
    # tip, curling back), and a volute at the outer end
    y0 = 447.0
    for i in range(61):
        t = i / 60
        x = 226 - 100 * t
        y = y0 + 3.2 * math.sin(t * math.pi * 2.0)
        w = 2.0 - 0.9 * t
        dd.ellipse([(x - w) * S, (y - w) * S, (x + w) * S, (y + w) * S], fill=255)
    eye = (113, 449)
    volute(dd, eye, 11.5, 1.25, math.radians(-30), 1.7, S, direction=-1)
    spec = [(224, 44, 9.0, 52), (205, 40, 8.4, 54), (186, 36, 7.6, 56), (167, 31, 6.8, 58), (148, 26, 5.8, 60), (131, 21, 4.8, 62)]
    for k, (x, ln, wd, cu) in enumerate(spec):
        t = (226 - x) / 100.0
        y = y0 + 3.2 * math.sin(t * math.pi * 2.0)
        up = 217.0 - 6 * k
        leaf(dd, (x, y - 1), math.radians(up), ln, wd, math.radians(cu), 3 if ln > 24 else 2, S=S)
        leaf(dd, (x, y + 1), math.radians(360 - up), ln * 0.92, wd * 0.9, math.radians(-cu), 3 if ln > 24 else 2, S=S)
    return m


def engrave(c, mask, depth=1.0, hi=GOLD_HI, lo=GOLD_LO, base=GOLD, light=(-1.0, -1.0), outline=NAVY_DEEP, shadow=True):
    """Lay a gold (or cream) relief on the canvas: shaded by a blurred copy of the mask, a dark line round it."""
    a = np.asarray(mask, np.float32) / 255.0
    sm = np.asarray(mask.filter(ImageFilter.GaussianBlur(1.15 * K)), np.float32) / 255.0
    gy, gx = np.gradient(sm)
    sh = np.clip(0.5 + depth * 9.0 * (gx * light[0] + gy * light[1]) / math.hypot(*light) * K, 0, 1)
    sh = sh[..., None]
    top = np.array(hi, np.float32)
    bot = np.array(lo, np.float32)
    col = np.array(base, np.float32) * (0.78 + 0.45 * sh[..., 0:1] ) * 0.8
    col = np.where(sh > 0.5, np.array(base, np.float32) + (top - np.array(base, np.float32)) * (sh - 0.5) * 2,
                   np.array(base, np.float32) + (bot - np.array(base, np.float32)) * (0.5 - sh) * 2)
    if shadow:
        sdw = mask.filter(ImageFilter.GaussianBlur(1.3 * K))
        sdw = ImageChops.offset(sdw, int(1.0 * K), int(1.2 * K))
        c.paste_mask(sdw, (0, 0), (0, 0, 0), 150)
    edge = mask.filter(ImageFilter.MaxFilter(int(1.3 * K) | 1))
    ring = ImageChops.subtract(edge, mask)
    c.paste_mask(ring, (0, 0), outline, 255)
    layer = np.concatenate([col, (a * 255)[..., None]], axis=2)
    c.im.alpha_composite(Image.fromarray(np.clip(layer, 0, 255).astype(np.uint8), "RGBA"))
    c.refresh()


def serif_word(c, text, cap_h, cx, cy, track=3.0):
    """REXZ in the engraved serif: a mask the size of the print."""
    f = ImageFont.truetype(FONT_SERIF, 400)
    glyphs = []
    for ch in text:
        m = Image.new("L", (700, 700), 0)
        ImageDraw.Draw(m).text((100, 560), ch, font=f, fill=255, anchor="ls")
        glyphs.append(m.crop(m.getbbox()))
    sv = cap_h * K / max(g.height for g in glyphs)
    parts = [g.resize((max(1, int(g.width * sv)), max(1, int(g.height * sv))), Image.LANCZOS) for g in glyphs]
    gap = track * K
    total = int(sum(p.width for p in parts) + gap * (len(parts) - 1))
    full = Image.new("L", c.im.size, 0)
    x = cx * K - total / 2
    for p in parts:
        full.paste(p, (int(x), int(cy * K - p.height / 2)))
        x += p.width + gap
    return full


def script_mask(c, text, size, cx, cy, rot=-3.0):
    f = ImageFont.truetype(FONT_SCRIPT, int(size * K))
    tmp = Image.new("L", (int(size * K * len(text) * 0.7), int(size * K * 2.2)), 0)
    ImageDraw.Draw(tmp).text((tmp.width / 2, tmp.height / 2), text, font=f, fill=255, anchor="mm")
    tmp = tmp.crop(tmp.getbbox()).rotate(rot, Image.BICUBIC, expand=True)
    full = Image.new("L", c.im.size, 0)
    full.paste(tmp, (int(cx * K - tmp.width / 2), int(cy * K - tmp.height / 2)))
    return full


def record_badge(c, cx, cy, r=14.0):
    """A little 45 record: a gold disc in a navy ring, grooves, a gold label and the big hole."""
    c.disc(cx, cy, r + 1.4, GOLD_HI)
    c.disc(cx, cy, r + 0.6, NAVY_DEEP)
    c.disc(cx, cy, r, (8, 12, 30))
    for gr in (r - 1.6, r - 3.2, r - 4.8, r - 6.4):
        c.ring(cx, cy, gr, 0.35, GOLD, 150)
    c.disc(cx, cy, r * 0.42, GOLD)
    c.disc(cx, cy, r * 0.42 - 1.2, (214, 70, 54))
    c.disc(cx, cy, r * 0.22, NAVY_DEEP)
    c.disc(cx, cy, r * 0.10, GOLD_HI)
    # a bright arc glint
    c.d.arc([(cx - r + 1.0) * K, (cy - r + 1.0) * K, (cx + r - 1.0) * K, (cy + r - 1.0) * K], 200, 250, fill=(255, 255, 255, 120),
            width=int(0.8 * K))


def crate_badge(c, cx, cy, r=14.0):
    """A record crate with a crown over it, in gold on a navy disc."""
    c.disc(cx, cy, r + 1.4, GOLD_HI)
    c.disc(cx, cy, r + 0.6, NAVY_DEEP)
    c.disc(cx, cy, r, (8, 12, 30))
    # crate: a box with slats and two records standing in it
    x0, x1, y0, y1 = cx - 8.0, cx + 8.0, cy + 0.5, cy + 9.5
    c.poly([(x0 + 1.6, y0 - 4.2), (x0 + 3.2, y0 - 4.2), (x0 + 3.2, y0), (x0 + 1.6, y0)], GOLD_HI)
    c.poly([(x0 + 5.2, y0 - 5.4), (x0 + 6.8, y0 - 5.4), (x0 + 6.8, y0), (x0 + 5.2, y0)], (214, 70, 54))
    c.poly([(x1 - 7.0, y0 - 4.6), (x1 - 5.4, y0 - 4.6), (x1 - 5.4, y0), (x1 - 7.0, y0)], GOLD_HI)
    c.poly([(x1 - 3.4, y0 - 4.0), (x1 - 1.8, y0 - 4.0), (x1 - 1.8, y0), (x1 - 3.4, y0)], (214, 70, 54))
    c.rrect([x0, y0, x1, y1], 0.8, fill=GOLD)
    for yy in (y0 + 3.0, y0 + 6.0):
        c.line([(x0, yy), (x1, yy)], 0.6, GOLD_LO)
    c.rrect([x0, y0, x1, y1], 0.8, outline=GOLD_LO, w=0.5)
    # the crown: a band, five points, little balls on the tips
    bx0, bx1, by1 = cx - 7.0, cx + 7.0, cy - 6.0
    c.poly([(bx0, by1), (bx0, by1 - 7.2), (bx0 + 3.5, by1 - 3.4), (cx, by1 - 8.6), (bx1 - 3.5, by1 - 3.4), (bx1, by1 - 7.2), (bx1, by1)],
           GOLD_HI)
    c.rrect([bx0, by1 - 0.2, bx1, by1 + 2.0], 0.6, fill=GOLD)
    for tx, ty in ((bx0, by1 - 7.2), (cx, by1 - 8.6), (bx1, by1 - 7.2)):
        c.disc(tx, ty, 1.0, (214, 70, 54))


def crown_badge(c, cx, cy, r=14.0):
    """A crown (rex = king) in gold on a navy disc, with a red jewel on each point."""
    c.disc(cx, cy, r + 1.4, GOLD_HI)
    c.disc(cx, cy, r + 0.6, NAVY_DEEP)
    c.disc(cx, cy, r, (8, 12, 30))
    bx0, bx1, by1 = cx - 8.0, cx + 8.0, cy + 5.0
    c.poly([(bx0, by1), (bx0, by1 - 10.0), (bx0 + 4.0, by1 - 4.8), (cx, by1 - 12.0), (bx1 - 4.0, by1 - 4.8), (bx1, by1 - 10.0), (bx1, by1)],
           GOLD_HI)
    c.rrect([bx0, by1 - 0.4, bx1, by1 + 2.6], 0.7, fill=GOLD)
    c.line([(bx0 + 0.6, by1 + 1.1), (bx1 - 0.6, by1 + 1.1)], 0.5, GOLD_LO)
    for tx, ty in ((bx0, by1 - 10.0), (cx, by1 - 12.0), (bx1, by1 - 10.0)):
        c.disc(tx, ty, 1.3, (214, 70, 54))
    c.disc(cx, by1 + 1.1, 1.0, (60, 120, 220))


def crown(c):
    """The footer: scrollwork both sides, the badges, the wordmark with its script line and its tag."""
    for side in (-1, 1):
        m = acanthus_mask(side)
        engrave(c, m)
    record_badge(c, 140, 456)
    crown_badge(c, 460, 456)
    # the engraved wordmark
    wm = serif_word(c, "REXZ", 29.0, G.WORD_C[0], G.WORD_C[1] + 1.0, 3.6)
    halo = wm.filter(ImageFilter.MaxFilter(int(3.4 * K) | 1)).filter(ImageFilter.GaussianBlur(0.9 * K))
    c.paste_mask(halo, (0, 0), NAVY_DEEP, 235)
    engrave(c, wm, depth=0.8, hi=(255, 250, 236), lo=(168, 150, 112), base=(238, 228, 200), outline=GOLD, shadow=True)
    # the family logo (the Greasy.wtf mark, tools/gc_mark.py), engraved in gold where the maker's script line sits.
    # Never generic text: handbook brand-and-look.md "Logo", rule of 2026-12-12, repeated by the user 2026-12-18.
    lw = MARK_W * K
    lm = gc_mark.mask(lw)
    mk = Image.new("L", c.im.size, 0)
    mk.paste(lm, (int(MARK_C[0] * K - lm.width / 2), int(MARK_C[1] * K - lm.height / 2)))
    c.paste_mask(mk.filter(ImageFilter.MaxFilter(int(2.0 * K) | 1)), (0, 0), NAVY_DEEP, 235)
    c.paste_mask(mk, (0, 0), GOLD_HI, 255)
    # the tag
    c.text((300, 469), "polyrhythmic modulator", 11.6, (238, 228, 200), path=FONT_MED, track=0.9)


def footswitch_tabs(c):
    label(c, G.FS["Tap"][0], 474.5, "TAP", 12.5, INK, 0.8)
    label(c, G.FS["Bypass"][0], 474.5, "BYPASS", 12.5, INK, 0.8)


PAINT = None


def paint():
    c = Canvas(ground())
    rule = Image.new("L", c.im.size, 0)
    ImageDraw.Draw(rule).rounded_rectangle([v * K for v in G.RULE], radius=9 * K, outline=255, width=int(1.5 * K))
    c.paste_mask(rule, (0, 0), GOLD, 255)
    top_strip(c)
    select_box(c)
    section_frames(c)
    knob_labels(c)
    buttons_and_lamps(c)
    crown(c)
    footswitch_tabs(c)
    return c.im.convert("RGB")


if __name__ == "__main__":
    out_dir = os.path.join(HERE, "chassis")
    os.makedirs(out_dir, exist_ok=True)
    im = paint()
    im.save(os.path.join(out_dir, "face.png"), optimize=True)
    im.resize((G.FW * 2, G.FH * 2), Image.LANCZOS).save(os.path.join(out_dir, "face_look.png"))
    print("face_paint: %dx%d -> %s" % (im.width, im.height, os.path.join(out_dir, "face.png")))
