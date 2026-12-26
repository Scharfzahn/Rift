// Draws Rift's on-device screens on a canvas. A port of overlay/src/modules/rift/rift_theme.cpp and
// rift_icons.cpp, in the same 240x135 coordinates (M5StickS3) but at full resolution.
const W = 240, H = 135, M = 5, BAR = 30;
const SMALL = "10.5px 'DejaVu Sans'", BODY = "18px 'DejaVu Sans'", TITLE = "23px Orbitron";
const TAU = Math.PI * 2;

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

const css = (c) => `rgb(${c.map((v) => Math.round(v * 255)).join(" ")})`;

// view: { menu: position } | { title, items, index } | { sent, total }; colors: { pri, sec } as 0..1 RGB
export function drawScreen(canvas, view, colors) {
  const width = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 3));
  if (!width) return;
  if (canvas.width !== width) [canvas.width, canvas.height] = [width, Math.round((width * H) / W)];
  const g = canvas.getContext("2d");
  g.setTransform(width / W, 0, 0, width / W, 0, 0);
  g.lineCap = g.lineJoin = "round";
  const pri = css(colors.pri), sec = css(colors.sec), dim = css(colors.sec.map((v) => v * 0.5));

  g.fillStyle = "#000";
  g.fillRect(0, 0, W, H);

  const line = (color, width, ...points) => {
    g.strokeStyle = color;
    g.lineWidth = width;
    g.beginPath();
    for (let i = 0; i < points.length; i += 2) g.lineTo(points[i], points[i + 1]);
    g.stroke();
  };
  // Degrees like TFT_eSPI: 0 = 6 o'clock, clockwise.
  const arc = (color, width, x, y, r, from, to) => {
    g.strokeStyle = color;
    g.lineWidth = width;
    g.beginPath();
    g.arc(x, y, r - width / 2, ((from + 90) / 360) * TAU, ((to + 90) / 360) * TAU);
    g.stroke();
  };
  const dot = (color, x, y, r) => {
    g.fillStyle = color;
    g.beginPath();
    g.arc(x, y, r, 0, TAU);
    g.fill();
  };
  const box = (color, width, x, y, w, h, r) => {
    g.strokeStyle = color;
    g.lineWidth = width;
    g.beginPath();
    g.roundRect(x + width / 2, y + width / 2, w - width, h - width, r);
    g.stroke();
  };
  const text = (s, x, y, font, color, align = "left") => {
    g.font = font;
    g.fillStyle = color;
    g.textAlign = align;
    g.textBaseline = "top";
    g.fillText(s, x, y);
  };
  const fits = (s, font, w) => ((g.font = font), g.measureText(s).width <= w);

  const icon = (name, cx, cy, r) => {
    const s = r / 24, lw = Math.max(2, s * 2.3) / s;
    g.save();
    g.translate(cx, cy);
    g.scale(s, s);
    const l = (c, ...p) => line(c, lw, ...p), a = (c, ...p) => arc(c, lw, ...p), b = (c, ...p) => box(c, lw, ...p);
    const ring = (c, x, y, r) => arc(c, lw, x, y, r, 0, 360);
    ({
      Play() {
        b(pri, -20, -9, 40, 21, 8);
        l(pri, -12, 1, -4, 1);
        l(pri, -8, -3, -8, 5);
        dot(sec, 8, -2, 2.2);
        dot(sec, 14, 3, 2.2);
      },
      Remote() {
        b(pri, -8, -20, 16, 40, 5);
        dot(sec, 0, -12, 3);
        for (const y of [-2, 6, 13]) dot(pri, 0, y, 2);
        a(sec, 0, -12, 15, 235, 305);
        a(sec, 0, -12, 22, 235, 305);
      },
      WiFi() {
        for (const r of [22, 15, 8]) a(pri, 0, 10, r, 140, 220);
        dot(sec, 0, 11, 2.6);
      },
      BLE() {
        l(pri, -9, -9, 9, 9, 0, 18, 0, -18, 9, -9, -9, 9);
        dot(sec, -17, 0, 1.8);
        dot(sec, 17, 0, 1.8);
      },
      Keys() {
        b(pri, -20, -10, 40, 22, 3);
        for (let i = 0; i < 5; i++) dot(sec, -12 + i * 6, -4, 1.4);
        for (let i = 0; i < 4; i++) dot(sec, -9 + i * 6, 2, 1.4);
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
        ring(pri, 0, 0, 18);
        l(pri, 0, 0, 0, -11);
        l(sec, 0, 0, 8, 5);
        dot(sec, 0, 0, 2.2);
      },
      Tools() {
        b(pri, -16, -16, 13, 13, 2);
        b(pri, 3, -16, 13, 13, 2);
        b(pri, -16, 3, 13, 13, 2);
        g.fillStyle = sec;
        g.fillRect(3, 3, 13, 13);
      },
      Modules() {
        b(pri, -15, -15, 20, 20, 3);
        b(sec, -5, -5, 20, 20, 3);
      },
      Setup() {
        ring(pri, 0, 0, 9);
        for (let k = 0; k < 8; k++) {
          const x = Math.cos((k * TAU) / 8), y = Math.sin((k * TAU) / 8);
          l(pri, x * 13, y * 13, x * 19, y * 19);
        }
        dot(sec, 0, 0, 3);
      },
    })[name]();
    g.restore();
  };

  // Frame and status bar
  box(dim, 1, M, M, W - 2 * M, H - 2 * M, 5);
  for (const [x, sx] of [[M, 1], [W - M, -1]]) {
    for (const [y, sy] of [[M, 1], [H - M, -1]]) {
      line(pri, 2, x + sx * 17, y + sy, x + sx, y + sy, x + sx, y + sy * 17);
    }
  }
  for (let x = M + 4; x < W - M - 4; x += 3) {
    if (Math.abs(x - W / 2) < 28) continue;
    g.fillStyle = sec;
    g.fillRect(x, BAR - 5, 1, 1);
  }
  text("RIFT", W / 2, 9, BODY, pri, "center");
  for (const r of [13, 9, 5]) arc(pri, 2, M + 15, M + 16, r, 140, 220);
  dot(pri, M + 15, M + 16, 1.5);
  box(dim, 1, W - 39, 9, 25, 12, 3);
  g.fillStyle = dim;
  g.fillRect(W - 14, 13, 2, 4);
  g.fillStyle = pri;
  for (let i = 0; i < 4; i++) g.fillRect(W - 37 + i * 4.4, 11, 3.4, 8);
  text("80%", W - 43, 10, "10px 'DejaVu Sans'", pri, "right");

  const top = BAR - 1, bottom = H - M - 4;

  if ("menu" in view) {
    // Orbit: all entries on a ring that turns so the selected one is on top
    const n = MENU.length, pos = view.menu, index = ((Math.round(pos) % n) + n) % n;
    const R = 42, cx = M + 14 + R, cy = top + 6 + R;
    arc(dim, 1, cx, cy, R, 0, 360);
    for (let i = 0; i < n; i++) {
      const a = ((i - pos) * TAU) / n, x = cx + Math.sin(a) * R, y = cy - Math.cos(a) * R;
      const away = Math.abs(((((i - pos) % n) + n * 1.5) % n) - n / 2), near = Math.max(0, 1 - away);
      dot(away < 1.5 ? sec : dim, x, y, away < 1.5 ? 3 : 2);
      if (near > 0) {
        dot("#000", x, y, 3 + 4 * near);
        dot(pri, x, y, 3 + 2 * near);
        arc(sec, 1, x, y, 3 + 4.5 * near, 0, 360);
      }
    }
    const turn = pos * 37, r = R - 12;
    for (let i = 0; i < 3; i++) arc(pri, 2.4, cx, cy, r, turn + i * 120 + 8, turn + i * 120 + 98);
    for (let i = 0; i < 4; i++) arc(sec, 1.6, cx, cy, r * 0.85, -turn + i * 90 + 10, -turn + i * 90 + 68);

    // Icon and text swap halfway between two entries
    const off = pos - Math.round(pos), { name, about } = MENU[index];
    g.globalAlpha = Math.max(0, 1 - Math.abs(off) * 2);
    icon(name, cx, cy, 20 * (1 - Math.abs(off)));
    const x = cx + R + 16, w = W - M - 8 - x, slide = -off * 24;
    text(name, x + slide, top + 11, fits(name, TITLE, w) ? TITLE : "19px Orbitron", pri);
    let row = "", y = top + 43;
    for (const word of about.split(" ")) {
      if (row && !fits(`${row} ${word}`, SMALL, w)) {
        text(row, x + slide, y, SMALL, sec);
        row = "";
        y += 13;
      }
      row += (row && " ") + word;
    }
    text(row, x + slide, y, SMALL, sec);
    g.globalAlpha = 1;
    line(sec, 1, x, top + 38, x + w, top + 38);
    text("hold M5: open", x, bottom - 14, "11px 'DejaVu Sans'", dim);
    text(`${index + 1}/${n}`, W - M - 8, top - 1, "11px 'DejaVu Sans'", dim, "right");
  } else if (view.items) {
    // Submenu: a rail with three rows
    const { title, items, index } = view, n = items.length, y0 = 86, step = 28;
    arc(pri, 1, 13, top + 7, 3.5, 0, 360);
    dot(sec, 13, top + 7, 1.2);
    text(title.toUpperCase(), 21, top + 2, SMALL, sec);
    text(`${index + 1}/${n}`, W - M - 10, top + 2, SMALL, dim, "right");
    const above = n > 2 || (n === 2 && index === 1), below = n > 2 || (n === 2 && index === 0);
    line(dim, 1, 19, above ? y0 - step : y0, 19, below ? y0 + step : y0);
    const px = 32, pw = W - px - 17;
    const row = (i, y, selected) => {
      const label = items[(i + n) % n];
      if (selected) {
        dot("#000", 19, y, 4.5);
        arc(pri, 1.2, 19, y, 4.5, 0, 360);
        dot(sec, 19, y, 1.5);
        line(pri, 1, 24, y, px, y);
        box(pri, 1.2, px, y - step / 2, pw, step, 6);
      } else {
        dot("#000", 19, y, 2.5);
        arc(dim, 1, 19, y, 2.5, 0, 360);
      }
      const font = fits(label, BODY, pw - 16) ? BODY : SMALL;
      text(label, px + 8, y - (font === BODY ? 8.5 : 5.5), font, selected ? pri : sec);
    };
    if (above) row(index - 1, y0 - step, false);
    if (below) row(index + 1, y0 + step, false);
    row(index, y0, true);
    const track = bottom - 47, thumb = Math.max(6, track / n);
    line(dim, 1, W - 11, 47, W - 11, bottom);
    g.fillStyle = pri;
    g.fillRect(W - 12.5, 47 + (n > 1 ? ((track - thumb) * index) / (n - 1) : 0), 3, thumb);
  } else {
    // Universal remote: progress while one command goes out for every device
    const { sent, total } = view, R = 44, cx = M + 10 + R, cy = top + 4 + R, part = sent / total;
    arc(dim, 6, cx, cy, R, 0, 360);
    if (part) arc(pri, 6, cx, cy, R, 0, part * 360);
    text(`${Math.floor(part * 100)}%`, cx, cy - 15, BODY, pri, "center");
    text(`${sent} / ${total}`, cx, cy + 6, SMALL, sec, "center");
    const x = cx + R + 14;
    text("TVs", x, top + 2, SMALL, sec);
    text("Power", x, top + 18, TITLE, pri);
    line(sec, 1, x, top + 46, W - M - 8, top + 46);
    ["Point the stick at", "your device."].forEach((s, i) => text(s, x, top + 54 + i * 14, "11px 'DejaVu Sans'", dim));
  }
}
