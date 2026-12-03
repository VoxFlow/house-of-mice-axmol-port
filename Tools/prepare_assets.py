"""prepare_assets.py v2: build the app's asset folder from the shipped HD 1.0.3 files.

Output: Port/HouseOfMice/Content/hom/ (git-ignored; regenerate any time; game files stay out of git).
- *.pvr.ccz atlases (CCZ! zlib + PVR v2, all OGL_RGBA_8888 in this build) -> PNG. cocos2d 1.0.0 treats PVR
  textures as premultiplied (CCTexture2D PVRHaveAlphaPremultiplied_ = YES), Axmol premultiplies PNGs on load,
  so the RGB is un-premultiplied here (exact for alpha 255 and 0, rounded in between; visual only).
- each atlas .plist is copied with metadata.textureFileName pointing at the PNG.
- maps (*-hd.tmx), their tile images and the 80 .lvl files are copied unchanged; the bitmap fonts (.fnt) are copied
  with their page names fixed (v3).
- v2: sounds: *.caf (16-bit PCM, Core Audio container) -> .wav with ffmpeg, losslessly; the two .mp3 music
  files are copied.
- v3: Xcode-crushed (CgBI) PNGs are decoded to standard PNG; -hd .fnt files name their -hd page.
- v4: HelveticaNeue-Bold.ttf extracted from a Mac's HelveticaNeue.ttc when present (Original/MacFonts/).
- v5: ending_credits-hd_from18.mp4, the Credits part of the ending video cut at exactly 18.0 s (see main()).
Usage: py -I Tools/prepare_assets.py [--src <path to HD_1.0.3>] [--out <asset folder>]
"""
import glob
import os
import plistlib
import re
import shutil
import struct
import sys
import subprocess
import zlib

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _opt(name, default):
    return os.path.abspath(sys.argv[sys.argv.index(name) + 1]) if name in sys.argv else default


# --src: your copy of the original HD 1.0.3 package (check it with ORIGINAL_MANIFEST.sha256);
# --out: the asset folder the app reads (default: Port/HouseOfMice/Content/hom, git-ignored)
SRC = _opt("--src", os.path.join(ROOT, "Original", "HD_1.0.3"))
OUT = _opt("--out", os.path.join(ROOT, "Port", "HouseOfMice", "Content", "hom"))


def pvr_ccz_to_png(src, dst):
    d = open(src, "rb").read()
    if d[:4] != b"CCZ!":
        sys.exit(f"{src}: not a CCZ file")
    raw = zlib.decompress(d[16:])
    (hsize, h, w, mips, flags, dsize, bpp, rm, gm, bm, am, tag, surfaces) = struct.unpack("<13I", raw[:52])
    if raw[44:48] != b"PVR!" or (flags & 0xFF) != 0x12 or bpp != 32:
        sys.exit(f"{src}: unsupported PVR (format {flags & 0xff:#x}, {bpp} bpp)")
    px = np.frombuffer(raw[hsize:hsize + w * h * 4], dtype=np.uint8).reshape(h, w, 4).astype(np.float32)
    a = px[:, :, 3:4]
    rgb = np.where(a > 0, np.minimum(255.0, np.round(px[:, :, :3] * 255.0 / np.maximum(a, 1.0))), 0.0)
    out = np.concatenate([rgb, a], axis=2).astype(np.uint8)
    Image.fromarray(out, "RGBA").save(dst, optimize=False)


def cgbi_to_png(src, dst):
    """v3: Xcode-crushed PNG (CgBI chunk; raw deflate IDAT without zlib header; BGRA, premultiplied) -> standard PNG."""
    d = open(src, "rb").read()
    pos, idat, w = 8, b"", 0
    while pos < len(d):
        (ln,) = struct.unpack(">I", d[pos:pos + 4])
        typ = d[pos + 4:pos + 8]
        body = d[pos + 8:pos + 8 + ln]
        if typ == b"IHDR":
            w, h, depth, ctype = struct.unpack(">IIBB", body[:10])
            if depth != 8 or ctype != 6:
                sys.exit(f"{src}: unsupported CgBI PNG (depth {depth}, colour type {ctype})")
        elif typ == b"IDAT":
            idat += body
        pos += 12 + ln
    raw = zlib.decompress(idat, -15)
    stride = w * 4
    out = np.zeros((h, stride), dtype=np.uint8)
    prev = np.zeros(stride, dtype=np.int32)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = np.frombuffer(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)], dtype=np.uint8).astype(np.int32)
        cur = np.zeros(stride, dtype=np.int32)
        for x in range(stride):  # PNG filters 0-4
            a = cur[x - 4] if x >= 4 else 0
            b = prev[x]
            c = prev[x - 4] if x >= 4 else 0
            if f == 0: p = 0
            elif f == 1: p = a
            elif f == 2: p = b
            elif f == 3: p = (a + b) >> 1
            else:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                p = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
            cur[x] = (line[x] + p) & 0xFF
        out[y] = cur
        prev = cur
    px = out.reshape(h, w, 4)[:, :, [2, 1, 0, 3]].astype(np.float32)
    al = px[:, :, 3:4]
    rgb = np.where(al > 0, np.minimum(255.0, np.round(px[:, :, :3] * 255.0 / np.maximum(al, 1.0))), 0.0)
    Image.fromarray(np.concatenate([rgb, al], axis=2).astype(np.uint8), "RGBA").save(dst, optimize=False)


