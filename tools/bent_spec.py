"""bent_spec.py - Rexz's BENT page: the polyrhythmic modulator's DSP board after a circuit bender got to it (drawn by
tools/bent_board.py, the family's shared board; this file only says what is on Rexz's board).

The board is a small DSP effects box: a DSP chip (crystal Y1) runs the four modulators and the delay line, a codec turns
the audio to numbers and back, an MCU runs the tempo, the LFO clocks, the lamps and the four-digit display, an SRAM holds
the delay line and a regulator feeds the lot. The bends:
  CLOCK POT  a trimpot across the codec's clock           -> the sample rate drops: aliasing and grit
  BITS       the codec's low data lines lifted            -> fewer bits: a gritty staircase
  JITTER     a cap pulled on the MCU's timer              -> every LFO wanders off the beat grid
  CROSS      a wire between the section LFO lines         -> the sections leak into each other's rates: chaos
  RING       the display multiplex line patched to audio  -> a ring-mod / buzz at the LFO rate
  SKIP       a lifted SRAM address line                   -> the delay line jumps
  CORE       three taped jumpers on the clock lines       -> Stock, Overclk (every LFO x2), Brownout (random LFO resets)
  BEND       the toggle that switches all of it in (down = the stock pedal)
Royal-purple solder mask, a crown over a 45 in the copper, REV GC-90.

Q-Links in COLUMNS (the house direction): left column (bank 1) Clock Pot, Bits, Jitter, Cross; right column (bank 2)
Ring, Skip, Core, BEND. The two-column layout and the crown mascot are registered here at import, so bent_board.py
stays identical to the master.
"""

import math

import bent_board as bb

# ---- Rexz's own mascot (added to the shared board's tables at import); the purple mask is the board's own
_mascot_mask = bb.mascot_mask


def _crown_mask(kind, x, y, s=1.0):
    """A crown over a 45: the record (grooves, the big centre hole) with a five-point crown standing on it."""
    if kind != "crown":
        return _mascot_mask(kind, x, y, s)
    from PIL import Image, ImageDraw
    m = Image.new("L", (bb.W * bb.K, bb.H * bb.K), 0)
    d = ImageDraw.Draw(m)
    extras, dots = [], []

    def T(px, py):
        return (x + px * s, y + py * s)

    def ell(cx, cy, rx, ry, fill=255):
        a_ = T(cx, cy)
        bb._ell(d, a_[0], a_[1], rx * s, ry * s, fill)

    ell(150, 118, 60, 60)                                 # the record: a 45
    for r in (53, 44, 35, 26):
        ell(150, 118, r, r, 0)
        ell(150, 118, r - 2, r - 2)
    ell(150, 118, 17, 17, 0)                              # the 45's big hole
    # the crown: a band and five points, balls on the tips
    base = 52
    pts = [T(106, base), T(106, base - 30), T(124, base - 14), T(138, base - 40), T(150, base - 16), T(162, base - 40),
           T(176, base - 14), T(194, base - 30), T(194, base)]
    d.polygon([(px * bb.K, py * bb.K) for px, py in pts], fill=255)
    for hx, hy in ((106, 82), (138, 70), (162, 70), (194, 82)):
        pass
    for tx, ty in ((106, base - 30), (138, base - 40), (162, base - 40), (194, base - 30), (150, base - 16)):
        p = T(tx, ty - 6)
        dots.append((p[0], p[1], 3.2 * s))
    extras.append(([T(106, base + 6), T(194, base + 6)], 3.4))      # the crown's band rule
    return m, extras, dots


bb.mascot_mask = _crown_mask

# ---- the two-column layout (registered into the shared board at import) --------------------------------------
COL_X = (40, 962)                 # left / right column of panels
ROW_Y = (44, 186, 328, 470)       # the four panels of a column, top to bottom


def _slot_box(row, col):
    return COL_X[row], ROW_Y[col], bb.SLOT_W, bb.SLOT_H


def _qlink_rects():
    return ["%d %d %d %d" % (x - 6, ROW_Y[0] - 6, bb.SLOT_W + 12, ROW_Y[3] + bb.SLOT_H - ROW_Y[0] + 12) for x in COL_X]


bb.slot_box = _slot_box
bb.qlink_rects = _qlink_rects
bb.SLOT_X = list(COL_X)


_control_layout = bb.control_layout


def _layout_48(ctl, row, col):
    """The CORE segments at 50 px tall (the shared board draws them 40 px, under the 48 px touch minimum)."""
    out = _control_layout(ctl, row, col)
    for wd in out:
        if wd["kind"] == "bseg":
            wd["y"] -= 3
            wd["h"] = 50
    return out


bb.control_layout = _layout_48


