#ifndef HEADLESS_UI_H
#define HEADLESS_UI_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// Kelas Shim untuk menggantikan TFT_eSPI agar tidak error saat di-compile
class HeadlessTFT {
public:
  void init() {}
  void setRotation(int) {}
  void fillScreen(uint16_t) { clearScreen(); }
  void setTextColor(uint16_t, uint16_t) {}
  void setCursor(int16_t, int16_t) {}
  void print(const char* s) { if(s) logLine(s); }
  void print(const String& s) { logLine(s.c_str()); }
  void print(int v) { logLine(String(v).c_str()); }
  void print(float v, int = 2) { logLine(String(v).c_str()); }
  void drawBitmap(int16_t, int16_t, const uint8_t*, int16_t, int16_t, uint16_t) {}
  void drawFastHLine(int16_t, int16_t, int16_t, uint16_t) {}
  void drawFastVLine(int16_t, int16_t, int16_t, uint16_t) {}
  void fillRoundRect(int16_t, int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  void drawRoundRect(int16_t, int16_t, int16_t, int16_t, int16_t, uint16_t) {}
  void setTextFont(uint8_t) {}
  void setTextSize(uint8_t) {}
  void setTextDatum(uint8_t) {}
  int16_t textWidth(const char* s) { return s ? strlen(s) * 6 : 0; }
  int16_t height() { return 240; }
  int16_t width() { return 320; }

  void clearScreen() { screenLinesCount = 0; }
  void logLine(const char* s);
  void addLog(const char* s);

  char screenLines[10][64];
  int screenLinesCount = 0;
  char logBuffer[20][64];
  String currentScreenTitle = "Main Menu";
};

extern HeadlessTFT tft;

void headlessInit();
void headlessLoop();
void headlessUpdateMenuState();
bool headlessGetVirtualButton(int buttonPin);

#endif