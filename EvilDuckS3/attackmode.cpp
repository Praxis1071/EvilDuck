#include "attackmode.h"

static bool hidOn = true;

namespace attackmode {
void begin() { hidOn = true; }
bool hidEnabled() { return hidOn; }
void setHid(bool on) { hidOn = on; }
void setOff() { hidOn = false; }
void setHidOnly() { hidOn = true; }
bool applyFromString(const String &modes) {
  String mode = modes;
  mode.toUpperCase();
  if (mode.indexOf("OFF") >= 0) {
    setOff();
    return true;
  }
  if (mode.indexOf("STORAGE") >= 0 || mode.indexOf("MSC") >= 0 ||
      mode.indexOf("DISK") >= 0) {
    return false;
  }
  if (mode.indexOf("HID") >= 0 || mode.indexOf("KEYBOARD") >= 0 ||
      !mode.length()) {
    hidOn = true;
    return true;
  }
  return false;
}
}
