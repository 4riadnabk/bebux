#!/usr/bin/env python3
"""Export every Bebux screen from the firmware itself, as editable SVG (and a PNG to compare).

    python3 design/export.py              # builds the simulator in Spanish and English, then exports
    python3 design/export.py --no-build   # uses the simulators already built

The simulator runs app/tests/screens.txt (the same walk through the screens as the screenshots) and, at each
"shot", also writes "svg": the screen as the firmware draws it, with rectangles, circles, lines and text in
Barlow Semi Condensed. The result goes to design/screens/es and design/screens/en:

    NN-name.svg        one screen, 240 x 240 (the FM-1's screen), ready for Figma, Illustrator or Inkscape
    png/NN-name.png    the simulator's screenshot of the same screen
    all.svg            every screen on one sheet, each in a group named after it
"""
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(ROOT, "app")
OUT = os.path.join(ROOT, "design", "screens")
EN_HOST = os.path.join(ROOT, "app", "build", "host-en", "bebux_host")


def build(app_dir):
    subprocess.run([sys.executable, os.path.join(ROOT, "base", "tools", "build.py"), app_dir, "--host"],
                   check=True, stdout=subprocess.DEVNULL)
    return os.path.join(app_dir, "build", "host", "bebux_host")


def build_en(tmp):
    """The English build: the same app with BEBUX_EN defined, in a copy (the Spanish build stays as it is)."""
    copy = os.path.join(tmp, "app")
    shutil.copytree(APP, copy, ignore=shutil.ignore_patterns("build"), symlinks=True)
    src = os.path.join(copy, "app.c")
    with open(src) as f:
        code = f.read()
    with open(src, "w") as f:
        f.write("#define BEBUX_EN\n" + code)
    host = build(copy)
    os.makedirs(os.path.dirname(EN_HOST), exist_ok=True)
    shutil.copy2(host, EN_HOST)
    return EN_HOST


def png(src, dst):
    """The simulator writes its PNGs uncompressed: compressed here when Pillow is there (about 30 times smaller)."""
    try:
        from PIL import Image
    except ImportError:
        shutil.copy2(src, dst)
        return
    Image.open(src).convert("RGB").save(dst)


def export(host, lang, tmp):
    with open(os.path.join(APP, "tests", "screens.txt")) as f:
        script = re.sub(r"^shot (\S+)\.png$", r"shot \1.png\nsvg \1.svg", f.read(), flags=re.M)
    run = os.path.join(tmp, "run-" + lang)
    os.makedirs(run)
    with open(os.path.join(run, "script.txt"), "w") as f:
        f.write(script)
    subprocess.run([host, os.path.join(run, "script.txt"), run], check=True, stdout=subprocess.DEVNULL)

    dest = os.path.join(OUT, lang)
    shutil.rmtree(dest, ignore_errors=True)
    os.makedirs(os.path.join(dest, "png"))
    svgs = sorted(glob.glob(os.path.join(run, "[0-9]*.svg")))
    board = []
    for i, path in enumerate(svgs):
        name = os.path.basename(path)[:-4]
        shutil.copy2(path, os.path.join(dest, name + ".svg"))
        png(path[:-4] + ".png", os.path.join(dest, "png", name + ".png"))
        with open(path) as f:
            inner = f.read().split("\n", 1)[1].rsplit("</svg>", 1)[0]
        board.append('<g id="%s" transform="translate(%d %d)">\n%s</g>' % (name, i % 6 * 280, i // 6 * 280, inner))
    rows = (len(svgs) + 5) // 6
    w, h = 6 * 280 - 40, rows * 280 - 40
    with open(os.path.join(dest, "all.svg"), "w") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">\n%s\n</svg>\n'
                % (w, h, w, h, "\n".join(board)))
    print("design/screens/%s: %d screens" % (lang, len(svgs)))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--no-build", action="store_true", help="use the simulators already built")
    args = ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        es = os.path.join(APP, "build", "host", "bebux_host") if args.no_build else build(APP)
        en = EN_HOST if args.no_build else build_en(tmp)
        for host in (es, en):
            if not os.path.exists(host):
                sys.exit("export: %s is missing: run without --no-build" % host)
        export(es, "es", tmp)
        export(en, "en", tmp)


if __name__ == "__main__":
    main()
