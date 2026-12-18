#pragma once
#include "../globals.h"
bool setupSdCard();
struct File { operator bool() const { return false; } bool available() { return false; } String readStringUntil(char) { return ""; } void close() {} };
struct FS { File open(const String &, const char *) { return File(); } bool exists(const String &) { return false; } unsigned totalBytes() { return 0; } unsigned usedBytes() { return 0; } };
extern FS SD;
extern FS LittleFS;
