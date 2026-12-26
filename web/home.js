import { boot as bootApp } from "./boot.js";
import { drawScreen, MENU } from "./device.js";
import { casino, snake } from "./games.js";
import { pointer, portal, still } from "./portal.js";

const $ = (id) => document.getElementById(id);
const clamp = (x, a = 0, b = 1) => Math.min(Math.max(x, a), b);
const mix = (a, b, t) => a + (b - a) * t;

// ---------------------------------------------------------------- hero: fly through the portal
{
  const hero = $("hero"), hole = $("hole"), mark = $("mark"), intro = hero.querySelector(".intro"), head = hero.querySelector("header");
  let age = still.matches ? 9 : 0;
  portal($("rift"), (dt) => {
    age += dt;
    const stage = $("rift").getBoundingClientRect(), box = hole.getBoundingClientRect();
    const length = hero.offsetHeight - stage.height;
    const p = length > 1 ? clamp(-hero.getBoundingClientRect().top / length) : 0;
    const move = p * p * (3 - 2 * p), w = stage.width, h = stage.height;
    const from = box.width * 0.47, to = Math.hypot(w, h) * 1.9;
    const spring = 1 - Math.exp(-4.5 * age) * Math.cos(6 * age);
    const r = from * (to / from) ** (p ** 1.4) * spring;
    const x = mix(box.left - stage.left + box.width / 2, w / 2, clamp(move * 2));
    const y = mix(box.top - stage.top + box.height / 2, h / 2, clamp(move * 2));
    const [mx, my] = pointer(dt), calm = 1 - p;
    const size = from * 0.66 * (r / from), grown = r / from;
    mark.style.transform = `translate(${x + mx * 0.05 * r}px, ${y + my * 0.05 * r}px) scale(${size / 300}) translate(-50%, -50%)`;
    mark.style.opacity = clamp((4.5 - grown) / 3);
    mark.style.visibility = grown > 4.5 ? "hidden" : "";
    // iPhones also show the page below the stage, behind their floating bar
    hero.style.background = r * 0.9 > Math.hypot(w, h) / 2 ? "var(--ink)" : "";
    // Covered by the portal: not clickable or focusable any more
    intro.style.visibility = head.style.visibility = p > 0.62 ? "hidden" : "";
    return { x, y, r, power: age < 1.2 ? 1 : clamp(p * 2.2), haze: calm ** 2, shift: [mx * 0.05 * calm, my * 0.05 * calm] };
  });
}

// ---------------------------------------------------------------- colours, shared by all screens
const PALETTE = [ // names and RGB565 values of the firmware
  ["Default", 0x471f], ["White", 0xffff], ["Red", 0xf800], ["Orange", 0xfc40], ["Yellow", 0xffe0], ["Lime Green", 0xbfe0],
  ["Green", 0x07e0], ["Dark Green", 0x0620], ["Light Blue", 0x96fe], ["Blue", 0x001f], ["Purple", 0x7819], ["Magenta", 0xf81f],
];
const VIOLET = 0x9a7f; // "Default" as secondary colour
const rgb = (c) => [(c >> 11) / 31, ((c >> 5) & 63) / 63, (c & 31) / 31];
const goal = { pri: rgb(0x471f), sec: rgb(VIOLET) };
const colors = { pri: [...goal.pri], sec: [...goal.sec] };

const boot = portal($("boot"), (dt) => {
  const { pri, sec } = colors, white = (c, t) => c.map((v) => mix(v, 1, t));
  const [x, y] = pointer(dt);
  return {
    shift: [x * 0.05, y * 0.05],
    colors: { inner: pri, outer: sec, hot: white(pri.map((v, i) => (v + sec[i]) / 2), 0.5), rimIn: white(pri, 0.65), rimOut: white(sec, 0.3), base: [0.02, 0.012, 0.02] },
  };
});

for (const group of document.querySelectorAll("#palette [data-name]")) {
  const { name } = group.dataset;
  PALETTE.forEach(([label, value], i) => {
    const color = i === 0 && name === "sec" ? VIOLET : value;
    const el = document.createElement("label"), input = document.createElement("input");
    el.style.setProperty("--c", `rgb(${rgb(color).map((v) => v * 255).join(" ")})`);
    el.title = label;
    Object.assign(input, { type: "radio", name, value: i, checked: i === 0, id: `${name}-${i}` });
    input.setAttribute("aria-label", label);
    input.addEventListener("change", () => {
      goal[name] = rgb(color);
      boot.kick();
    });
    el.append(input);
    group.append(el);
  });
}

