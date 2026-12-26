// The boot animation: a port of overlay/src/modules/rift/rift_portal.cpp for the 240x135 display.
import { H, pixels, W } from "./device.js";

const TOTAL = 4600, CORE = 30, RING = 62; // ms, radii in pixels
const TW = 64, TH = 28, TX = (W - TW) / 2, TY = Math.floor(H / 2) - TH / 2; // box around the lettering
const clamp = (x) => Math.min(Math.max(x, 0), 1);
const smooth = (a, b, x) => ((x = clamp((x - a) / (b - a))), x * x * (3 - 2 * x));
const mix = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
const VOID = [2.65, 0, 8.7], WHITE = [255, 255, 255];

let tables;
function build() {
  const n = W * H, scale = 255 / Math.hypot(W / 2, H / 2);
  const t = {
    distance: new Uint8Array(n), angle: new Uint8Array(n), wave: new Uint8Array(256), envelope: new Uint8Array(256),
    floor: new Uint8Array(256), band: new Uint8Array(256), twist1: new Uint8Array(256), twist2: new Uint8Array(256),
    cover: new Float32Array(TW * TH), glow: new Float32Array(TW * TH), stars: [],
  };
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const dx = x + 0.5 - W / 2, dy = y + 0.5 - H / 2;
      t.distance[y * W + x] = Math.min(Math.round(Math.hypot(dx, dy) * scale), 255);
      t.angle[y * W + x] = Math.floor((Math.atan2(dy, dx) / (2 * Math.PI) + 1) * 256);
    }
  }
  for (let d = 0; d < 256; d++) {
    const p = d / scale, out = p - CORE;
    t.wave[d] = Math.round((0.5 + 0.5 * Math.cos((2 * Math.PI * d) / 256)) ** 2.4 * 255);
    t.envelope[d] = Math.round(smooth(CORE, CORE + 7, p) * (p > RING ? Math.exp((RING - p) / 7) * 0.55 : 1) * 255);
    const inner = out < 0 ? 6 + (p / CORE) ** 3 * 55 + 110 * Math.exp(out / 3) : 0;
    t.floor[d] = Math.min(Math.max(inner, 255 * Math.exp(-(((out - 0.5) / 1.4) ** 2)), 200 * Math.exp(-(((p - RING) / 1.1) ** 2))), 255);
    t.band[d] = out < 0 ? 7 : clamp(out / (RING + 8 - CORE)) * 6.99;
    t.twist1[d] = out > 0 ? 190 * Math.log(1 + out / 6) : 0;
    t.twist2[d] = out > 0 ? 6 * out : 0;
  }
  while (t.stars.length < 36) {
    const x = Math.floor(Math.random() * W), y = Math.floor(Math.random() * H);
    if (Math.hypot(x - W / 2, y - H / 2) > RING + 12) t.stars.push([x, y, Math.random() * 256, 2 + Math.floor(Math.random() * 5)]);
  }
  // "RIFT" as strokes, slanted
  const strokes = [
    [0, 15, 0, 0], [0, 0, 7, 0], [7, 0, 9.5, 2], [9.5, 2, 9.5, 5.5], [9.5, 5.5, 7, 7.5], [0, 7.5, 7, 7.5], [4.5, 7.5, 9.5, 15],
    [15, 0, 15, 15], [20, 0, 20, 15], [20, 0, 29, 0], [20, 7.2, 27, 7.2], [39, 0, 39, 15], [34, 0, 44, 0],
  ].map(([x0, y0, x1, y1]) => [x0 + (15 - y0) * 0.14, y0, x1 + (15 - y1) * 0.14, y1]);
  for (let i = 0; i < TW * TH; i++) {
    const x = (i % TW) + 0.5 - 9, y = Math.floor(i / TW) + 0.5 - 6.5;
    const near = Math.min(...strokes.map(([x0, y0, x1, y1]) => {
      const dx = x1 - x0, dy = y1 - y0, k = clamp(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy));
      return Math.hypot(x - x0 - dx * k, y - y0 - dy * k);
    }));
    t.cover[i] = clamp(2.3 - near);
    t.glow[i] = clamp(1 - (near - 1.8) / 5) ** 2;
  }
  return t;
}

