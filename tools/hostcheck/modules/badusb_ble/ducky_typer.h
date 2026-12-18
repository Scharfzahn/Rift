#pragma once
struct HIDDev {};
extern HIDDev hid_usb, hid_ble;
void ducky_setup(HIDDev &, bool);
void ducky_keyboard(HIDDev &, bool);
