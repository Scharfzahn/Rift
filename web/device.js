// Draws Rift's on-device screens pixel by pixel on a canvas. A port of overlay/src/modules/rift/rift_theme.cpp
// and rift_icons.cpp for the 240x135 display of the M5StickS3, with the same bitmap fonts.
import { BODY, SMALL, TINY, TITLE } from "./fonts.js";

export const W = 240, H = 135;
const M = 5, BAR = 30;

for (const font of [SMALL, BODY, TITLE, TINY]) {
  font.data = Uint8Array.from(atob(font.bits), (c) => c.charCodeAt(0));
  font.up = Math.max(...font.glyphs.map((g) => -g[5]));
  font.height = font.up + Math.max(...font.glyphs.map((g) => g[2] + g[5]));
}

export const MENU = [
  ["Play", "Snake, Dice, Casino and Flashlight", ["Snake", "Dice", "Casino", "Flashlight", "Main Menu"]],
  ["Remote", "Universal remotes and IR tools", ["Universal Remotes", "TV-B-Gone", "Custom IR", "IR Read"]],
  ["WiFi", "WiFi tools", ["Connect to Wifi", "Start WiFi AP", "Wifi Atks", "Evil Portal", "NetCut", "Sniffer"]],
  ["BLE", "Bluetooth tools", ["Media Cmds", "BLE Scan", "iBeacon", "Bad BLE", "BLE Keyboard", "BLE Spam"]],
  ["Keys", "USB and Bluetooth keyboard", ["BadUSB", "USB Keyboard", "Bad BLE", "BLE Keyboard", "USB Clicker", "USB U2F", "Back"]],
  ["Files", "Files and web upload", ["WebUI"]],
  ["Scripts", "Run JavaScript files", null],
  ["Clock", "Clock and timer", ["Timer"]],
  ["Tools", "QR codes, mic and more", ["QRCodes", "Microphone", "iButton"]],
  ["Modules", "Add-on hardware", ["RF", "NRF24", "LoRa", "FM", "Ethernet", "GPS", "RFID", "Wire Tools", "Back"]],
  ["Setup", "Settings and info", ["Display & UI", "Colors", "LED Config", "Power", "Info"]],
].map(([name, about, items]) => ({ name, about, items }));

// The display: one RGBA value per pixel, drawn into a small canvas and then enlarged.
const frame = new ImageData(W, H);
export const pixels = frame.data;
const panel = document.createElement("canvas");
[panel.width, panel.height] = [W, H];
const panelContext = panel.getContext("2d");

export function put(x, y, c, alpha = 1) {
  if (x < 0 || y < 0 || x >= W || y >= H) return;
  const i = (y * W + x) * 4;
  for (let k = 0; k < 3; k++) pixels[i + k] += (c[k] - pixels[i + k]) * alpha;
}
export function fill(x, y, w, h, c) {
  for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) put(i, j, c);
}
export function dot(x, y, r, c) {
  for (let j = -r; j <= r; j++) for (let i = -r; i <= r; i++) if (i * i + j * j <= r * r + r) put(x + i, y + j, c);
}
function circle(x, y, r, c) {
  for (let j = -r; j <= r; j++) {
    for (let i = -r; i <= r; i++) if (Math.round(Math.hypot(i, j)) === r) put(x + i, y + j, c);
  }
}
// Degrees like the display library: 0 = 6 o'clock, clockwise.
function arc(x, y, r, ir, from, span, c) {
  for (let j = -r; j <= r; j++) {
    for (let i = -r; i <= r; i++) {
      const d = i * i + j * j;
      if (d < ir * ir || d > r * r + r) continue;
      const a = (Math.atan2(-i, j) * 180) / Math.PI;
      if ((((a - from) % 360) + 360) % 360 <= span) put(x + i, y + j, c);
    }
  }
}
export function line(x0, y0, x1, y1, w, c) {
  const dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy || 1, r = w / 2;
  for (let y = Math.floor(Math.min(y0, y1) - r); y <= Math.max(y0, y1) + r + 1; y++) {
    for (let x = Math.floor(Math.min(x0, x1) - r); x <= Math.max(x0, x1) + r + 1; x++) {
      const t = Math.min(Math.max(((x - x0) * dx + (y - y0) * dy) / len, 0), 1);
      const cover = r + 0.5 - Math.hypot(x - x0 - t * dx, y - y0 - t * dy);
      if (cover > 0) put(x, y, c, Math.min(cover, 1));
    }
  }
}
export function box(x, y, w, h, r, c) {
  const inside = (i, j) => {
    if (i < 0 || j < 0 || i >= w || j >= h) return false;
    const dx = Math.max(r - i, 0, i - (w - 1 - r)), dy = Math.max(r - j, 0, j - (h - 1 - r));
    return dx * dx + dy * dy <= r * r + r * 0.5;
  };
  for (let j = 0; j < h; j++) {
    for (let i = 0; i < w; i++) {
      if (inside(i, j) && !(inside(i - 1, j) && inside(i + 1, j) && inside(i, j - 1) && inside(i, j + 1))) put(x + i, y + j, c);
    }
  }
}
const glyph = (font, s, i) => font.glyphs[s.charCodeAt(i) - 32] ?? font.glyphs[0];
function measure(s, font) {
  let w = 0;
  for (let i = 0; i < s.length; i++) w += glyph(font, s, i)[3];
  return w;
}
// y is the top of the line
export function text(s, x, y, font, c, align = 0, size = 1) {
  x -= Math.floor(measure(s, font) * size * align);
  for (let i = 0; i < s.length; i++) {
    const [offset, w, h, advance, gx, gy] = glyph(font, s, i);
    for (let k = 0; k < w * h; k++) {
      if (font.data[offset + (k >> 3)] & (0x80 >> (k & 7))) fill(x + (gx + (k % w)) * size, y + (font.up + gy + Math.floor(k / w)) * size, size, size, c);
    }
    x += advance * size;
  }
}
export const CENTER = 0.5, RIGHT = 1;

