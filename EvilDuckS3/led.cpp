#include <Arduino.h>
#include "led.h"
#include "config.h"

#if LED_ENABLED
namespace led {

void begin() {
  neopixelWrite(LED_PIN, 0, 0, 0);
}

void setColor(int r, int g, int b) {
  r = constrain(r, 0, 255) * LED_BRIGHTNESS / 255;
  g = constrain(g, 0, 255) * LED_BRIGHTNESS / 255;
  b = constrain(b, 0, 255) * LED_BRIGHTNESS / 255;
  neopixelWrite(LED_PIN, static_cast<uint8_t>(r),
                static_cast<uint8_t>(g), static_cast<uint8_t>(b));
}

bool enabled() { return true; }

}
#else
namespace led {
void begin() {}
void setColor(int, int, int) {}
bool enabled() { return false; }
}
#endif
