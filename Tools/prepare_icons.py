"""prepare_icons.py v1: the app icon from the original's largest icon, iTunesArtwork (512x512, Original/HD_1.0.3).

Writes Port/HouseOfMice/icons/ (git-ignored: game files stay out of git):
- android/mipmap-<density>/ic_launcher.png (48..192 px), used by proj.android/app/build.gradle when present
- win32/game.ico (16..256 px), used by proj.win32/game.rc when present (CMakeLists sets HOM_ICON)
Without them the builds keep Axmol's template icon. Usage: py -I Tools/prepare_icons.py [--src <HD_1.0.3>]
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Original", "HD_1.0.3", "iTunesArtwork")
if "--src" in sys.argv:  # the HD_1.0.3 folder of your copy of the original
    SRC = os.path.join(os.path.abspath(sys.argv[sys.argv.index("--src") + 1]), "iTunesArtwork")
OUT = os.path.join(ROOT, "Port", "HouseOfMice", "icons")
ANDROID = {"mdpi": 48, "hdpi": 72, "xhdpi": 96, "xxhdpi": 144, "xxxhdpi": 192}


def main():
    img = Image.open(SRC).convert("RGBA")
    assert img.size == (512, 512), img.size
    for dens, px in ANDROID.items():
        d = os.path.join(OUT, "android", f"mipmap-{dens}")
        os.makedirs(d, exist_ok=True)
        img.resize((px, px), Image.LANCZOS).save(os.path.join(d, "ic_launcher.png"))
    os.makedirs(os.path.join(OUT, "win32"), exist_ok=True)
    img.save(os.path.join(OUT, "win32", "game.ico"), sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
    print(f"icons from {SRC} -> {os.path.relpath(OUT, ROOT)}")


if __name__ == "__main__":
    main()