function icon(name, cx, cy, r, pri, sec) {
  const s = r / 24, lw = Math.max(2, s * 2.3), th = Math.round(lw), P = (v) => Math.round(v * s);
  const l = (c, ...p) => {
    for (let i = 0; i + 3 < p.length; i += 2) line(cx + P(p[i]), cy + P(p[i + 1]), cx + P(p[i + 2]), cy + P(p[i + 3]), lw, c);
  };
  const a = (c, x, y, r, from, to) => arc(cx + P(x), cy + P(y), P(r), Math.max(P(r) - th + 1, 0), from, to - from, c);
  const d = (c, x, y, r) => dot(cx + P(x), cy + P(y), Math.max(P(r), 1), c);
  const b = (c, x, y, w, h, r) => {
    box(cx + P(x), cy + P(y), P(w), P(h), P(r), c);
    box(cx + P(x) + 1, cy + P(y) + 1, P(w) - 2, P(h) - 2, Math.max(P(r) - 1, 0), c);
  };
  ({
    Play() {
      b(pri, -20, -9, 40, 21, 8);
      l(pri, -12, 1, -4, 1);
      l(pri, -8, -3, -8, 5);
      d(sec, 8, -2, 2.2);
      d(sec, 14, 3, 2.2);
    },
    Remote() {
      b(pri, -8, -20, 16, 40, 5);
      d(sec, 0, -12, 3);
      for (const y of [-2, 6, 13]) d(pri, 0, y, 2);
      a(sec, 0, -12, 15, 235, 305);
      a(sec, 0, -12, 22, 235, 305);
    },
    WiFi() {
      for (const r of [22, 15, 8]) a(pri, 0, 10, r, 140, 220);
      d(sec, 0, 11, 2.6);
    },
    BLE() {
      l(pri, -9, -9, 9, 9, 0, 18, 0, -18, 9, -9, -9, 9);
      d(sec, -17, 0, 1.8);
      d(sec, 17, 0, 1.8);
    },
    Keys() {
      b(pri, -20, -10, 40, 22, 3);
      for (let i = 0; i < 5; i++) d(sec, -12 + i * 6, -4, 1.4);
      for (let i = 0; i < 4; i++) d(sec, -9 + i * 6, 2, 1.4);
      l(pri, -9, 8, 9, 8);
    },
    Files() {
      l(pri, -18, -12, -6, -12, -3, -8);
      b(pri, -18, -8, 36, 25, 3);
      l(sec, -11, 1, 11, 1);
    },
    Scripts() {
      l(pri, -7, -10, -17, 0, -7, 10);
      l(pri, 7, -10, 17, 0, 7, 10);
      l(sec, 3, -15, -3, 15);
    },
    Clock() {
      a(pri, 0, 0, 18, 0, 360);
      l(pri, 0, 0, 0, -11);
      l(sec, 0, 0, 8, 5);
      d(sec, 0, 0, 2.2);
    },
    Tools() {
      b(pri, -16, -16, 13, 13, 2);
      b(pri, 3, -16, 13, 13, 2);
      b(pri, -16, 3, 13, 13, 2);
      fill(cx + P(3), cy + P(3), P(13), P(13), sec);
    },
    Modules() {
      b(pri, -15, -15, 20, 20, 3);
      b(sec, -5, -5, 20, 20, 3);
    },
    Setup() {
      a(pri, 0, 0, 9, 0, 360);
      for (let k = 0; k < 8; k++) {
        const x = Math.cos((k * Math.PI) / 4), y = Math.sin((k * Math.PI) / 4);
        l(pri, x * 13, y * 13, x * 19, y * 19);
      }
      d(sec, 0, 0, 3);
    },
  })[name]();
}

