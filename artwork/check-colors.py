#!/usr/bin/env python3
"""Check Spacedock Light in place with Python 3.11+ and no desktop session."""

import re
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WHITE = "#ffffff"
BLACK = "#000000"


def rgb(color):
    if not re.fullmatch(r"#[0-9a-fA-F]{6}", color):
        raise ValueError(f"expected #rrggbb, got {color!r}")
    return bytes.fromhex(color[1:])


def over(ink, paper, alpha):
    """Composite in sRGB before computing relative luminance."""
    if not 0 <= alpha <= 1:
        raise ValueError(f"invalid alpha {alpha}")
    channels = zip(rgb(ink), rgb(paper))
    return "#" + bytes(int(a * alpha + b * (1 - alpha) + 0.5) for a, b in channels).hex()


def luminance(color):
    def linear(channel):
        v = channel / 255
        return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4

    r, g, b = map(linear, rgb(color))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    low, high = sorted((luminance(a), luminance(b)))
    return (high + 0.05) / (low + 0.05)


def check(label, ink, paper, minimum=4.5):
    ratio = contrast(ink, paper)
    if ratio < minimum:
        raise ValueError(f"{label} ({ink} on {paper}) measures {ratio:.3f}:1, needs {minimum}:1")
    return ratio


def palette(c):
    if c["mode"] != "light" or luminance(c["foreground"]) >= luminance(c["background"]):
        raise ValueError("expected light mode with dark text")
    bg, fg = c["background"], c["foreground"]
    # Omarchy 4.6.1 resolves these two aliases when the theme omits them.
    selected = c.get("selection_foreground", c["bright_foreground"])
    selection = c.get("selection_background", c["selection"])
    body = check("Body", fg, bg, 12)
    highlight = check("Terminal selection", selected, selection, 7)
    check("Editor selection", fg, c["selection"], 7)
    inverse = check("Qt and Fcitx selection", bg, c["accent"], 7)
    print(f"Body {body:.2f}:1   Terminal selection {highlight:.2f}:1   Qt and Fcitx {inverse:.2f}:1")

    # Slot 0 is the paper itself. Foot, Kitty, Ghostty and Alacritty
    # use the following inks for slots 1–15, including muted in slot 8.
    normal = ["red", "green", "yellow", "blue", "magenta", "cyan"]
    bright = ["bright_" + key for key in normal]
    ansi = normal + ["foreground", "muted"] + bright + ["bright_foreground"]
    syntax = ansi + ["orange", "brown", "dark_foreground", "light_foreground", "accent"]
    weakest = min(ansi, key=lambda key: contrast(c[key], bg))
    print(f"Muted {contrast(c['muted'], bg):.2f}:1   Lowest ANSI ink {contrast(c[weakest], bg):.2f}:1 ({weakest})")
    surfaces = ("background", "dark_background", "darker_background", "lighter_background", "selection", "white")
    for surface in surfaces:
        paper = WHITE if surface == "white" else c[surface]
        lowest = min(check(f"{key} on {surface}", c[key], paper) for key in syntax)
        print(f"  Syntax on {surface:<20} {lowest:5.2f}:1 minimum")

    splash = c.get("splash_background", bg)
    text = check("Splash text", c.get("splash_foreground", fg), splash, 12)
    accent = check("Splash accent", c.get("splash_accent", c["accent"]), splash)
    error = check("Splash error", c.get("splash_error", c["red"]), splash)
    print(f"Splash text {text:.2f}:1   Accent {accent:.2f}:1   Error {error:.2f}:1")


def shell(c, s):
    # Black gives the darkest possible surface behind these dark inks.
    cards = {}
    roles = {
        "bar": ["active"],
        "popups": [],
        "tooltip": [],
        "notifications": ["countdown"],
        "launcher": [],
        "menu": [],
        "lock": ["placeholder", "text-error"],
        "polkit": ["accent", "text-error"],
    }
    for name, secondary in roles.items():
        row = s[name]
        under = over(row["scrim"], BLACK, row["scrim-alpha"]) if "scrim" in row else BLACK
        card = cards[name] = over(row["background"], under, row["background-alpha"])
        ratio = check(f"{name} text", row["text"], card, 12)
        print(f"  {name:<16} {ratio:5.2f}:1")
        for key in secondary:
            check(f"{name} {key}", row[key], card)
        if name in ("launcher", "menu"):
            fill = over(row["selected-background"], card, row["selected-background-alpha"])
            check(f"{name} selection", row["selected-text"], fill, 7)
            border = over(row["selected-border"], fill, row["selected-border-alpha"])
            check(f"{name} selected border", border, fill, 3)

    lock, auth = s["lock"], s["polkit"]
    fill = over(lock["selection"], cards["lock"], lock["selection-alpha"])
    check("Lock selection", lock["text"], fill, 7)
    # PolkitAgent.qml uses a 45% selection fill and a 60% program label.
    check("Polkit selection", auth["text"], over(auth["accent"], cards["polkit"], 0.45), 7)
    check("Polkit program", over(auth["text"], cards["polkit"], 0.60), cards["polkit"])
    check("Picker label on outline", s["image-picker"]["text"], over(c["background"], BLACK, 0.7))

    controls = s["controls"]
    for state in ("hover-cursor", "focus", "selected", "selection"):
        fill = over(controls[state + "-color"], cards["popups"], controls[state + "-fill-alpha"])
        check(state + " text", s["popups"]["text"], fill, 7)
        if state == "selected":
            check("Selected button", controls["selected-color"], fill)
        if state in ("hover-cursor", "focus"):
            border = over(controls[state + "-border"], fill, controls[state + "-border-alpha"])
            check(state + " border", border, fill, 3)

    gradient = c["hyprland_active_border"]
    if gradient != s["hyprland"]["active-border"]:
        raise ValueError("shell and Hyprland focus gradients differ")
    stops = re.fullmatch(r"rgba\(([0-9a-fA-F]{6})ff\) rgba\(([0-9a-fA-F]{6})ff\) -?\d+deg", gradient)
    if not stops:
        raise ValueError(f"invalid focus gradient {gradient!r}")
    for stop in stops.groups():
        check("Focus gradient", "#" + stop, c["background"], 3)


def main():
    colors = tomllib.loads((ROOT / "colors.toml").read_text(encoding="utf-8"))
    surfaces = tomllib.loads((ROOT / "shell.toml").read_text(encoding="utf-8"))
    rgb((ROOT / "keyboard.rgb").read_text(encoding="utf-8").strip())
    palette(colors)
    print("Shell text over a black backdrop")
    shell(colors, surfaces)
    print("Spacedock Light contrast checks passed.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, KeyError, TypeError, ValueError) as error:
        sys.exit(f"Palette check failed: {error}")
