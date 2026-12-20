#include "TFT_eSPI.h"

size_t TFT_eSPI::write(uint8_t c) {
  if (c == '\n') {
    flushPrintBuffer();
  } else {
    _printBuf += (char)c;
  }
  return 1;
}

// Shared virtual touch, backing both this path (TOUCH_SHARES_TFT_SPI boards:
// CYD / V1) and the XPT2046_Touchscreen shim (dedicated-bus boards: V2).
// Touchscreen.cpp's readSharedTouchSample() calls getTouchRawZ() first to
// check the pressure threshold, then getTouchRaw() for the coordinates —
// both reads must see the SAME sample, hence a non-destructive peek rather
// than a one-shot pop.
uint16_t TFT_eSPI::getTouchRawZ() {
  int16_t x = 0, y = 0;
  return headless.peekTouch(x, y) ? 4095 : 0;  // any value >= zThresh (max ~500) signals "pressed"
}

bool TFT_eSPI::getTouchRaw(uint16_t* x, uint16_t* y) {
  int16_t rx = 0, ry = 0;
  bool ok = headless.peekTouch(rx, ry);
  if (x) *x = ok ? (uint16_t)rx : 0;
  if (y) *y = ok ? (uint16_t)ry : 0;
  return ok;
}