// ---------------------------------------------------------------- the stick: menu and buttons
const rows = [...$("rows").children], stick = $("stick"), screen = $("screen"), hint = $("hint");
const HINT = hint.textContent;
let active = 0; // selected entry
let position = 0; // where the orbit is right now, keeps counting past the last entry
let target = 0;
let sub = null; // open submenu: { title, items, index }
let app = still.matches ? null : bootApp(); // full-screen app: boot animation or a game
let started = still.matches; // the stick has been on screen, so it is switched on
let scrollingTo = null; // row a button press is scrolling to

function select(i) {
  const n = MENU.length, step = (((i - active) % n) + n * 1.5) % n - n / 2; // shorter way round
  target += Math.round(step);
  active = i;
  sub = null;
  if (GAMES.includes(app?.game)) quit();
  rows.forEach((row, k) => row.classList.toggle("on", k === i));
  hint.textContent = HINT;
  screen.setAttribute("aria-label", `Open ${MENU[i].name}`);
}
const GAMES = ["Snake", "Casino"];
function play(game) {
  app = Object.assign(game === "Snake" ? snake() : casino(), { game });
  stick.classList.add("playing");
  hint.textContent = app.hint;
  screen.setAttribute("aria-label", game);
}
function quit() {
  app = null;
  stick.classList.remove("playing");
  hint.textContent = sub ? sub.items[sub.index] : HINT;
  screen.setAttribute("aria-label", `Open ${MENU[active].name}`);
}
rows[0].classList.add("on");
screen.setAttribute("aria-label", `Open ${MENU[0].name}`);

// The row crossing this line is the selected one. On phones the stick covers the upper part.
const narrow = matchMedia("(max-width: 800px)");
let watcher;
function watch() {
  watcher?.disconnect();
  const line = narrow.matches ? 66 : 50;
  watcher = new IntersectionObserver((entries) => {
    for (const { isIntersecting, target: row } of entries) {
      const i = rows.indexOf(row);
      if (!isIntersecting || (scrollingTo !== null && i !== scrollingTo)) continue;
      scrollingTo = null;
      if (i !== active) select(i);
    }
  }, { rootMargin: `-${line}% 0px -${99.9 - line}% 0px` });
  rows.forEach((row) => watcher.observe(row));
}
watch();
narrow.addEventListener("change", watch);
for (const type of ["wheel", "touchmove"]) addEventListener(type, () => (scrollingTo = null), { passive: true });

const goTo = (i) => {
  if (i !== active) select(i);
  scrollingTo = i;
  const box = rows[i].getBoundingClientRect(), line = innerHeight * (narrow.matches ? 0.66 : 0.5);
  scrollBy({ top: box.top + box.height / 2 - line });
};
const step = (by) => {
  if (app) return app.press(by > 0 ? "next" : "prev");
  if (sub) {
    sub.index = (sub.index + by + sub.items.length) % sub.items.length;
    hint.textContent = sub.items[sub.index];
    return;
  }
  goTo((active + by + MENU.length) % MENU.length);
};
const back = () => {
  if (app) return app.game ? quit() : app.press();
  sub = null;
  hint.textContent = HINT;
};
const open = () => {
  if (app) return app.press("select");
  if (!sub) {
    const { name, items } = MENU[active];
    if (items) sub = { title: name, items, index: 0 };
    hint.textContent = items ? items[0] : "Scripts lists your own .js files. This stick doesn't have any.";
    return;
  }
  const item = sub.items[sub.index];
  const jump = { "Universal Remotes": "remote", Colors: "colors" }[item];
  if (item === "Back" || item === "Main Menu") back();
  else if (GAMES.includes(item)) play(item);
  else if (jump) $(jump).scrollIntoView();
  else hint.textContent = `${item} only runs on the real device.`;
};

// Short press and long press, like on the device.
function press(button, short, long) {
  let timer, held = false;
  button.addEventListener("pointerdown", () => {
    held = false;
    timer = setTimeout(() => {
      held = true;
      long();
    }, 450);
  });
  for (const type of ["pointerup", "pointerleave", "pointercancel"]) button.addEventListener(type, () => clearTimeout(timer));
  button.addEventListener("contextmenu", (e) => e.preventDefault());
  button.addEventListener("click", () => {
    if (!held) short();
    held = false;
  });
}
press($("m5"), () => step(1), open);
press($("side"), () => step(-1), back);
// In a game, a swipe on the screen steers and a tap is the blue button; otherwise a tap opens the entry.
let from = null;
screen.addEventListener("pointerdown", (e) => (from = [e.clientX, e.clientY]));
screen.addEventListener("pointermove", (e) => {
  if (!app?.game || !from) return;
  const dx = e.clientX - from[0], dy = e.clientY - from[1];
  if (Math.max(Math.abs(dx), Math.abs(dy)) < 16) return;
  if (app.game === "Snake") app.press(Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? "right" : "left") : dy > 0 ? "down" : "up");
  from = [e.clientX, e.clientY];
  screen.swiped = true;
});
for (const type of ["pointerup", "pointercancel", "pointerleave"]) screen.addEventListener(type, () => (from = null));
screen.addEventListener("click", () => {
  if (screen.swiped) screen.swiped = false;
  else if (app?.game) app.press("next");
  else open();
});
for (const button of document.querySelectorAll("[data-play]")) {
  button.addEventListener("click", () => {
    goTo(0);
    sub = { title: "Play", items: MENU[0].items, index: MENU[0].items.indexOf(button.dataset.play) };
    started = true;
    play(button.dataset.play);
    $("m5").focus({ preventScroll: true }); // so that space and enter press the blue button
  });
}
// The keyboard works while the stick has the focus, and everywhere during a game.
addEventListener("keydown", (e) => {
  if (e.ctrlKey || e.metaKey || e.altKey || !(app?.game ? seen.has(screen.firstElementChild) : stick.contains(e.target))) return;
  if (app?.game && e.key.startsWith("Arrow")) {
    e.preventDefault();
    if (!e.repeat) app.press(e.key.slice(5).toLowerCase());
    return;
  }
  const action = { ArrowRight: () => step(1), ArrowDown: () => step(1), ArrowLeft: () => step(-1), ArrowUp: () => step(-1), Escape: back }[e.key];
  if (!action) return;
  e.preventDefault();
  action();
});

