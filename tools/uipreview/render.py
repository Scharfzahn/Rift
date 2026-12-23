#!/usr/bin/env python3
"""Replays the drawing calls printed by uipreview into PNG files (240x135, shown 3x)."""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont

W, H, S = 240, 135, 3

def rgb(c):
    r = (c >> 8) & 0xF8; g = (c >> 3) & 0xFC; b = (c << 3) & 0xF8
    return (r | r >> 5, g | g >> 6, b | b >> 5)

FONT_PATHS = ["/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
              "/usr/share/fonts/dejavu/DejaVuSansMono.ttf"]
def font(px):
    for p in FONT_PATHS:
        if os.path.exists(p):
            return ImageFont.truetype(p, px)
    return ImageFont.load_default()

class Canvas:
    def __init__(s):
        s.img = Image.new("RGB", (W, H), (0, 0, 0)); s.px = s.img.load()
    def pset(s, x, y, c):
        x = int(round(x)); y = int(round(y))
        if 0 <= x < W and 0 <= y < H: s.px[x, y] = rgb(c)
    def rect(s, x, y, w, h, c, fill):
        for yy in range(int(y), int(y + h)):
            for xx in range(int(x), int(x + w)):
                if fill or yy in (int(y), int(y + h) - 1) or xx in (int(x), int(x + w) - 1):
                    s.pset(xx, yy, c)
    def rrect(s, x, y, w, h, r, c, fill):
        r = max(0, min(r, w // 2, h // 2))
        for yy in range(int(y), int(y + h)):
            for xx in range(int(x), int(x + w)):
                dx = max(int(x) + r - xx, 0, xx - (int(x) + w - 1 - r)); dy = max(int(y) + r - yy, 0, yy - (int(y) + h - 1 - r))
                inside = dx * dx + dy * dy <= r * r + r * 0.5
                if not inside: continue
                if fill: s.pset(xx, yy, c); continue
                # outline: pixel is inside but a neighbour is outside
                edge = False
                for ox, oy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = xx + ox, yy + oy
                    ndx = max(int(x) + r - nx, 0, nx - (int(x) + w - 1 - r)); ndy = max(int(y) + r - ny, 0, ny - (int(y) + h - 1 - r))
                    if not (int(x) <= nx < int(x) + w and int(y) <= ny < int(y) + h) or ndx * ndx + ndy * ndy > r * r + r * 0.5:
                        edge = True; break
                if edge: s.pset(xx, yy, c)
    def line(s, x0, y0, x1, y1, c, w=1):
        n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        for i in range(n + 1):
            t = i / n; x = x0 + (x1 - x0) * t; y = y0 + (y1 - y0) * t
            if w <= 1: s.pset(x, y, c)
            else:
                hw = w / 2
                for yy in range(int(y - hw - 1), int(y + hw + 2)):
                    for xx in range(int(x - hw - 1), int(x + hw + 2)):
                        if (xx - x) ** 2 + (yy - y) ** 2 <= hw * hw: s.pset(xx, yy, c)
    def circle(s, x, y, r, c, fill):
        for yy in range(y - r, y + r + 1):
            for xx in range(x - r, x + r + 1):
                d = (xx - x) ** 2 + (yy - y) ** 2
                if (fill and d <= r * r + r) or (not fill and (r - 0.5) ** 2 <= d <= (r + 0.5) ** 2 + 0.5):
                    s.pset(xx, yy, c)
    def arc(s, x, y, r, ir, a0, a1, c):
        # TFT_eSPI: 0 deg = 6 o'clock, clockwise (90 = 9 o'clock, 180 = 12, 270 = 3)
        if a1 < a0: a1 += 360
        for yy in range(y - r, y + r + 1):
            for xx in range(x - r, x + r + 1):
                d2 = (xx - x) ** 2 + (yy - y) ** 2
                if not (ir * ir <= d2 <= r * r + r): continue
                ang = math.degrees(math.atan2(-(xx - x), (yy - y))) % 360   # screen: x right, y down
                # angle measured from 6 o'clock towards 9 o'clock (clockwise on screen)
                if a0 <= ang <= a1 or (a0 <= ang + 360 <= a1) or (a1 - a0 >= 360):
                    s.pset(xx, yy, c)
    def triangle(s, x0, y0, x1, y1, x2, y2, c):
        ImageDraw.Draw(s.img).polygon([(x0, y0), (x1, y1), (x2, y2)], fill=rgb(c))
    def text(s, mode, x, y, size, datum, fg, bg, txt):
        cw, ch = 6 * size, 8 * size
        w = cw * len(txt)
        if mode == "centre": x0 = x - w // 2; y0 = y
        elif mode == "right": x0 = x - w; y0 = y
        else:
            x0, y0 = x, y
            if datum == 1: x0 = x - w // 2   # TC_DATUM
        # background cell like TFT_eSPI (only when bg differs from black)
        f = font(int(ch * 1.05))
        d = ImageDraw.Draw(s.img)
        for i, chn in enumerate(txt):
            d.rectangle([x0 + i * cw, y0, x0 + (i + 1) * cw - 1, y0 + ch - 1], fill=rgb(bg))
            d.text((x0 + i * cw, y0 - ch * 0.12), chn, font=f, fill=rgb(fg))

def render(ops):
    cv = Canvas()
    for line in ops:
        op, _, rest = line.partition(" ")
        if op == "text":
            p = rest.split(" ", 7); mode = p[0]
            x, y, size, datum, fg, bg = map(int, p[1:7]); cv.text(mode, x, y, size, datum, fg, bg, p[7] if len(p) > 7 else "")
            continue
        if op == "pushImage":
            x, y, w, h, data = rest.split()
            x, y, w, h = int(x), int(y), int(w), int(h)
            for k in range(w * h): cv.pset(x + k % w, y + k // w, int(data[4 * k:4 * k + 4], 16))
            continue
        a = [float(v) for v in rest.split()]
        i = lambda k: int(round(a[k]))
        if op == "fillScreen": cv.rect(0, 0, W, H, i(0), True)
        elif op == "fillRect": cv.rect(i(0), i(1), i(2), i(3), i(4), True)
        elif op == "drawRect": cv.rect(i(0), i(1), i(2), i(3), i(4), False)
        elif op == "drawRoundRect": cv.rrect(i(0), i(1), i(2), i(3), i(4), i(5), False)
        elif op == "fillRoundRect": cv.rrect(i(0), i(1), i(2), i(3), i(4), i(5), True)
        elif op == "drawFastHLine": cv.line(i(0), i(1), i(0) + i(2) - 1, i(1), i(3))
        elif op == "drawFastVLine": cv.line(i(0), i(1), i(0), i(1) + i(2) - 1, i(3))
        elif op == "drawPixel": cv.pset(i(0), i(1), i(2))
        elif op == "drawLine": cv.line(a[0], a[1], a[2], a[3], i(4))
        elif op == "drawWideLine": cv.line(a[0], a[1], a[2], a[3], i(5), a[4])
        elif op == "drawCircle": cv.circle(i(0), i(1), i(2), i(3), False)
        elif op == "fillCircle": cv.circle(i(0), i(1), i(2), i(3), True)
        elif op == "drawArc": cv.arc(i(0), i(1), i(2), i(3), i(4), i(5), i(6))
        elif op == "fillTriangle": cv.triangle(i(0), i(1), i(2), i(3), i(4), i(5), i(6))
    return cv.img

def main(src, outdir):
    os.makedirs(outdir, exist_ok=True)
    scenes, name, ops = {}, None, []
    for line in open(src, encoding="utf-8", errors="replace").read().splitlines():
        if line.startswith("SCENE "):
            name = line[6:]; scenes[name] = []
        elif name: scenes[name].append(line)
    for n, ops in scenes.items():
        render(ops).resize((W * S, H * S), Image.NEAREST).save(f"{outdir}/{n}.png")
    names = list(scenes)
    def sheet(prefix, out, cols=3):
        sel = [n for n in names if n.startswith(prefix)]
        if not sel: return
        rows = (len(sel) + cols - 1) // cols
        sh = Image.new("RGB", (cols * (W * 2 + 6), rows * (H * 2 + 6)), (40, 40, 40))
        for k, n in enumerate(sel):
            im = Image.open(f"{outdir}/{n}.png").resize((W * 2, H * 2), Image.NEAREST)
            sh.paste(im, ((k % cols) * (W * 2 + 6), (k // cols) * (H * 2 + 6)))
        sh.save(f"{outdir}/{out}")
    sheet("main_", "sheet_main.png"); sheet("sub_", "sheet_sub.png"); sheet("dlg_", "sheet_dialogs.png"); sheet("status_", "sheet_status.png"); sheet("remote_", "sheet_remote.png", 2); sheet("casino_", "sheet_casino.png", 2)
    print(len(scenes), "scenes ->", outdir)

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
