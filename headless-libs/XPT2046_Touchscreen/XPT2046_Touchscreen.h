#pragma once
// XPT2046_Touchscreen.h — HEADLESS drop-in replacement library.
//
// Same class/struct names and method surface Touchscreen.cpp actually
// calls (constructor, begin, setRotation, tirqTouched, touched, getPoint).
// Reads from the SAME HeadlessCore virtual-touch queue the TFT_eSPI shim
// uses, so it doesn't matter whether a board compiles the
// TOUCH_SHARES_TFT_SPI path or this dedicated-bus path — both resolve to
// whatever the Web UI / serial CLI last tapped.
//
// INSTALL: replaces the real XPT2046_Touchscreen library in your HEADLESS
// build only. Not built or compiled here — see the status note in chat.

#include <Arduino.h>
#include <SPI.h>
#include "HeadlessCore.h"

struct TS_Point {
  int16_t x, y, z;
  TS_Point() : x(0), y(0), z(0) {}
  TS_Point(int16_t x_, int16_t y_, int16_t z_) : x(x_), y(y_), z(z_) {}
};

class XPT2046_Touchscreen {
 public:
  XPT2046_Touchscreen(uint8_t cs, uint8_t irq = 255) { (void)cs; (void)irq; }

  void begin() { headless.log("[touch] init (headless — no XPT2046 attached)"); }
  void begin(SPIClass&) { begin(); }
  void setRotation(uint8_t) {}

  // Real library distinguishes "IRQ says a touch is waiting" from "confirmed
  // by reading the ADC"; headless has no IRQ line, so both just check the
  // same virtual-touch sample.
  bool tirqTouched() { return touched(); }
  bool touched() {
    int16_t x, y;
    return headless.peekTouch(x, y);
  }

  TS_Point getPoint() {
    int16_t x = 0, y = 0;
    bool ok = headless.peekTouch(x, y);
    return TS_Point(x, y, ok ? 4095 : 0);
  }
};
