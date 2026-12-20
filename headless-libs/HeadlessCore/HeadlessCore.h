#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// HeadlessCore — shared state between the TFT_eSPI / XPT2046_Touchscreen
// shim libraries and the project's own Headless.cpp (Wi-Fi AP + web UI +
// USB serial CLI).
//
// Nothing in here talks to real display/touch hardware. It remembers what
// the firmware WOULD have drawn this frame (as a list of positioned
// text/rect "marks") and lets the web UI / serial CLI feed back synthetic
// touch points at exact screen coordinates, so every existing menu's
// hit-testing code (FeatureUI::hit, isTouchNavSlotDown, etc.) keeps working
// completely untouched — it just receives coordinates that came from a web
// tap or a serial command instead of a finger on glass.
// ---------------------------------------------------------------------------

#ifndef HEADLESS_SCREEN_W
#define HEADLESS_SCREEN_W 240
#endif
#ifndef HEADLESS_SCREEN_H
#define HEADLESS_SCREEN_H 320
#endif

#define HC_MAX_MARKS    160   // text/rect marks remembered for the current frame
#define HC_MAX_LOGLINES 40    // scrolling event/log ring buffer
#define HC_LINE_LEN     80

enum HcMarkKind : uint8_t {
  HC_MARK_TEXT = 0,  // a drawString/drawCentreString/print-family write
  HC_MARK_RECT = 1   // fillRect/drawRect/fillRoundRect/drawRoundRect (candidate tap target)
};

struct HcMark {
  HcMarkKind kind;
  int16_t    x, y, w, h;
  char       text[HC_LINE_LEN];
};

class HeadlessState {
 public:
  // ---------------- output: what the screen would show ----------------
  void beginFrame();                                  // called on fillScreen()
  void addText(int16_t x, int16_t y, const char* s);
  void addRect(int16_t x, int16_t y, int16_t w, int16_t h);
  void log(const String& line);                       // event/log ring buffer

  size_t        markCount() const { return _markCount; }
  const HcMark& mark(size_t i) const { return _marks[i]; }

  size_t      logCount() const { return _logCount; }
  const char* logLine(size_t i) const;                // 0 = oldest kept

  uint32_t frameId() const { return _frameId; }        // bumps every fillScreen()
  uint32_t uptimeSeconds() const { return millis() / 1000; }

  // ---------------- input: synthetic touch from Web/Serial -------------
  // down=true (re)asserts a press at x,y — call it once for a quick tap,
  // or repeatedly (e.g. every web "still held" ping) for a press-and-hold.
  // down=false releases it immediately. A press no one explicitly releases
  // auto-expires after TOUCH_AUTO_RELEASE_MS so a lost web connection can
  // never leave a button stuck "down".
  void pushTouch(int16_t x, int16_t y, bool down);
  bool peekTouch(int16_t& x, int16_t& y) const;   // non-destructive; same sample until released/expired

 private:
  static const uint32_t TOUCH_AUTO_RELEASE_MS = 2000;

  HcMark   _marks[HC_MAX_MARKS];
  size_t   _markCount = 0;
  uint32_t _frameId = 0;

  char   _logLines[HC_MAX_LOGLINES][HC_LINE_LEN];
  size_t _logHead = 0, _logCount = 0;

  int16_t  _touchX = 0, _touchY = 0;
  bool     _touchActive = false;
  uint32_t _touchLastMs = 0;
};

extern HeadlessState headless;
