// Snake and Casino from overlay/src/modules/rift/rift_apps.cpp, playable on the stick on the home page.
// A game: press("next" | "prev" | "select" | "up" | "down" | "left" | "right"), tick(ms), draw(), frame.
import { box, CENTER, dot, fill, H, line, RIGHT, text, W } from "./device.js";
import { BODY, SMALL, TINY, TITLE } from "./fonts.js";

const BLACK = [0, 0, 0], WHITE = [255, 255, 255], VIOLET = [155, 77, 255], RED = [255, 70, 120], AMBER = [255, 190, 70], MINT = [80, 240, 170];
const random = (n) => Math.floor(Math.random() * n);

let best = 0; // like on the device: kept until it is switched off

export function snake() {
  const C = 6, top = 16, cols = Math.floor(W / C), rows = Math.floor((H - top) / C);
  const ox = (W - cols * C) >> 1, oy = top + ((H - top - rows * C) >> 1);
  const cell = ([x, y], c) => fill(ox + x * C, oy + y * C, C - 1, C - 1, c);
  let body, dir, score, food, wait, paused, dead;

  const start = () => {
    const y = rows >> 1, x = (cols >> 1) - 2;
    body = [[x + 2, y], [x + 1, y], [x, y]]; // head first
    [dir, score, wait, paused, dead] = [1, 0, 0, false, false];
    placeFood();
  };
  const on = ([x, y], cells) => cells.some((c) => c[0] === x && c[1] === y);
  const placeFood = () => {
    do food = [random(cols), random(rows)];
    while (on(food, body) && body.length < cols * rows);
  };
  const move = () => {
    const [x, y] = body[0], head = [x + [0, 1, 0, -1][dir], y + [-1, 0, 1, 0][dir]];
    const eat = head[0] === food[0] && head[1] === food[1];
    if (head[0] < 0 || head[1] < 0 || head[0] >= cols || head[1] >= rows || on(head, eat ? body : body.slice(0, -1))) {
      dead = true;
      return;
    }
    body.unshift(head);
    if (!eat) return void body.pop();
    score++;
    best = Math.max(best, score);
    if (body.length >= cols * rows) dead = true; // board full: you won
    else placeFood();
  };

  const app = {
    frame: 0,
    hint: "Blue button: turn right, hold to pause. Side button: turn left, hold to quit. Arrow keys and swiping work too.",
    press(key) {
      app.frame++;
      if (dead) return start();
      if (key === "select") paused = !paused;
      if (key === "next") dir = (dir + 1) % 4;
      if (key === "prev") dir = (dir + 3) % 4;
      const to = ["up", "right", "down", "left"].indexOf(key);
      if (to < 0) return;
      const [head, neck] = body, back = head[0] + [0, 1, 0, -1][to] === neck[0] && head[1] + [-1, 0, 1, 0][to] === neck[1];
      if (!back) dir = to;
    },
    tick(ms) {
      if (paused || dead) return;
      wait += ms;
      if (wait < Math.max(60, 150 - score * 4)) return;
      wait = 0;
      move();
      app.frame++;
    },
    draw(pri, sec) {
      box(ox - 2, oy - 2, cols * C + 3, rows * C + 3, 0, sec);
      for (const c of body) cell(c, pri);
      cell(food, VIOLET);
      text(`SNAKE  ${score}   best ${best}`, 5, 2, TINY, pri);
      if (!dead && !paused) return;
      const middle = oy + ((rows * C) >> 1);
      fill(ox + C, middle - 14, cols * C - 2 * C, 40, BLACK);
      text(dead ? "GAME OVER" : "PAUSED", W / 2, middle - 12, TINY, WHITE, CENTER, 2);
      text(dead ? "M5 = again   hold side = exit" : "hold M5 = go on", W / 2, middle + 8, TINY, WHITE, CENTER);
    },
  };
  start();
  return app;
}

const [CHERRY, LEMON, ORANGE, GRAPE, BELL, SEVEN] = [0, 1, 2, 3, 4, 5];
const NAMES = ["Cherry", "Lemon", "Orange", "Grape", "Bell", "7"], PAYS = [4, 5, 8, 12, 25];
const STRIP = [
  CHERRY, LEMON, ORANGE, CHERRY, GRAPE, LEMON, BELL, ORANGE, CHERRY, LEMON, GRAPE, ORANGE, CHERRY, LEMON, BELL, GRAPE,
  ORANGE, CHERRY, LEMON, SEVEN,
];