function statusBar(pri, sec, dim) {
  box(M, M, W - 2 * M, H - 2 * M, 5, dim);
  const x1 = W - M - 1, y1 = H - M - 1, L = 14;
  for (let k = 0; k < 2; k++) {
    for (const x of [M + 3, x1 - 2 - L]) for (const y of [M + k, y1 - k]) fill(x, y, L, 1, pri);
    for (const y of [M + 3, y1 - 2 - L]) for (const x of [M + k, x1 - k]) fill(x, y, 1, L, pri);
  }
  for (let x = M + 4; x < x1 - 3; x += 3) put(x, BAR - 5, Math.abs(x - W / 2) < 30 ? pri : sec);

  const half = Math.ceil(measure("RIFT", BODY) / 2), top = BAR - 5 - BODY.height + 1;
  fill(W / 2 - half, top, 2 * half, BODY.height, BLACK);
  text("RIFT", W / 2, top, BODY, pri, CENTER);
  for (const r of [13, 9, 5]) arc(M + 15, M + 16, r, r - 2, 140, 80, pri);
  dot(M + 15, M + 16, 1, pri);

  // Battery, 80 %
  const x = W - M - 34, y = M + 4;
  box(x, y, 25, 12, 3, dim);
  fill(x + 25, y + 4, 2, 4, dim);
  for (let i = 0; i < 4; i++) fill(x + 2 + i * 4, y + 2, 3, 8, pri);
  text("80%", x - 2, M + 6, SMALL, pri, RIGHT);
}

const BLACK = [0, 0, 0];

function drawMenu(pos, pri, sec, dim) {
  const n = MENU.length, index = ((Math.round(pos) % n) + n) % n, top = BAR - 1, bottom = H - M - 4;
  const R = 42, cx = M + 14 + R, cy = top + 6 + R;
  circle(cx, cy, R, dim);
  for (let i = 0; i < n; i++) {
    const a = ((i - pos) * 2 * Math.PI) / n, x = cx + Math.round(Math.sin(a) * R), y = cy - Math.round(Math.cos(a) * R);
    const away = Math.min((i - index + n) % n, (index - i + n) % n);
    if (away === 0) {
      dot(x, y, 6, BLACK);
      dot(x, y, 5, pri);
      circle(x, y, 7, sec);
    } else dot(x, y, away === 1 ? 3 : 2, away === 1 ? sec : dim);
  }
  const turn = pos * 37, r = R - 12, r2 = Math.floor((r * 17) / 20);
  for (let i = 0; i < 3; i++) arc(cx, cy, r, r - 2, turn + i * 120 + 8, 90, pri);
  for (let i = 0; i < 4; i++) arc(cx, cy, r2, r2 - 1, -turn + i * 90 + 10, 58, sec);

  const { name, about } = MENU[index], x = cx + R + 16, w = W - M - 8 - x;
  icon(name, cx, cy, 20, pri, sec);
  const font = measure(name, TITLE) <= w ? TITLE : BODY;
  text(name, x, top + 4, font, pri);
  fill(x, top + 6 + font.height, w, 1, sec);
  let y = top + 12 + font.height, row = "";
  for (const word of about.split(" ")) {
    if (row && measure(`${row} ${word}`, SMALL) > w) {
      text(row, x, y, SMALL, sec);
      row = "";
      y += SMALL.height + 1;
    }
    row += (row && " ") + word;
  }
  text(row, x, y, SMALL, sec);
  text("hold M5: open", x, bottom - SMALL.height - 1, SMALL, dim);
  text(`${index + 1}/${n}`, W - M - 8, top - 1, SMALL, dim, RIGHT);
}

