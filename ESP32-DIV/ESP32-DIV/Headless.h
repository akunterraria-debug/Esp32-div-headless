#pragma once
// Headless.h — project file (goes in ESP32-DIV/ESP32-DIV/, next to the
// .ino — NOT a library). Wires HeadlessCore's captured screen state +
// virtual touch queue to a Wi-Fi AP web UI and a USB serial CLI.
//
// THE ONLY EDIT NEEDED IN ESP32-DIV.ino:
//   1) add near the top, with the other #includes:
//        #include "Headless.h"
//   2) add as the LAST line inside setup():
//        headlessSetup();
//   3) add as the FIRST line inside loop():
//        headlessLoop();
//
// Delete HeadlessUI.cpp / HeadlessUI.h from the sketch folder first — they
// define their own `tft` global (a different, incompatible type) which
// will fight with the one TFT_eSPI.h (the shim) already defines, and they
// were never actually called from setup()/loop() anyway.

void headlessSetup();
void headlessLoop();
