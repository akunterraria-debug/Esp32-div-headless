#include "HeadlessCore.h"

HeadlessState headless;

void HeadlessState::beginFrame() {
  _markCount = 0;
  _frameId++;
}

void HeadlessState::addText(int16_t x, int16_t y, const char* s) {
  if (!s || !s[0]) return;
  if (_markCount >= HC_MAX_MARKS) return;  // frame full — drop silently, never crash
  HcMark& m = _marks[_markCount++];
  m.kind = HC_MARK_TEXT;
  m.x = x; m.y = y; m.w = 0; m.h = 0;
  strncpy(m.text, s, HC_LINE_LEN - 1);
  m.text[HC_LINE_LEN - 1] = 0;
}

void HeadlessState::addRect(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (_markCount >= HC_MAX_MARKS) return;
  HcMark& m = _marks[_markCount++];
  m.kind = HC_MARK_RECT;
  m.x = x; m.y = y; m.w = w; m.h = h;
  m.text[0] = 0;
}

void HeadlessState::log(const String& line) {
  size_t slot = (_logHead + _logCount) % HC_MAX_LOGLINES;
  if (_logCount < HC_MAX_LOGLINES) {
    _logCount++;
  } else {
    slot = _logHead;                      // ring is full — overwrite oldest
    _logHead = (_logHead + 1) % HC_MAX_LOGLINES;
  }
  strncpy(_logLines[slot], line.c_str(), HC_LINE_LEN - 1);
  _logLines[slot][HC_LINE_LEN - 1] = 0;
}

const char* HeadlessState::logLine(size_t i) const {
  if (i >= _logCount) return "";
  return _logLines[(_logHead + i) % HC_MAX_LOGLINES];
}

void HeadlessState::pushTouch(int16_t x, int16_t y, bool down) {
  if (down) {
    _touchX = x; _touchY = y;
    _touchActive = true;
    _touchLastMs = millis();
  } else {
    _touchActive = false;
  }
}

bool HeadlessState::peekTouch(int16_t& x, int16_t& y) const {
  if (!_touchActive) return false;
  if (millis() - _touchLastMs > TOUCH_AUTO_RELEASE_MS) return false;  // safety net
  x = _touchX; y = _touchY;
  return true;
}
