#pragma once
// TFT_eSPI.h — HEADLESS drop-in replacement library.
//
// This is NOT Bodmer's real TFT_eSPI library. It exposes the same class
// name, constructor, and the exact set of methods ESP32-DIV's own source
// calls (verified against the real .cpp/.ino files — see the audit), so
// none of wifi.cpp / bluetooth.cpp / subghz.cpp / ir.cpp / rfid.cpp /
// gps.cpp / ducky.cpp / utils.cpp / KeyboardUI.cpp / the main .ino need a
// single line changed. Every draw call is mirrored into HeadlessCore
// instead of being pushed over SPI to a physical panel.
//
// INSTALL: this folder replaces the real TFT_eSPI library ONLY in your
// HEADLESS build (a separate Arduino libraries folder / PlatformIO
// lib_dir you switch to). Keep the real TFT_eSPI + your User_Setup *.h
// for a normal build with the screen attached.
//
// Not built or compiled here — see the status note in chat.

#include <Arduino.h>
#include "HeadlessCore.h"

#define TFT_WIDTH  HEADLESS_SCREEN_W
#define TFT_HEIGHT HEADLESS_SCREEN_H

// Colours (RGB565). These never reach real hardware, so the only
// requirement is that they're distinct — they do not need to match the
// real library's exact values.
#define TFT_BLACK       0x0000
#define TFT_WHITE       0xFFFF
#define TFT_RED         0xF800
#define TFT_GREEN       0x07E0
#define TFT_CYAN        0x07FF
#define TFT_DARKBLUE    0x0010
#define TFT_GRAY        0x8410
#define TFT_GREENYELLOW 0xAFE5
#define TFT_LIGHTBLUE   0xB69F
#define TFT_ORANGE      0xFD20
#define TFT_YELLOW      0xFFE0
// If the build errors on an undefined TFT_* colour, add it here following
// the same pattern — any distinct 16-bit value works.

// Raw ILI9341 register command bytes, only ever passed into writecommand()
// (a no-op below — no real panel to send them to). Values just need to
// exist and be distinct from each other; they're never interpreted.
#define ILI9341_VSCRSADD 0x37
#define ILI9341_VSCRDEF  0x33
// If the build errors on another undefined ILI9341_* command, add it here
// the same way.

// Text datum constants — own numbering, only needs to be internally
// consistent (nothing links against the real library's values).
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8

class TFT_eSPI : public Print {
 public:
  TFT_eSPI() {}

  // ---- lifecycle ------------------------------------------------------
  void init() { headless.log("[tft] init (headless — no panel attached)"); }
  void setRotation(uint8_t r) { _rotation = r; }
  int16_t width()  const { return (_rotation & 1) ? TFT_HEIGHT : TFT_WIDTH; }
  int16_t height() const { return (_rotation & 1) ? TFT_WIDTH  : TFT_HEIGHT; }
  void startWrite() {}
  void endWrite()   {}

