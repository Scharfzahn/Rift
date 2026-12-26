# Rift

Custom firmware for the **M5Stack M5StickS3**, the **M5StickC Plus2** and the **LilyGO T-Embed CC1101 / CC1101 Plus**, with its own look: a rotating portal on boot, an orbit-style main menu and a clean, compact UI.

Under the hood Rift combines two firmwares:

- **[Bruce](https://github.com/brucedevices/firmware)**: WiFi, BLE, IR, BadUSB, JS interpreter, file manager, WebUI, …
- **[Momentum S3](https://github.com/s3-hacks/momentum-s3)**: universal remotes, Bad KB, Snake, Dice, Flashlight, …

**[Website](https://scharfzahn.github.io/Rift/)**: try the menu and play Snake in your browser. **[Help](https://scharfzahn.github.io/Rift/help/)**: buttons and fixes for common problems. **[Discord](https://discord.gg/8YehqQ6q3q)**: questions and help. **[Changelog](https://scharfzahn.github.io/Rift/changelog/)**: what changed in each version.

![Boot animation](docs/boot.gif)

## Install

### [Rift flash page](https://scharfzahn.github.io/Rift/flash/) (easiest)

[![Rift flash page](docs/flash-page.png)](https://scharfzahn.github.io/Rift/flash/)

1. Open the page in **Chrome or Edge** on a computer (Firefox and Safari can't flash over USB).
2. Plug the device in via USB. **M5StickS3:** hold the reset button for about 2 seconds until the green LED blinks.
3. Pick your device, press **Flash** and choose its USB port in the browser pop-up.

The page always installs the latest release, checks what it wrote and restarts the device.

> **Note:** Flashing resets saved settings and files, because the image contains firmware **and** file system.

**T-Embed not detected?** Hold BOOT, tap RST, release BOOT, then try again.

### Backup: espboards.dev

If the flash page doesn't work for you, download the file for your device from **[Releases](https://github.com/Scharfzahn/rift/releases/latest)**:

| Device | File |
|---|---|
| M5Stack M5StickS3 | `Rift-M5StickS3.bin` |
| M5Stack M5StickC Plus2 | `Rift-M5StickCPlus2.bin` |
| LilyGO T-Embed CC1101 / CC1101 Plus | `Rift-TEmbed-CC1101.bin` |

1. Open **[espboards.dev/tools/program](https://www.espboards.dev/tools/program/)** in **Chrome or Edge**.
2. Plug the device in as described above, connect and choose its USB port in the browser pop-up.
3. Add the downloaded `.bin` file and set its flash address to **`0x0`**.
4. Start flashing, wait until it's done, then reset the device.

### With esptool

Prefer the command line? Use the same files:

```sh
pip install esptool
esptool.py --chip esp32s3 write_flash 0x0 Rift-M5StickS3.bin       # M5StickS3
esptool.py --chip esp32 write_flash 0x0 Rift-M5StickCPlus2.bin     # M5StickC Plus2
esptool.py --chip esp32s3 write_flash 0x0 Rift-TEmbed-CC1101.bin   # T-Embed CC1101
```

The M5StickS3 needs download mode here too (see step 2 above). The M5StickC Plus2 doesn't, just plug it in.

Going back to Bruce or Momentum works the same way, with their `.bin` file.

### With Launcher

If you install Rift through [Launcher](https://github.com/bmorcelli/Launcher) on a device with an SD card slot (T-Embed CC1101), **Remote → Universal Remotes** may report `IR databases missing`. The databases are part of the file system inside the `.bin`, which may not get installed this way. Put them on the SD card instead:

1. Download **[Rift-SD-Card.zip](https://scharfzahn.github.io/Rift/firmware/Rift-SD-Card.zip)** and unpack it.
2. Copy the folder `RiftIR` to the top level of the SD card, so that `/RiftIR/Universal/tv.ir` exists.
3. Insert the card and restart the device.

## Controls

| | M5StickS3 | M5StickC Plus2 | T-Embed CC1101 |
|---|---|---|---|
| Next | M5 button short | Side button | Turn right |
| Previous | Side button short | Power button | Turn left |
| Select | M5 button long | M5 button | Press the wheel |
| Back | Side button long | Power + side button | Back button |

## Main menu

| Entry | What's inside |
|---|---|
| **Play** | Snake, Dice, Casino, Flashlight |
| **Remote** | Universal remotes, TV-B-Gone, custom IR files, IR read |
| **RF** | Sub-GHz (CC1101), **T-Embed only** |
| **WiFi** | Connect, access point, scans, attacks, Evil Portal, sniffer, … |
| **BLE** | Scan, spam, media commands, sniffer, … |
| **Keys** | BadUSB, USB/BLE keyboard, Bad BLE, clicker, U2F |
| **Files** | File manager, WebUI upload |
| **Scripts** | JavaScript interpreter |
| **Clock** | Clock and timer |
| **Tools** | QR codes, microphone, iButton, … |
| **Modules** | Add-on hardware: RF (M5Sticks), NRF24, LoRa, FM, Ethernet, GPS, RFID, wire tools |
| **Setup** | Display, sound, colours, list layout, font, time, info |

**Universal remotes:** pick a category (TVs, audio, projectors, …) and a command such as `Power`. Rift then sends that command for every device in the database until yours reacts. The IR databases are built into the firmware image, so no SD card is needed (except possibly [with Launcher](#with-launcher)). Upload your own `.ir` files to `/RiftIR/` via **Files → WebUI**.

**Colours:** **Setup → Colors** sets the primary and secondary colour; the boot animation uses them too.

## Building

Rift is not a fork. It's an overlay (`overlay/`) and patches (`patches/`) on top of a pinned Bruce commit (`BRUCE_COMMIT`).

```sh
pip install platformio esptool intelhex requests
./build.sh          # -> dist/Rift-M5StickS3.bin
./build.sh cplus2   # -> dist/Rift-M5StickCPlus2.bin
./build.sh tembed   # -> dist/Rift-TEmbed-CC1101.bin
```

Every push to `main` builds all devices on GitHub Actions and publishes a release. The website with the flash page (`web/`, `web/flash/`) then updates itself with the new files. In a fork, set **Settings → Pages → Source** to **GitHub Actions** once.

## Status

- **M5StickS3:** tested on the device. New and not yet tested on the device with Rift: the IR read fix (`patches/0002-sticks3-ir-receive.patch`, from [Bruce PR 3233](https://github.com/BruceDevices/firmware/pull/3233) by intramov).
- **M5StickC Plus2:** builds, but not yet tested on the device. It has no built-in IR receiver (IR read needs an external module) and no USB HID (BadUSB over cable needs an external module; Bad BLE works on its own).
- **T-Embed CC1101 / Plus:** builds, but not yet tested on the device.

## License & credits

AGPL-3.0, like Bruce (see `LICENSE`).

- **Bruce**: © Bruce developers, AGPL-3.0
- **Momentum S3** (s3-hacks) and **Momentum Firmware** (Next-Flip): GPL-3.0, IR databases in `sd_card/RiftIR/Universal/`
- IR databases originally from Flipper-IRDB

Only use on your own devices or with permission.
