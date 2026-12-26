// The portal opens on load and shows the version that is being read.
import { pointer, portal, still } from "../portal.js";

const canvas = document.querySelector(".disc canvas"), label = document.querySelector(".disc b");
let age = still.matches ? 9 : 0, boost = 0;

const { kick } = portal(canvas, (dt) => {
  age += dt;
  boost = Math.max(0, boost - dt * 0.8);
  const [x, y] = pointer(dt);
  label.style.translate = `${x * 6}px ${y * 6}px`;
  return {
    r: (canvas.clientWidth / 2) * (1 - Math.exp(-5 * age) * Math.cos(7 * age)),
    power: age < 1 ? 1 : boost,
    shift: [x * 0.05, y * 0.05],
  };
});

const watcher = new IntersectionObserver((entries) => {
  const version = entries.find((e) => e.isIntersecting)?.target.dataset.version;
  if (!version || version === label.textContent || matchMedia("(max-width: 800px)").matches) return;
  label.textContent = version;
  label.classList.remove("swap");
  void label.offsetWidth; // restart the animation
  label.classList.add("swap");
  boost = 1;
  kick();
}, { rootMargin: "-55% 0px -44.9% 0px" });
document.querySelectorAll("article").forEach((article) => watcher.observe(article));