def qlink_columns(spec):
    """The two Q-Link banks as columns, top to bottom (parameter names)."""
    return [[c["param"] for c in spec["top"]], [c["param"] for c in spec["bottom"]]]


LPAD = bb.SLOT_W + 14
RPAD = -14


def lpad(k):
    return (COL_X[0] + LPAD, ROW_Y[k] + bb.SLOT_H + 14)


def rpad(k):
    return (COL_X[1] + RPAD, ROW_Y[k] - 14)


# ---- the parts -------------------------------------------------------------------------------------------------
MCU = (500, 100)         # the MCU: tempo, LFO clocks, lamps, the 4-digit display (JITTER on its timer cap)
CODEC = (720, 104)       # the audio codec (BITS on its low data lines)
DSP = (500, 214)         # the DSP chip: four modulators and the delay line
XTAL = (660, 214)        # the DSP's crystal (CLOCK POT)
SRAM = (720, 300)        # the delay-line SRAM (SKIP on an address line)
REG = (420, 334)         # the regulator
DRV = (560, 350)         # the display / lamp driver (RING patches its multiplex line into the audio)
TCAP = (446, 428)        # the MCU timer cap (JITTER): pulled
XTP = (620, 252)         # CLOCK POT's trimpot across the crystal
XLEAK = (364, 214)       # CROSS's coupling cap between two LFO lines


def parts(d, lyr):
    _ = lyr
    bb.dip(d, MCU[0], MCU[1], 14, 140, 48, ["MCU", "LFO"], print_size=14)
    bb.silk_text(d, (MCU[0] - 92, MCU[1] - 14), "U3", 14)
    bb.dip(d, DSP[0], DSP[1], 14, 120, 44, ["DSP56K", "MOD"], print_size=13)
    bb.silk_text(d, (DSP[0] - 82, DSP[1] - 14), "U1", 14)
    bb.dip(d, CODEC[0], CODEC[1], 8, 96, 40, ["CODEC", "A/D D/A"], print_size=12)
    bb.silk_text(d, (CODEC[0] + 56, CODEC[1] - 14), "U2", 14)
    bb.crystal(d, XTAL[0], XTAL[1], "24.576")
    bb.silk_text(d, (XTAL[0] - 30, XTAL[1] - 34), "Y1", 13)
    bb.dip(d, SRAM[0], SRAM[1], 8, 96, 40, ["SRAM"], print_size=13)
    bb.silk_text(d, (SRAM[0] + 56, SRAM[1] - 14), "U4", 14)
    bb.electrolytic(d, REG[0], REG[1], 20, "220u", col=(60, 30, 110))
    bb.silk_text(d, (REG[0] + 26, REG[1] - 18), "3V3", 12)
    bb.dip(d, DRV[0], DRV[1], 8, 80, 36, ["LED DRV"], print_size=12)
    bb.silk_text(d, (DRV[0] + 48, DRV[1] - 6), "U5", 13)
    bb.dip(d, TCAP[0], TCAP[1], 4, 44, 24, ["TMR"], print_size=11)
    bb.silk_text(d, (TCAP[0] - 76, TCAP[1] - 8), "TIMER", 12)
    bb.trimpot(d, XTP[0], XTP[1], 24, 30)
    bb.silk_text(d, (XTP[0] - 18, XTP[1] + 20), "CLK", 12)
    bb.ceramic(d, XLEAK[0], XLEAK[1], 8, "473")
    bb.silk_text(d, (XLEAK[0] - 14, XLEAK[1] + 18), "X-LFO", 12)
    bb.resistor(d, 380, 470, 520)
    bb.silk_text(d, (482, 512), "R9", 13)
    bb.ceramic(d, TCAP[0] + 50, TCAP[1], 8, "104")


def on_tape(d, lyr):
    _ = lyr
    # CORE: three taped jumpers on the clock lines (Stock, Overclk, Brownout)
    for x, label, col in ((640, "STK", (30, 60, 140)), (724, "OVR", (220, 110, 40)), (808, "BRN", (200, 60, 50))):
        bb.film_box(d, x, 540, 46, 24, label, col)
        bb.leads(d, (x - 12, 552), (x - 16, 564), 2)
        bb.leads(d, (x + 12, 552), (x + 16, 564), 2)


PRODUCT = "Rexz"
TABS = ["REX", "BENT"]
ACTIVE = 1
DEMO = {"Clock Pot": (0.3, "30 %"), "Bits": (0.0, "Off"), "Jitter": (0.25, "25 %"), "Cross": (0.2, "20 %"),
        "Ring": (0.35, "35 %"), "Skip": (0.0, "Off"), "Core": (0, ""), "Bend": (1, "")}

