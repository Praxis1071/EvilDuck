#pragma once
#include <Arduino.h>

namespace attackmode {
  void begin();
  bool hidEnabled();
  void setHid(bool on);
  void setOff();
  void setHidOnly();
  bool applyFromString(const String &modes);
}
