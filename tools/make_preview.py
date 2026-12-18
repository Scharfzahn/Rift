#!/usr/bin/env python3
"""Turns the PPM frames from portal_preview into an animated GIF and a contact sheet."""
import glob, sys
from PIL import Image

src, out_gif, out_sheet = sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None
fps = int(sys.argv[4]) if len(sys.argv) > 4 else 25
frames = [Image.open(p).convert("RGB") for p in sorted(glob.glob(f"{src}/frame_*.ppm"))]
scale = 3
big = [f.resize((f.width * scale, f.height * scale), Image.NEAREST) for f in frames]
big[0].save(out_gif, save_all=True, append_images=big[1:], duration=1000 // fps, loop=0, optimize=True)
if out_sheet:
    picks = [int(len(frames) * x) for x in (0.02, 0.10, 0.18, 0.30, 0.45, 0.60, 0.80, 0.88, 0.95)]
    w, h = frames[0].size
    sheet = Image.new("RGB", (w * 3 * 2 + 8, (h * 2 + 4) * 3), (30, 30, 30))
    for i, k in enumerate(picks):
        im = frames[min(k, len(frames) - 1)].resize((w * 2, h * 2), Image.NEAREST)
        sheet.paste(im, ((i % 3) * (w * 2 + 4), (i // 3) * (h * 2 + 4)))
    sheet.save(out_sheet)