function palette(pri, sec, fade) {
  const ramp = (stops, v) => {
    const i = stops.findIndex(([at], k) => k && v <= at);
    return mix(stops[i - 1][1], stops[i][1], (v - stops[i - 1][0]) / (stops[i][0] - stops[i - 1][0]));
  };
  const inner = [[0, VOID], [70, mix(VOID, pri, 0.62)], [150, pri], [255, mix(pri, WHITE, 0.62)]];
  const outer = [[0, VOID], [90, mix(VOID, sec, 0.55)], [170, sec], [255, mix(sec, WHITE, 0.42)]];
  const core = [[0, mix(VOID, [0, 0, 0], 0.3)], [60, mix(VOID, sec, 0.3)], [255, mix(VOID, sec, 0.62)]];
  const colors = new Uint8Array(8 * 256 * 3);
  for (let v = 0; v < 256; v++) {
    const a = ramp(inner, v), b = ramp(outer, v);
    for (let band = 0; band < 8; band++) {
      const c = band === 7 ? ramp(core, v) : mix(a, b, band / 6);
      for (let k = 0; k < 3; k++) colors[(band * 256 + v) * 3 + k] = Math.round(c[k] * fade) & (k === 1 ? 0xfc : 0xf8); // RGB565
    }
  }
  return colors;
}

export function boot() {
  tables ??= build();
  let t = 0, shown = "", colors;
  const app = {
    frame: 0,
    hint: "Starting…",
    get done() { return t >= TOTAL; },
    press() { t = TOTAL; }, // any key skips it, like on the device
    tick(ms) {
      t += ms;
      app.frame++;
    },
    draw(pri, sec) {
      // Opens, holds, then flies into the portal
      const u = clamp((t - 3700) / (TOTAL - 3700));
      const open = t < 900 ? 14 + (1 - (1 - t / 900) ** 3) * 242 : t < 3700 ? 256 + Math.sin((t - 900) / 380) * 5 : 256 + u * u * 620;
      const fade = 1 - smooth(0.55, 1, u), alpha = u ? 1 - clamp(u * 3) : clamp((t - 1000) / 400);
      const key = `${fade} ${pri} ${sec}`;
      if (key !== shown) [shown, colors] = [key, palette(pri, sec, fade)];

      const { distance, angle, wave, envelope, floor, band, twist1, twist2, cover, glow, stars } = tables;
      const boost = Math.max(open - 256, 0) / 620, t1 = Math.floor(t * 0.3 + boost * boost * 420), t2 = -Math.floor(t * 0.18);
      const pulse = 238 + Math.floor(17 * Math.sin(t / 260));
      const zoom = Uint8Array.from({ length: 256 }, (_, i) => Math.min((i * 256) / open, 255));
      for (let i = 0; i < W * H; i++) {
        const d = zoom[distance[i]], a = angle[i];
        const v1 = wave[(a * 3 + twist1[d] + t1) & 255], v2 = wave[(a * 5 - twist2[d] + t2) & 255] >> 1;
        const v = Math.max(Math.min(((v1 + v2 - ((v1 * v2) >> 8)) * envelope[d] * pulse) >> 16, 255), floor[d]);
        const c = (band[d] * 256 + v) * 3, o = i * 4;
        pixels[o] = colors[c];
        pixels[o + 1] = colors[c + 1];
        pixels[o + 2] = colors[c + 2];
      }
      if (open <= 300) {
        for (const [x, y, phase, speed] of stars) {
          const light = (0.5 + 0.5 * Math.sin((t * speed) / 900 + phase)) * fade, o = (y * W + x) * 4;
          if (light > 0.1) for (let k = 0; k < 3; k++) pixels[o + k] += (255 - pixels[o + k]) * light * (k === 2 ? 1 : 0.5);
        }
      }
      if (alpha <= 0) return;
      const halo = ((150 + 60 * Math.sin(t / 330)) / 256) * alpha * 0.5, letter = pri.map((v) => 178.5 + v * 0.3);
      for (let i = 0; i < TW * TH; i++) {
        if (!glow[i]) continue;
        const o = ((TY + Math.floor(i / TW)) * W + TX + (i % TW)) * 4;
        for (let k = 0; k < 3; k++) {
          const v = pixels[o + k] + (sec[k] - pixels[o + k]) * glow[i] * halo;
          pixels[o + k] = (v + (letter[k] - v) * cover[i] * alpha) * fade;
        }
      }
    },
  };
  return app;
}
