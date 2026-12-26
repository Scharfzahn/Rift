// Remembers where a link was clicked, so the next page can open from there (style.css, "Changing pages").
// Loaded without defer: the position has to be set before the first paint.
{
  const at = sessionStorage.getItem("rift-click")?.split(",");
  sessionStorage.removeItem("rift-click");
  if (at) {
    document.documentElement.style.setProperty("--x", at[0]);
    document.documentElement.style.setProperty("--y", at[1]);
  }
  addEventListener("click", (e) => {
    if (!e.target.closest("a") || !e.clientX) return; // keyboard: open from the middle
    const x = `${e.clientX}px`, y = `${e.clientY}px`;
    sessionStorage.setItem("rift-click", `${x},${y}`);
    document.documentElement.style.setProperty("--x", x);
    document.documentElement.style.setProperty("--y", y);
  });
}
