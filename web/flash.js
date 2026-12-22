import { ESPLoader, Transport } from "./vendor/esptool-js-0.7.1.js";

// flashSize guards against picking the wrong device: the two differ in flash size.
const DEVICES = {
  sticks3: {
    name: "M5StickS3",
    file: "Rift-M5StickS3.bin",
    flashSize: "8MB",
    hint: "Plug it in and hold the reset button for about 2 seconds until the green LED blinks.",
    retry: "Hold the reset button for about 2 seconds until the green LED blinks, then flash again.",
  },
  tembed: {
    name: "T-Embed CC1101",
    file: "Rift-TEmbed-CC1101.bin",
    flashSize: "16MB",
    hint: "Just plug it in. Heads-up: this build hasn't been tested on a real T-Embed yet.",
    retry: "Hold BOOT, tap RST, release BOOT, then flash again.",
  },
};
const ERASES = "Flashing erases saved settings and files.";

const $ = (id) => document.getElementById(id);
const body = document.body, button = $("flash"), fieldset = $("devices");

// An error whose message is meant for the user as is.
class UserError extends Error {}

const release = fetch("firmware/latest.json", { cache: "no-cache" }).then((r) => {
  if (!r.ok) throw new Error(`latest.json: HTTP ${r.status}`);
  return r.json();
});
release.then(
  ({ tag, date }) => {
    const day = new Date(date).toLocaleDateString("en-GB", { day: "numeric", month: "short", year: "numeric" });
    $("release").textContent = `Latest release: ${day}`;
    $("release").title = tag;
  },
  (e) => console.error(e),
);

function setState(state, message, label = "Flash") {
  body.dataset.state = state;
  if (message) $("status").textContent = message;
  button.textContent = label;
  button.disabled = fieldset.disabled = state === "busy";
}

function setProgress(fraction) {
  $("percent").textContent = Math.floor(fraction * 100);
  $("ring").style.strokeDasharray = fraction < 1 ? `${fraction * 100} 100` : "none";
}

async function download(device) {
  const { tag, files } = await release;
  const response = await fetch(`firmware/${device.file}?v=${encodeURIComponent(tag)}`);
  if (!response.ok) throw new Error(`${device.file}: HTTP ${response.status}`);
  const data = new Uint8Array(await response.arrayBuffer());
  // Never write a truncated file or an error page to the device.
  if (data.length !== files[device.file] || data[0] !== 0xe9) throw new Error(`${device.file}: damaged download`);
  return data;
}

// Restart into the new firmware. The RTC watchdog also gets the chip out of a manually entered
// download mode, which a plain reset over USB does not. Same sequence as esptool.py for the S3.
async function restart(loader) {
  try {
    await loader.writeReg(0x6000812c, 0, 1); // clear "force download boot"
    await loader.writeReg(0x600080b0, 0x50d83aa1); // unlock watchdog
    await loader.writeReg(0x6000809c, 2000); // timeout
    await loader.writeReg(0x60008098, ((1 << 31) | (5 << 28) | (1 << 8) | 2) >>> 0); // enable
    await loader.writeReg(0x600080b0, 0); // lock
  } catch (e) {
    console.warn("restart:", e); // the chip may already be gone; the firmware is written either way
  }
}

async function flash(device) {
  let port;
  try {
    // Every ESP32-S3 in download mode reports Espressif's USB vendor ID.
    port = await navigator.serial.requestPort({ filters: [{ usbVendorId: 0x303a }] });
  } catch (e) {
    if (e.name !== "NotFoundError") throw e;
    return setState("idle", `No device selected. Not in the list? ${device.retry}`);
  }

  setProgress(0);
  setState("busy", "Downloading the latest release…", "Flashing…");
  const wakeLock = await navigator.wakeLock?.request("screen").catch(() => null);
  const transport = new Transport(port);
  try {
    const data = await download(device).catch((e) => {
      console.error(e);
      throw new UserError("Couldn't download the firmware. Check your connection, reload the page and try again.");
    });

    setState("busy", `Connecting to your ${device.name}…`, "Flashing…");
    const log = (s) => console.debug(s);
    const loader = new ESPLoader({
      transport,
      baudrate: 115200, // both devices use native USB, where the baud rate has no effect
      romBaudrate: 115200,
      terminal: { clean() {}, write: log, writeLine: log },
    });
    await loader.main();
    if (loader.chip.CHIP_NAME !== "ESP32-S3" || (await loader.detectFlashSize()) !== device.flashSize) {
      throw new UserError(`This doesn't look like a ${device.name}. Nothing was written. Check your selection.`);
    }

    setState("busy", "Writing. Keep the device plugged in and this tab open.", "Flashing…");
    await new Promise((r) => setTimeout(r, 50)); // paint before compressing blocks the page
    await loader.writeFlash({
      fileArray: [{ data, address: 0 }],
      flashMode: "keep",
      flashFreq: "keep",
      flashSize: "keep",
      eraseAll: false,
      compress: true,
      calculateMD5Hash: (image) => SparkMD5.ArrayBuffer.hash(image),
      reportProgress(_, written, total) {
        setProgress(written / total);
        if (written === total) $("status").textContent = "Verifying…";
      },
    });
    await restart(loader);
    setProgress(1);
    setState("done", "Done. Rift is starting. If the screen stays dark, press reset once.", "Flash again");
  } finally {
    await transport.disconnect().catch(() => {});
    await wakeLock?.release().catch(() => {});
  }
}

fieldset.addEventListener("change", (e) => {
  body.dataset.device = e.target.value;
  setState("idle", `${DEVICES[e.target.value].hint} ${ERASES}`);
});

$("form").addEventListener("submit", async (e) => {
  e.preventDefault();
  const device = DEVICES[body.dataset.device];
  if (!device || body.dataset.state === "busy") return;
  try {
    await flash(device);
  } catch (err) {
    console.error(err);
    setState("error", err instanceof UserError ? err.message : `That didn't work. ${device.retry}`, "Try again");
  }
});

addEventListener("beforeunload", (e) => {
  if (body.dataset.state === "busy") e.preventDefault();
});

if (!("serial" in navigator)) {
  setState("unsupported", "This browser can't flash over USB. Open this page in Chrome or Edge on a computer.");
  button.disabled = fieldset.disabled = true;
}
