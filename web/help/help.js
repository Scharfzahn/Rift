// Remembers the device in the address (?device=…) and plays through the buttons in the drawing.
import { still } from "../portal.js";

const devices = document.getElementById("devices"), flash = document.getElementById("flash");
let row = 0, timer;

function show(index) {
  const panel = document.querySelector(`.keys[data-for=${devices.querySelector(":checked").value}]`);
  const rows = panel.querySelectorAll("dl div");
  row = index % rows.length;
  for (const el of document.querySelectorAll(".keys .now")) el.classList.remove("now", "hold", "left", "right");
  void panel.offsetWidth; // the same button twice in a row: restart its animation
  const { keys, how } = rows[row].dataset;
  rows[row].classList.add("now");
  for (const key of keys.split(" ").filter(Boolean)) {
    panel.querySelector(`[data-key=${key}]`).classList.add("now", ...(how ? [how] : []));
  }
}
function run() {
  clearInterval(timer);
  if (!still.matches) timer = setInterval(() => show(row + 1), 2000);
}
function choose() {
  const id = devices.querySelector(":checked").value;
  history.replaceState(null, "", `?device=${id}${location.hash}`);
  flash.href = `../flash/?device=${id}`;
  show(0);
  run();
}

const preset = document.querySelector(`#devices [value="${CSS.escape(new URLSearchParams(location.search).get("device") ?? "")}"]`);
if (preset) preset.checked = true;
devices.addEventListener("change", choose);
for (const list of document.querySelectorAll(".keys dl")) {
  [...list.children].forEach((el, i) => el.addEventListener("pointerenter", () => {
    clearInterval(timer);
    show(i);
  }));
  list.addEventListener("pointerleave", run);
}
show(0);
run();

// A link to one answer opens it
const open = () => {
  const answer = document.getElementById(location.hash.slice(1));
  if (answer?.matches("details")) {
    answer.open = true;
    answer.scrollIntoView();
  }
};
addEventListener("hashchange", open);
open();
