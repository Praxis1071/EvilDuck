#include "attackmode.h"
#include "script_log.h"

static bool hidOn = true;

namespace attackmode {
void begin() { hidOn = true; }
bool hidEnabled() { return hidOn; }
bool storageEnabled() { return false; }
void setHid(bool on) { hidOn = on; }
void setStorage(bool on) {
  (void)on;
  script_log::warn("USB Mass Storage is not included in this SPIFFS-only build");
}
void setOff() { hidOn = false; }
void setHidOnly() { hidOn = true; }
void setStorageOnly() {
  hidOn = false;
  script_log::warn("Storage-only mode is unavailable");
}
void setHidStorage() {
  hidOn = true;
  script_log::warn("USB Mass Storage is not included in this build");
}
bool applyFromString(const String &modes) {
  String mode = modes;
  mode.toUpperCase();
  if (mode.indexOf("OFF") >= 0) { setOff(); return true; }
  if (mode.indexOf("STORAGE") >= 0 || mode.indexOf("MSC") >= 0 ||
      mode.indexOf("DISK") >= 0) {
    if (mode.indexOf("HID") >= 0 || mode.indexOf("KEYBOARD") >= 0) hidOn = true;
    script_log::warn("USB Mass Storage command ignored; HID remains available");
    return true;
  }
  if (mode.indexOf("HID") >= 0 || mode.indexOf("KEYBOARD") >= 0 || !mode.length()) {
    hidOn = true;
    return true;
  }
  return false;
}
}
