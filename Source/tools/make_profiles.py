"""Write the shipped profiles. Desktop.ini and FPS.ini are the author's files
and are not generated."""
import pathlib
root = pathlib.Path(__file__).resolve().parent.parent / "profiles"

HELP = """# Left side: PSP control. Right side: button on the emulated pad.
# PSP: L R UP DOWN LEFT RIGHT TRIANGLE CIRCLE CROSS SQUARE START PS NOTE
# Pad: LB RB LT RT LS RS UP DOWN LEFT RIGHT A B X Y BACK START GUIDE TOUCHPAD
#      (Sony names work too: L1 R1 L2 R2 CROSS CIRCLE SQUARE TRIANGLE SHARE OPTIONS PS)
# Sticks: LS-UP LS-DOWN LS-LEFT LS-RIGHT RS-UP RS-DOWN RS-LEFT RS-RIGHT
# Combine with +, for example X+Y
# START+PS = what pressing START and PS together does (default: PS / Xbox button)
# BRIGHTNESS = what the brightness button does while the screen is off
#              (NONE = it switches the screen on)
# The PSP volume buttons press the stick buttons: LS=VOLUME-DOWN, RS=VOLUME-UP
# Profile: {what}
"""
END = """
PS=BACK
START=START
START+PS={guide}
{note}BRIGHTNESS={bright}

UP=UP
DOWN=DOWN
LEFT=LEFT
RIGHT=RIGHT

LS=VOLUME-DOWN
RS=VOLUME-UP

[SETTINGS]
SWAP-STICKS=0
SWAP-TRIGGERS=0
"""
NOTE = """# The brightness button sends input only while the lighting is off.
# Кнопка яркости передаёт нажатия, только когда подсветка выключена.
"""
FACE = "\nTRIANGLE=TRIANGLE\nCIRCLE=CIRCLE\nCROSS=CROSS\nSQUARE=SQUARE\n"
PADS = {
    "Default": ("bumpers act as triggers", "L=LT\nR=RT\n" + FACE),
    "Bumpers": ("bumpers act as L1 / R1", "L=LB\nR=RB\n" + FACE),
    "RightStick": ("action buttons move the right stick, L = Circle, R = Square",
                   "L=CIRCLE\nR=SQUARE\n\nTRIANGLE=RS-UP\nCROSS=RS-DOWN\nSQUARE=RS-LEFT\nCIRCLE=RS-RIGHT\n"),
}
for folder in ("dualsense", "ds4", "xbox360", "xboxone", "dinput", "ds3"):
    d = root / folder
    d.mkdir(parents=True, exist_ok=True)
    for name, (what, body) in PADS.items():
        (d / f"{name}.ini").write_text(HELP.format(what=what) + "[GAMEPAD]\n" + body +
                                       END.replace("{guide}", "XBOX" if folder.startswith("xbox") else "PS")
                                       .replace("{bright}", "TOUCHPAD" if folder in ("dualsense", "ds4")
                                                else "XBOX" if folder.startswith("xbox") else "PS")
                                       .replace("{note}", NOTE if folder in ("dualsense", "ds4") else ""),
                                       encoding="utf-8", newline="\r\n")

(root / "kbm").mkdir(parents=True, exist_ok=True)
(root / "kbm" / "Default.ini").write_text("""# Keyboard + mouse, default layout
# DPAD-MODE: SIMPLE (diagonals press two keys) or ADVANCED (own key per diagonal)
# LS-MODE: WASD ARROWS NUMPAD-ARROWS CUSTOM-BUTTONS MOUSE-LOOK MOUSE-WHEEL
[GAMEPAD]
DPAD-MODE=ADVANCED
UP=1
UP-RIGHT=2
RIGHT=3
DOWN-RIGHT=4
DOWN=5
DOWN-LEFT=6
LEFT=7
UP-LEFT=8

LS-MODE=WASD

L1-LB=MOUSE-RIGHT
R1-RB=MOUSE-LEFT

# action buttons move the mouse pointer
TRIANGLE-Y=MOUSE-MOVE-UP
CROSS-A=MOUSE-MOVE-DOWN
SQUARE-X=MOUSE-MOVE-LEFT
CIRCLE-B=MOUSE-MOVE-RIGHT

PS=ESCAPE
START=ENTER

VOLUME-UP=VOLUME-UP
VOLUME-DOWN=VOLUME-DOWN

# START and PS together (NONE = nothing)
START+PS=NONE

# brightness button while the screen is off (NONE = switch the screen on)
BRIGHTNESS=MOUSE-MIDDLE

[MOUSE]
SensitivityX=100
SensitivityY=100
""", newline="\r\n")