def main():
    os.makedirs(OUT, exist_ok=True)
    n = 0
    for src in sorted(glob.glob(os.path.join(SRC, "*.pvr.ccz"))):
        base = os.path.basename(src)[: -len(".pvr.ccz")]
        png = base + ".png"
        pvr_ccz_to_png(src, os.path.join(OUT, png))
        plist = os.path.join(SRC, base + ".plist")
        if os.path.exists(plist):
            d = plistlib.load(open(plist, "rb"))
            d["metadata"]["textureFileName"] = png
            with open(os.path.join(OUT, base + ".plist"), "wb") as f:
                plistlib.dump(d, f, fmt=plistlib.FMT_XML)
        n += 1
    for src in sorted(glob.glob(os.path.join(SRC, "*.caf"))):
        dst = os.path.join(OUT, os.path.basename(src)[:-4] + ".wav")
        r = subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", src, "-c:a", "pcm_s16le", dst], capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f"{src}: ffmpeg failed: {r.stderr.strip()}")
        n += 1
    for pattern in ["*-hd.tmx", "tile_*-hd.jpg", "*.lvl", "*.fnt", "mice_font-hd.png", "*_ipad-hd.jpg", "*.mp3", "*.mp4", "uii_mouse_track.png", "Default-Portrait.png"]:
        for src in glob.glob(os.path.join(SRC, pattern)):
            dst = os.path.join(OUT, os.path.basename(src))
            if src.endswith(".png") and open(src, "rb").read(16)[12:16] == b"CgBI":
                cgbi_to_png(src, dst)
            else:
                shutil.copyfile(src, dst)
            n += 1
    # v5: the Credits button plays ending_credits-hd from 18.0 s (-[Layer_Extra menuCallBack_ShowCredits:] 0x22fbc,
    # initialPlaybackTime). Axmol's player can only seek after it has started, and its seek lands on the keyframe before
    # (16.08 s): a still curtain frame showed, then a jump (test-play 2026-11-30). A copy that starts exactly at 18.0 s
    # (decoded from the start, so frame-accurate; re-encoded at high quality) is played from 0 instead (Menus::movie).
    cred = os.path.join(OUT, "ending_credits-hd.mp4")
    if os.path.exists(cred):
        r = subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", cred, "-ss", "18", "-c:v", "libx264", "-crf", "14",
                            "-preset", "slow", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k",
                            os.path.join(OUT, "ending_credits-hd_from18.mp4")], capture_output=True, text=True)
        if r.returncode != 0:
            sys.exit(f"{cred}: ffmpeg cut failed: {r.stderr.strip()}")
        n += 1
    # cocos2d 1.0 adds the -hd suffix to a .fnt's page file (CCFileUtils fullPathFromRelativePath); Axmol does not,
    # so the -hd fonts name their -hd page directly
    for fnt in glob.glob(os.path.join(OUT, "*-hd.fnt")):
        t = open(fnt, encoding="utf-8").read()
        t = re.sub(r'(page id=\d+ file=")([^"]+?)(\.png")', lambda m: m.group(1) + (m.group(2) if m.group(2).endswith("-hd") else m.group(2) + "-hd") + m.group(3), t)
        open(fnt, "w", encoding="utf-8", newline="").write(t)
    # v4: the score labels' font (GCScoreWindow, menus_spec 2.4) is Apple's HelveticaNeue-Bold. It is not
    # redistributable, so it is not in the repo: copy /System/Library/Fonts/HelveticaNeue.ttc from a Mac to
    # Original/MacFonts/ and face 1 (HelveticaNeue-Bold) is extracted here; without it the app falls back to Arial bold.
    ttc = os.path.join(os.path.dirname(SRC), "MacFonts", "HelveticaNeue.ttc")
    if os.path.exists(ttc):
        from fontTools.ttLib import TTCollection  # py -m pip install fonttools
        face = TTCollection(ttc).fonts[1]
        if face["name"].getDebugName(6) != "HelveticaNeue-Bold":
            sys.exit(f"{ttc}: face 1 is {face['name'].getDebugName(6)}, expected HelveticaNeue-Bold")
        face.save(os.path.join(OUT, "HelveticaNeue-Bold.ttf"))
        n += 1
    else:
        print("note: Original/MacFonts/HelveticaNeue.ttc not found; score labels use the Arial bold fallback")
    print(f"{OUT}: {n} files")
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import prepare_icons  # the app icon from the original's iTunesArtwork (Port/HouseOfMice/icons)
    prepare_icons.SRC = os.path.join(SRC, "iTunesArtwork")
    prepare_icons.main()


if __name__ == "__main__":
    main()
