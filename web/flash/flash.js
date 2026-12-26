import { ESPLoader, Transport } from "../vendor/esptool-js-0.7.1.js";

// chip and flashSize guard against picking the wrong device: no two devices share both.
// usb: vendor ID of the port. image: where the firmware header (0xe9) sits in the .bin.
const DEVICES = {
  sticks3: {
    name: "M5StickS3",
    file: "Rift-M5StickS3.bin",
    chip: "ESP32-S3",
    flashSize: "8MB",
    usb: 0x303a,
    baud: 115200, // native USB: the baud rate has no effect
    image: 0,
    hint: "Plug it in and hold the reset button for about 2 seconds until the green LED blinks.",
    retry: "Hold the reset button for about 2 seconds until the green LED blinks, then flash again.",
    dark: "press reset once",
  },
  cplus2: {
    name: "M5StickC Plus2",
    file: "Rift-M5StickCPlus2.bin",
    chip: "ESP32",
    flashSize: "8MB",
    usb: 0x1a86, // CH9102 USB-serial chip
    baud: 460800, // esptool-js falls back to 115200 if this doesn't work
    image: 0x1000,
    hint: "Just plug it in. Heads-up: this build hasn't been tested on a real Plus2 yet.",
    missing: "Try another USB cable (some only charge) or install the CH9102 driver from M5Stack.",
    retry: "Unplug it, plug it back in, then flash again.",
    dark: "press the power button",
  },
  tembed: {
    name: "T-Embed CC1101",
    file: "Rift-TEmbed-CC1101.bin",
    chip: "ESP32-S3",
    flashSize: "16MB",
    usb: 0x303a,
    baud: 115200,
    image: 0,
    hint: "Just plug it in. Also fits the CC1101 Plus. Heads-up: this build hasn't been tested on a real T-Embed yet.",
    retry: "Hold BOOT, tap RST, release BOOT, then flash again.",
    dark: "press reset once",
  },
};
const ERASES = "Flashing erases saved settings and files.";

const $ = (id) => document.getElementById(id);
const body = document.body, button = $("flash"), fieldset = $("devices");

// An error whose message is meant for the user as is.
class UserError extends Error {}

const release = fetch("../firmware/latest.json", { cache: "no-cache" }).then((r) => {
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
  const response = await fetch(`../firmware/${device.file}?v=${encodeURIComponent(tag)}`);
  if (!response.ok) throw new Error(`${device.file}: HTTP ${response.status}`);
  const data = new Uint8Array(await response.arrayBuffer());
  // Never write a truncated file or an error page to the device.
  if (data.length !== files[device.file] || data[device.image] !== 0xe9) throw new Error(`${device.file}: damaged download`);
  return data;
}

// Restart into the new firmware. The ESP32 has a real reset line. On the S3, the RTC watchdog also gets the chip out of a manually entered
// download mode, which a plain reset over USB does not. Same sequence as esptool.py for the S3.
async function restart(loader, device) {
  try {
    if (device.chip === "ESP32") return await loader.after("custom_reset", false, "D0|R1|W100|R0");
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
    port = await navigator.serial.requestPort({ filters: [{ usbVendorId: device.usb }] });
  } catch (e) {
    if (e.name !== "NotFoundError") throw e;
    return setState("idle", `No device selected. Not in the list? ${device.missing ?? device.retry}`);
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
      baudrate: device.baud,
      romBaudrate: 115200,
      terminal: { clean() {}, write: log, writeLine: log },
    });
    await loader.main();
    if (loader.chip.CHIP_NAME !== device.chip || (await loader.detectFlashSize()) !== device.flashSize) {
      throw new UserError(`This doesn't look like the ${device.name}. Nothing was written. Check your selection.`);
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
    await restart(loader, device);
    setProgress(1);
    setState("done", `Done. Rift is starting. If the screen stays dark, ${device.dark}.`, "Flash again");
  } finally {
    await transport.disconnect().catch(() => {});
    await wakeLock?.release().catch(() => {});
  }
}

function choose(id) {
  body.dataset.device = id;
  $("help").href = `../help/?device=${id}`;
  setState("idle", `${DEVICES[id].hint} ${ERASES}`);
}
fieldset.addEventListener("change", (e) => choose(e.target.value));

// The device cards on the home page link here with ?device=…
const preset = new URLSearchParams(location.search).get("device");
if (Object.hasOwn(DEVICES, preset)) {
  fieldset.querySelector(`[value=${preset}]`).checked = true;
  choose(preset);
}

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
