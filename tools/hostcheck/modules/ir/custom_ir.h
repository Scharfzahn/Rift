#pragma once
#include "../../globals.h"
struct IRCode { String protocol, address, command, data; uint8_t bits = 32; String name, type; uint16_t frequency = 0; String filepath; };
void sendIRCommand(IRCode *code, bool hideDefaultUI = false);
