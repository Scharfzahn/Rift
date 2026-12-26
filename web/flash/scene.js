// The portal on the flash page: opens on load, spins faster while flashing (body[data-state=busy])
// and sends a wave into the core when a device is picked or flashing is done.
import { pointer, portal, still } from "../portal.js";

const body = document.body, core = document.querySelector(".core");
let age = still.matches ? 9 : 0;

const { kick } = portal(document.getElementById("portal"), (dt) => {
  age += dt;
  const [x, y] = pointer(dt);
  core.style.translate = `${x * 3}% ${y * 3}%`;
  const half = document.getElementById("portal").clientWidth / 2;
  return {
    r: half * (1 - Math.exp(-5 * age) * Math.cos(7 * age)), // springs open; canvas edge clips the overshoot
    power: { busy: 1, done: 0.6 }[body.dataset.state] ?? (age < 1 ? 1 : 0),
    shift: [x * 0.05, y * 0.05],
  };
});

let state = body.dataset.state, device = body.dataset.device;
new MutationObserver(() => {
  if (body.dataset.device !== device || (body.dataset.state !== state && body.dataset.state === "done")) kick();
  ({ state, device } = body.dataset);
}).observe(body, { attributes: true, attributeFilter: ["data-state", "data-device"] });