function drawSubmenu({ title, items, index }, pri, sec, dim) {
  const n = items.length, sh = SMALL.height, titleY = BAR - 1, top = titleY + sh + 4, bottom = H - M - 5;
  const middle = top + Math.floor((bottom - top) / 2), pitch = BODY.height + 8;
  circle(13, titleY + (sh >> 1), 3, pri);
  dot(13, titleY + (sh >> 1), 1, sec);
  text(title.toUpperCase(), 21, titleY, SMALL, sec);
  text(`${index + 1}/${n}`, W - M - 10, titleY, SMALL, dim, RIGHT);

  const fits = middle - pitch - pitch / 2 >= top - 2;
  const above = fits && (n > 2 || (n === 2 && index === 1)), below = fits && (n > 2 || (n === 2 && index === 0));
  const rail = M + 14, pill = M + 27, w = W - pill - (M + 12);
  fill(rail, above ? middle - pitch : middle, 1, (above + below) * pitch + 1, dim);
  const row = (i, y, selected) => {
    const label = items[(i + n) % n], font = measure(label, BODY) <= w - 16 ? BODY : SMALL;
    if (selected) {
      dot(rail, y, 4, BLACK);
      circle(rail, y, 4, pri);
      dot(rail, y, 1, sec);
      fill(rail + 5, y, pill - rail - 5, 1, pri);
      box(pill, y - (pitch >> 1), w, pitch, 6, pri);
      box(pill + 1, y - (pitch >> 1) + 1, w - 2, pitch - 2, 5, dim);
    } else {
      dot(rail, y, 2, BLACK);
      circle(rail, y, 2, dim);
    }
    text(label, pill + 8, y - (font.height >> 1), font, selected ? pri : sec);
  };
  if (above) row(index - 1, middle - pitch, false);
  if (below) row(index + 1, middle + pitch, false);
  row(index, middle, true);

  const track = bottom - top, thumb = Math.max(6, Math.floor(track / n)), x = W - M - 6;
  fill(x, top, 1, track, dim);
  fill(x - 1, top + (n > 1 ? Math.floor(((track - thumb) * index) / (n - 1)) : 0), 3, thumb, pri);
}

// Universal remote: progress while one command goes out for every device
function drawProgress({ sent, total }, pri, sec, dim) {
  const top = BAR - 1, bottom = H - M - 4, R = (bottom - top - 8) >> 1, cx = M + 10 + R, cy = top + 4 + R;
  const percent = Math.floor((sent * 100) / total), x = cx + R + 14, w = W - M - 8 - x;
  arc(cx, cy, R, R - 6, 0, 360, dim);
  if (percent) arc(cx, cy, R, R - 6, 0, percent * 3.6, pri);
  text(`${percent}%`, cx, cy - 15, BODY, pri, CENTER);
  text(`${sent} / ${total}`, cx, cy + 6, SMALL, sec, CENTER);
  const font = measure("Power", TITLE) <= w ? TITLE : BODY, sh = SMALL.height;
  text("TVs", x, top + 2, SMALL, sec);
  text("Power", x, top + 4 + sh, font, pri);
  fill(x, top + 6 + sh + font.height, w, 1, sec);
  ["Point the", "stick at your", "device."].forEach((s, i) => text(s, x, top + 12 + sh + font.height + i * (sh + 1), SMALL, dim));
}

function drawView(view, pri, sec, dim) {
  if ("menu" in view) drawMenu(view.menu, pri, sec, dim);
  else if (view.items) drawSubmenu(view, pri, sec, dim);
  else drawProgress(view, pri, sec, dim);
}

// Apps take over the whole screen: app.draw(pri, sec, dim) draws, app.frame changes whenever it has to.
// view: { menu: position } | { title, items, index } | { sent, total } | { app }; colors: { pri, sec } as 0..1 RGB
export function drawScreen(canvas, view, colors) {
  const [pri, sec] = [colors.pri, colors.sec].map((c) => c.map((v) => v * 255)), dim = sec.map((v) => v * 0.414);
  const key = JSON.stringify([view.app ? view.app.frame : view, pri, sec]);
  // Whole multiples of the display, so that every pixel has the same size; CSS scales it down.
  const scale = Math.max(1, Math.ceil((canvas.clientWidth * Math.min(devicePixelRatio, 3)) / W));
  if (canvas.width !== W * scale) [canvas.width, canvas.height] = [W * scale, H * scale];
  else if (canvas.shown === key && canvas.app === view.app) return;
  [canvas.shown, canvas.app] = [key, view.app];

  pixels.fill(0);
  for (let i = 3; i < pixels.length; i += 4) pixels[i] = 255;
  if (view.app) view.app.draw(pri, sec, dim);
  else {
    statusBar(pri, sec, dim);
    drawView(view, pri, sec, dim);
  }

  panelContext.putImageData(frame, 0, 0);
  const g = canvas.getContext("2d");
  g.imageSmoothingEnabled = false;
  g.drawImage(panel, 0, 0, canvas.width, canvas.height);
}