SPEC = dict(
    mask="purple",
    title="REXZ",
    rev="REV GC-90",
    mascot=("crown", 618, 364, 0.70),
    seed=90,
    top=[
        dict(kind="knob", param="Clock Pot", name="Clock Pot", pad_dx=LPAD, to=(XTP[0] - 16, XTP[1] + 6),
             path=bb.route_hv(lpad(0), (XTP[0] - 16, XTP[1] + 6))),
        dict(kind="knob", param="Bits", name="Bits", pad_dx=LPAD, to=(CODEC[0] - 40, CODEC[1] + 26),
             path=bb.route_hv(lpad(1), (CODEC[0] - 40, CODEC[1] + 26))),
        dict(kind="knob", param="Jitter", name="Jitter", pad_dx=LPAD, to=(TCAP[0] - 10, TCAP[1] + 22),
             path=bb.route_hv(lpad(2), (TCAP[0] - 10, TCAP[1] + 22))),
        dict(kind="knob", param="Cross", name="Cross", pad_dx=LPAD, to=(XLEAK[0] - 8, XLEAK[1] + 4),
             path=bb.route_hv(lpad(3), (XLEAK[0] - 8, XLEAK[1] + 4))),
    ],
    bottom=[
        dict(kind="knob", param="Ring", name="Ring", pad_dx=RPAD, to=(DRV[0] + 44, DRV[1] + 10),
             path=bb.route_hv(rpad(0), (DRV[0] + 44, DRV[1] + 10))),
        dict(kind="knob", param="Skip", name="Skip", pad_dx=RPAD, to=(SRAM[0] + 54, SRAM[1] + 10),
             path=bb.route_hv(rpad(1), (SRAM[0] + 54, SRAM[1] + 10))),
        dict(kind="seg", param="Core", name="Core", options=["Stock", "Overclk", "Brownout"]),
        dict(kind="toggle", param="Bend", name="BEND"),
    ],
    traces=[
        [(MCU[0] + 72, MCU[1]), (CODEC[0] - 50, CODEC[1])],                                  # MCU -> codec
        [(DSP[0] + 62, DSP[1] - 8), (600, DSP[1] - 8), (600, MCU[1] + 14), (MCU[0] + 72, MCU[1] + 14)],   # LFO clocks -> DSP
        [(XTAL[0] - 30, XTAL[1]), (DSP[0] + 62, DSP[1] + 8)],
        [(SRAM[0] - 50, SRAM[1]), (640, SRAM[1]), (640, XTP[1] + 20)],
        [(DRV[0] + 42, DRV[1]), (SRAM[0] - 50, SRAM[1] + 12)],
        [(MCU[0] - 72, MCU[1] + 8), (420, MCU[1] + 8), (420, DSP[1] - 8), (DSP[0] - 62, DSP[1] - 8)],
        [(TCAP[0] + 24, TCAP[1]), (DRV[0] - 42, TCAP[1]), (DRV[0] - 42, DRV[1] + 12)],
    ],
    parts=parts,
    tape=[(724, 544, 262, 46, 0.8, 90), (REG[0] + 10, REG[1] + 30, 84, 24, -4.0, 18)],
    on_tape=on_tape,
    wires=[
        ((CODEC[0] - 30, CODEC[1] + 22), (690, 160), (770, 160), (CODEC[0] + 26, CODEC[1] + 22), (226, 60, 60)),   # BITS: data lines lifted
        ((XLEAK[0] + 8, XLEAK[1] + 6), (380, 290), (480, 330), (DSP[0] - 30, DSP[1] + 10), (240, 200, 40)),       # CROSS: LFO into LFO
        ((DRV[0] + 30, DRV[1] - 16), (690, 260), (700, 230), (MCU[0] + 60, MCU[1] + 24), (236, 236, 236)),        # RING: display line to audio
    ],
    leads=[],
    glue=[(XTP[0], XTP[1] + 2, 30, 24), (XLEAK[0], XLEAK[1], 24, 20)],
    kapton=[(CODEC[0] + 30, CODEC[1] + 34, 56, 14, 6, 21)],
    notes=[
        (640, 40, "low bits lifted", 19, -2),
        (780, 196, "clock drops", 19, 3),
        (334, 256, "lfos leak", 19, 3),
        (330, 380, "sram line skips", 19, -3),
        (400, 486, "timer cap pulled", 19, -2),
        (800, 140, "display into audio", 19, 2),
        (616, 500, "clock jumpers", 19, -3, bb.PAINT_RED),
        (866, 566, "long live the king", 20, -5),
    ],
    arrows=[],
    skulls=[(1150, 120, 10)],
    stars=[(372, 52), (944, 440)],
    tag=(856, 330),
    legend=(360, 570),
)
