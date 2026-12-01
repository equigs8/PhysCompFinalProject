#pragma once

#include <Arduino.h>
#include "sdk/Console.h"

/**
 * @brief Full Settings Menu controller with theme-adaptive UI and sub-pages:
 *        Sound & Volume, Display Theme & Accent, Hardware Input Test, About & QR Code.
 */
class SettingsMenu {
public:
  void enter(sdk::Console& console);
  void update(sdk::Console& console);
  bool exitRequested() const { return exitRequested_; }

private:
  enum Page : uint8_t {
    PAGE_MAIN = 0,
    PAGE_SOUND,
    PAGE_THEME,
    PAGE_HARDWARE,
    PAGE_ABOUT
  };

  Page page_ = PAGE_MAIN;
  int mainSel_ = 0;
  int soundSel_ = 0;
  int themeSel_ = 0;
  bool exitRequested_ = false;

  // Sound test visual feedback
  unsigned long testFlashUntilMs_ = 0;
  bool testFlashActive_ = false;

  // Live potentiometer state (shared by Sound & Hardware Test pages)
  int lastPotRaw_ = -1;
  unsigned long lastPotPollMs_ = 0;

  // Hardware test live button state & hold-B-to-exit timer
  bool lastBtnState_[sdk::BTN_COUNT] = {};
  const char* lastPressedLabel_ = "NONE";
  unsigned long holdBStartMs_ = 0;
  int lastHoldBBarW_ = 0;

  // Shared drawing helpers
  void drawHeader(Adafruit_ILI9341& tft, const char* title, const char* rightBadge = nullptr, bool showGear = false);
  void drawFooter(Adafruit_ILI9341& tft, const char* text);

  // Page 0: Main list
  void drawMainPage(Adafruit_ILI9341& tft);
  void drawMainRow(Adafruit_ILI9341& tft, int idx, bool selected);
  void updateMainPage(sdk::Console& console);

  // Page 1: Sound & Volume
  void drawSoundPage(Adafruit_ILI9341& tft);
  void drawSoundRow(Adafruit_ILI9341& tft, int idx, bool selected);
  void drawSoundPotCard(Adafruit_ILI9341& tft, int rawVal);
  void updateSoundPage(sdk::Console& console);

  // Page 2: Display Theme & Accent
  void drawThemePage(Adafruit_ILI9341& tft);
  void drawThemeModeRow(Adafruit_ILI9341& tft, bool selected);
  void drawThemeAccentRow(Adafruit_ILI9341& tft, bool selected);
  void drawThemePreview(Adafruit_ILI9341& tft);
  void updateThemePage(sdk::Console& console);

  // Page 3: Hardware Input Test
  void drawHardwarePage(Adafruit_ILI9341& tft);
  void drawHardwareButton(Adafruit_ILI9341& tft, sdk::Button btn, bool active);
  void drawHardwareLastLabel(Adafruit_ILI9341& tft);
  void drawHardwareHoldBBar(Adafruit_ILI9341& tft, int fillW);
  void drawHardwarePotCard(Adafruit_ILI9341& tft, int rawVal);
  void updateHardwarePage(sdk::Console& console);

  // Page 4: About & QR Code
  void drawAboutPage(Adafruit_ILI9341& tft);
  void updateAboutPage(sdk::Console& console);
};