  // ---- shape primitives (mirrored as rect marks) ----------------------
  void fillScreen(uint32_t color)      { (void)color; flushPrintBuffer(); headless.beginFrame(); }
  void drawPixel(int32_t x, int32_t y, uint32_t color) { (void)color; headless.addRect(x, y, 1, 1); }
  void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t color) { (void)color; headless.addRect(x, y, w, 1); }
  void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t color) { (void)color; headless.addRect(x, y, 1, h); }
  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    (void)color;
    headless.addRect(min(x0, x1), min(y0, y1), abs(x1 - x0) + 1, abs(y1 - y0) + 1);
  }
  void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)     { (void)color; headless.addRect(x, y, w, h); }
  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)     { (void)color; headless.addRect(x, y, w, h); }
  void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) { (void)r; (void)c; headless.addRect(x, y, w, h); }
  void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) { (void)r; (void)c; headless.addRect(x, y, w, h); }
  void drawCircle(int32_t x, int32_t y, int32_t r, uint32_t color) { (void)color; headless.addRect(x - r, y - r, 2 * r, 2 * r); }
  void fillCircle(int32_t x, int32_t y, int32_t r, uint32_t color) { (void)color; headless.addRect(x - r, y - r, 2 * r, 2 * r); }
  void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color) {
    (void)color;
    int32_t minX = min(x0, min(x1, x2)), maxX = max(x0, max(x1, x2));
    int32_t minY = min(y0, min(y1, y2)), maxY = max(y0, max(y1, y2));
    headless.addRect(minX, minY, maxX - minX + 1, maxY - minY + 1);
  }
  void drawBitmap(int32_t x, int32_t y, const uint8_t* bitmap, int32_t w, int32_t h, uint32_t color) {
    (void)bitmap; (void)color;
    headless.addRect(x, y, w, h);  // icon footprint only — pixels never rendered
  }

  // ---- text -------------------------------------------------------------
  void setCursor(int32_t x, int32_t y) { flushPrintBuffer(); _cx = x; _cy = y; }
  void setTextColor(uint32_t fg)                  { _fg = fg; }
  void setTextColor(uint32_t fg, uint32_t bg)     { _fg = fg; _bg = bg; }
  void setTextDatum(uint8_t d) { _datum = d; }
  void setTextFont(uint8_t f)  { _font = f; }
  void setTextSize(uint8_t s)  { _size = s ? s : 1; }
  void setTextWrap(bool wrapX, bool wrapY = true) { (void)wrapX; (void)wrapY; }

  // Rough estimate only — good enough for web/serial layout, nothing is
  // actually rasterised, so pixel-perfect font metrics don't matter here.
  int16_t textWidth(const String& s) { return s.length() * 6 * _size; }
  int16_t textWidth(const char* s)   { return textWidth(String(s)); }
  int16_t textWidth(const String& s, uint8_t font) { (void)font; return textWidth(s); }
  int16_t textWidth(const char* s, uint8_t font)   { (void)font; return textWidth(String(s)); }

  int16_t drawString(const String& s, int32_t x, int32_t y, uint8_t font = 1) {
    (void)font;
    flushPrintBuffer();
    headless.addText(x, y, s.c_str());
    return s.length() * 6 * _size;
  }
  int16_t drawString(const char* s, int32_t x, int32_t y, uint8_t font = 1) { return drawString(String(s), x, y, font); }
  int16_t drawCentreString(const String& s, int32_t x, int32_t y, uint8_t font = 1) {
    // Anchor kept as given (x = centre per the original call) — exact
    // pixel centring doesn't matter since nothing is rasterised; the web
    // mirror centres the label inside its rect visually instead.
    return drawString(s, x, y, font);
  }
  int16_t drawCentreString(const char* s, int32_t x, int32_t y, uint8_t font = 1) { return drawCentreString(String(s), x, y, font); }
  int16_t drawNumber(long num, int32_t x, int32_t y, uint8_t font = 1) { return drawString(String(num), x, y, font); }
  int16_t drawChar(uint16_t uniCode, int32_t x, int32_t y, uint8_t font = 1) {
    char buf[2] = { (char)uniCode, 0 };
    return drawString(buf, x, y, font);
  }

  // Arduino Print backend — gives print()/println() for free, and printf()
  // too on cores (incl. arduino-esp32) whose Print class adds it.
  size_t write(uint8_t c) override;
  size_t write(const uint8_t* buf, size_t n) override {
    size_t w = 0;
    for (size_t i = 0; i < n; i++) w += write(buf[i]);
    return w;
  }

  // ---- low-level register pokes (hardware vertical-scroll, utils.cpp) --
  // No physical panel to scroll — safe no-ops.
  void writecommand(uint8_t) {}
  void writedata(uint8_t) {}

  // ---- touch passthrough --------------------------------------------
  // Only reached on boards built with TOUCH_SHARES_TFT_SPI (CYD / V1).
  // Backed by the SAME virtual touch queue the XPT2046_Touchscreen shim
  // reads from, via Touchscreen.cpp's existing call sites — unchanged.
  uint16_t getTouchRawZ();
  bool     getTouchRaw(uint16_t* x, uint16_t* y);

 private:
  uint8_t  _rotation = 0, _datum = TL_DATUM, _font = 1, _size = 1;
  uint32_t _fg = TFT_WHITE, _bg = TFT_BLACK;
  int32_t  _cx = 0, _cy = 0;
  String   _printBuf;

  void flushPrintBuffer() {
    if (_printBuf.length()) {
      headless.addText(_cx, _cy, _printBuf.c_str());
      _printBuf = "";
    }
  }
};

// ---------------------------------------------------------------------------
// TFT_eSprite — gps.cpp draws onto this via a template function
// (renderPanelGx<Gfx>) shared with the main `tft` object, so it needs the
// SAME drawing/text method surface as TFT_eSPI. Simplest, most future-proof
// way to guarantee that: inherit the whole thing — there's no real pixel
// buffer underneath either way, so nothing is lost by sharing the
// implementation, and any primitive the template calls on `g` that TFT_eSPI
// already supports works here automatically.
// ---------------------------------------------------------------------------
class TFT_eSprite : public TFT_eSPI {
 public:
  explicit TFT_eSprite(TFT_eSPI* parent) : _parent(parent) {}
  void setColorDepth(uint8_t) {}
  bool createSprite(int16_t w, int16_t h) { _w = w; _h = h; _created = true; return true; }
  void deleteSprite() { _created = false; }
  int16_t width()  const { return _w; }   // hides TFT_eSPI::width() on purpose — see note above
  int16_t height() const { return _h; }
  void pushSprite(int32_t x, int32_t y) { headless.addRect(x, y, _w, _h); }

 private:
  TFT_eSPI* _parent;
  int16_t _w = 0, _h = 0;
  bool _created = false;
};
