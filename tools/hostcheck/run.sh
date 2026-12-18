#!/bin/sh
# Type-checks the Rift sources on a PC against small Arduino stubs (does not build the firmware).
cd "$(dirname "$0")" || exit 1
g++ -std=gnu++17 -DUSB_as_HID=1 -fsyntax-only -Wall -Wextra -Wno-unused-parameter -I. -I../../overlay/src hostcheck.cpp && echo "hostcheck OK"