// ---------------------------------------------------------------- universal remote
const scene = $("scene"), send = $("send"), status = $("sent"), TOTAL = 324;
let sent = 0, hit = 0;
portal($("tv"), () => ({ r: $("tv").clientHeight * 0.44, power: 0.4 }));

send.addEventListener("click", () => {
  scene.className = "scene sending";
  send.disabled = true;
  sent = 0;
  hit = 70 + Math.floor(Math.random() * 170);
  status.textContent = "Sending, faster than a real stick would…";
});
function transmit(dt) {
  if (!hit) return;
  sent = Math.min(sent + dt * 55, hit);
  if (sent < hit) return;
  scene.className = "scene on";
  status.textContent = `Code ${hit} of ${TOTAL} worked. On the device, press back to stop.`;
  send.textContent = "Try another TV";
  send.disabled = false;
  hit = 0;
}

// ---------------------------------------------------------------- one loop for the small screens
const small = [[screen.firstElementChild, () => (app ? { app } : (sub ?? { menu: position }))], [$("progress"), () => ({ sent: Math.floor(sent), total: TOTAL })]];
const seen = new Set();
const sight = new IntersectionObserver((entries) => {
  for (const e of entries) seen[e.isIntersecting ? "add" : "delete"](e.target);
});
small.forEach(([canvas]) => sight.observe(canvas));
// The stick boots when it is properly in view for the first time.
new IntersectionObserver(([e], observer) => {
  if (!e.isIntersecting) return;
  observer.disconnect();
  started = true;
}, { threshold: 0.7 }).observe(screen);

let last = 0;
function loop(now) {
  requestAnimationFrame(loop);
  const dt = Math.min((now - last) / 1000, 0.1);
  last = now;
  for (const key of ["pri", "sec"]) colors[key] = colors[key].map((v, i) => mix(v, goal[key][i], Math.min(dt * 5, 1)));
  position = still.matches ? target : mix(position, target, Math.min(dt * 9, 1));
  if (Math.abs(position - target) < 0.002) position = target;
  transmit(dt);
  if (seen.has(screen.firstElementChild)) {
    if (app && started) app.tick(dt * 1000);
    if (app?.done) app = null;
    const [x, y] = pointer(dt);
    stick.style.setProperty("--ry", `${x * 12}deg`);
    stick.style.setProperty("--rx", `${-y * 12}deg`);
  }
  for (const [canvas, view] of small) if (seen.has(canvas)) drawScreen(canvas, view(), colors);
}
requestAnimationFrame(loop);

// ---------------------------------------------------------------- numbers and release date
const signals = $("signals"), all = 3895;
new IntersectionObserver(([e], observer) => {
  if (!e.isIntersecting || still.matches) return;
  observer.disconnect();
  const start = performance.now();
  const count = (now) => {
    const t = clamp((now - start) / 1400);
    signals.textContent = Math.round(all * (1 - (1 - t) ** 4)).toLocaleString("en-US");
    if (t < 1) requestAnimationFrame(count);
  };
  requestAnimationFrame(count);
}, { threshold: 1 }).observe(signals);

fetch("firmware/latest.json", { cache: "no-cache" })
  .then((r) => (r.ok ? r.json() : Promise.reject(new Error(`latest.json: HTTP ${r.status}`))))
  .then(({ date }) => {
    const day = new Date(date).toLocaleDateString("en-GB", { day: "numeric", month: "short", year: "numeric" });
    $("release").textContent = `Latest release: ${day}`;
  })
  .catch((e) => console.error(e));