function symbol(cx, cy, s, which) {
  const p = (f) => Math.trunc(s * f);
  const triangle = (x0, y0, x1, y1, x2, y2, c) => {
    const side = (ax, ay, bx, by, x, y) => (bx - ax) * (y - ay) - (by - ay) * (x - ax);
    for (let y = Math.min(y0, y1, y2); y <= Math.max(y0, y1, y2); y++) {
      for (let x = Math.min(x0, x1, x2); x <= Math.max(x0, x1, x2); x++) {
        const d = [side(x0, y0, x1, y1, x, y), side(x1, y1, x2, y2, x, y), side(x2, y2, x0, y0, x, y)];
        if (d.every((v) => v >= 0) || d.every((v) => v <= 0)) fill(x, y, 1, 1, c);
      }
    }
  };
  [
    () => {
      const r = p(0.22), lx = cx - p(0.16), ly = cy + p(0.08), rx = cx + p(0.17), ry = cy + p(0.18);
      line(cx, cy - p(0.36), lx, ly - r, 1, [70, 150, 75]);
      line(cx, cy - p(0.36), rx, ry - r, 1, [70, 150, 75]);
      dot(lx, ly, r, [214, 40, 48]);
      dot(rx, ry, r, [214, 40, 48]);
      dot(lx - Math.trunc(r / 3), ly - Math.trunc(r / 3), Math.max(1, r >> 2), WHITE);
    },
    () => {
      const rx = p(0.15), ry = p(0.27), yellow = [235, 205, 55];
      fill(cx - rx, cy - ry, 2 * rx, 2 * ry, yellow);
      dot(cx - rx, cy, ry, yellow);
      dot(cx + rx, cy, ry, yellow);
      triangle(cx + rx, cy - ry, cx + rx + p(0.14), cy - ry - p(0.1), cx + rx + 3, cy - ry + 4, [95, 170, 75]);
    },
    () => {
      dot(cx, cy, p(0.32), [240, 140, 40]);
      dot(cx, cy - p(0.3), Math.max(2, p(0.06)), [90, 165, 75]);
    },
    () => {
      for (const [x, y] of [[-0.18, -0.02], [0, -0.02], [0.18, -0.02], [-0.09, 0.16], [0.09, 0.16], [0, 0.32]]) {
        dot(cx + p(x), cy + p(y), Math.max(2, p(0.11)), [135, 80, 165]);
      }
      line(cx, cy - p(0.3), cx, cy - p(0.12), 1, [95, 165, 85]);
    },
    () => {
      const gold = [230, 180, 60], r = p(0.22), y = cy - p(0.06);
      dot(cx, y, r, gold);
      triangle(cx - r, y, cx + r, y, cx - p(0.28), cy + p(0.14), gold);
      triangle(cx + r, y, cx - r, y, cx + p(0.28), cy + p(0.14), gold);
      fill(cx - p(0.28), y, p(0.56), p(0.2), gold);
      fill(cx - p(0.32) + 1, cy + p(0.12), p(0.64) - 2, p(0.12), gold);
      fill(cx - p(0.32), cy + p(0.12) + 1, p(0.64), p(0.12) - 2, gold);
      dot(cx, cy + p(0.3), Math.max(2, p(0.06)), [90, 60, 15]);
      dot(cx, cy - p(0.32), Math.max(1, p(0.05)), gold);
    },
    () => text("7", cx, cy - (TITLE.height >> 1), TITLE, [255, 196, 64], CENTER),
  ][which]();
}

export function casino() {
  const BETS = [10, 50, 100, 500], STOPS = [14, 20, 27], GOLD = [255, 206, 80];
  let bet = 1, balance = 1000, reels = [CHERRY, LEMON, BELL], landed = [false, false, false];
  let message = "Good luck!", tone = null; // null: secondary colour, "dim": dimmed
  let spin = 0, wait = 0, index, stop;

  const finish = () => {
    const [a, b, c] = reels, sevens = reels.filter((s) => s === SEVEN).length;
    let times = 0;
    [message, tone] = ["No win", "dim"];
    if (sevens === 3) [times, message, tone] = [50, "JACKPOT 777!", [255, 210, 60]];
    else if (a === b && b === c) [times, message, tone] = [PAYS[a], `${NAMES[a]} x3!`, MINT];
    else if (sevens === 2) [times, message, tone] = [2, "Two 7s!", AMBER];
    if (times) message += `  +${BETS[bet] * times}`;
    balance += BETS[bet] * times;
    if (balance <= 0) [balance, message, tone] = [1000, "Refilled!", null];
  };

  const app = {
    frame: 0,
    hint: "Blue button: spin. Side button: change the bet, hold to quit. Play money only.",
    press(key) {
      if (spin) return;
      app.frame++;
      if (["prev", "left", "up", "down"].includes(key)) return void (bet = (bet + 1) % BETS.length);
      if (BETS[bet] > balance) return void ([message, tone] = ["Not enough credits!", RED]);
      balance -= BETS[bet];
      message = "";
      landed = [false, false, false];
      index = reels.map(() => random(STRIP.length));
      stop = reels.map(() => random(STRIP.length));
      [spin, wait] = [1, 0];
    },
    tick(ms) {
      if (!spin) return;
      wait += ms;
      if (wait < 35 + spin) return;
      wait = 0;
      app.frame++;
      for (let r = 0; r < 3; r++) {
        if (spin < STOPS[r]) reels[r] = STRIP[(index[r] = (index[r] + 1) % STRIP.length)];
        else if (spin === STOPS[r]) [reels[r], landed[r]] = [STRIP[stop[r]], true];
      }
      if (spin++ < STOPS[2]) return;
      spin = 0;
      finish();
    },
    draw(pri, sec, dim) {
      const w = 66, h = 50, gap = 6, left = (W - 3 * w - 2 * gap) >> 1;
      text("CASINO", 6, 2, SMALL, pri);
      text(`${balance} cr`, W - 6, 2, SMALL, GOLD, RIGHT);
      reels.forEach((s, i) => {
        const x = left + i * (w + gap);
        box(x, 16, w, h, 6, landed[i] ? pri : sec);
        if (landed[i]) box(x + 1, 17, w - 2, h - 2, 5, pri);
        symbol(x + (w >> 1), 16 + (h >> 1), 42, s);
      });
      text(message, W / 2, 70, BODY, tone === "dim" ? dim : (tone ?? sec), CENTER);
      text(`< BET ${BETS[bet]} >`, W / 2, 94, SMALL, sec, CENTER);
      text("M5: spin   Side: bet", W / 2, 112, SMALL, dim, CENTER);
    },
  };
  return app;
}
