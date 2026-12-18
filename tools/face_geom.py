"""Rexz face geometry, shared by the print (face_paint.py), the 3D bake (render_pedal.py) and the skin (make_skin.py).
No dependencies.

Face units = pixels of the flat print at K = 1: 600 wide x 496 tall (a landscape box, 5.75 x 4.75 in), origin top left.
Positions were laid out from the reference photo (briefs/ModRex-ref/photo_front.jpg: a top strip with the volume knob,
three mode lamps, the 4-digit display and the tempo knob; a select box; four boxed sections MOD / TREM / PAN / FILTER;
two footswitches either side of the wordmark) and squared up, so the layout reads like the real panel; the drawing is ours.
Model space (Blender): inches, x to the right, y to the back (top of the pedal), z up, origin under the box's centre.
"""
FW, FH = 600, 496
PED_W = 5.75                          # inches across
PED_L = PED_W * FH / FW               # 4.75 deep
PED_H = 1.45                          # box height
UNIT = PED_W / FW                     # inches per face unit
CX = FW / 2.0

PANEL = (18, 18, 582, 486)            # the navy printed panel
RULE = (25, 25, 575, 480)             # the gold rule round it
STRIP = (30, 30, 570, 126)            # the top strip box

# cream domed knobs: (u, v, radius)
CREAM_KNOBS = {"Volume": (68, 68, 26), "Tempo": (521, 66, 28)}
# big black DIVISION knobs (white dot cap)
DIV_KNOBS = {"ModDiv": (116, 234, 23), "TremDiv": (256, 234, 23), "PanDiv": (358, 234, 23), "FiltDiv": (491, 234, 23)}
# small black knurled knobs (white line)
SMALL_KNOBS = {"ModDepth": (66, 304, 13.5), "ModFb": (166, 304, 13.5), "TremDepth": (256, 304, 13.5),
               "PanDepth": (358, 304, 13.5), "FiltDepth": (448, 304, 13.5), "FiltRes": (534, 304, 13.5)}
PRESET_KNOB = (424, 62, 20)           # decorative: black with a small white dot

# the 4-digit display: glass window, and one cell per digit (MOD, TREM, PAN, FILTER)
DISPLAY = (214, 30, 378, 88)
DIGIT_W, DIGIT_H = 34, 44
DIGITS = [(221 + i * 40, 37, DIGIT_W, DIGIT_H) for i in range(4)]
NOTE_STRIP = (214, 94, 378, 120)      # the cream strip of ten cells: OFF 0, notes 1-9

# lamps: name -> (u, v, colour name)
LED_R = 5.4
LEDS = {
    "mode_preset": (196, 44, "paleblue"), "mode_tempo": (196, 68, "yellow"), "mode_div": (196, 92, "green"),
    "shape_0": (304, 154, "yellow"), "shape_1": (330, 154, "yellow"), "shape_2": (356, 154, "yellow"), "shape_3": (382, 154, "yellow"),
    "type_0": (66, 356, "green"), "type_1": (101, 356, "yellow"), "type_2": (136, 356, "red"), "type_3": (171, 356, "white"),
    "mode_0": (448, 356, "green"), "mode_1": (491, 356, "yellow"), "mode_2": (534, 356, "red"),
    "pulse_0": (44, 190, "amber"), "pulse_1": (218, 190, "amber"), "pulse_2": (320, 190, "amber"), "pulse_3": (426, 190, "amber"),
    "lamp_tap": (124, 426, "blue"), "lamp_byp": (476, 426, "blue"),
}
PULSE_R = 3.7
LAMP_R = 6.4                          # the two footswitch lamps are a little bigger

# small round push buttons: name -> (u, v)
BTN_R = 8.6
BUTTONS = {"Select": (216, 154), "Lock": (562, 94),
           "Type": (116, 378), "ModRInv": (62, 378), "ModShape": (170, 378),
           "TremShape": (256, 372), "PanShape": (358, 372),
           "Mode": (491, 378), "FiltRInv": (438, 378), "FiltShape": (544, 378)}

# printed boxes: x0, y0, x1, y1
SECTIONS = {"MOD": (30, 174, 202, 404), "TREM": (208, 174, 304, 404), "PAN": (310, 174, 406, 404), "FILTER": (412, 174, 570, 404)}
BOX_SELECT = (196, 130, 400, 172)
# section header shape windows (the live shape glyph sits here)
SHAPE_WIN = {"Mod": (187, 190), "Trem": (292, 190), "Pan": (394, 190), "Filt": (556, 190)}
SHAPE_WIN_W, SHAPE_WIN_H = 20, 13

# footswitches (TAP left, BYPASS right)
FS = {"Tap": (66, 437), "Bypass": (534, 437)}
FS_ROT = {"Tap": -4.0, "Bypass": 9.0}
WORD_C = (300, 446)                   # the wordmark's centre
JACKS = ((0.20, True), (0.34, True), (0.50, False), (0.72, False), (0.86, True))


def model_xy(u, v):
    """Face units -> model x, y."""
    return (u - FW / 2.0) * UNIT, (FH / 2.0 - v) * UNIT
