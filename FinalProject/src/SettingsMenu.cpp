#include "SettingsMenu.h"
#include "sdk/BoardConfig.h"
#include "sdk/GameRegistry.h"
#include "sdk/Settings.h"
#include "qrCode.h"

#include <stdio.h>
#include <string.h>

namespace {

static const unsigned char PROGMEM SETTINGS_GEAR_BITS[] = {
  0x03,0xc0,0x12,0x48,0x2c,0x34,0x40,0x02,0x23,0xc4,0x24,0x24,0xc8,0x13,0x88,0x11,
  0x88,0x11,0xc8,0x13,0x24,0x24,0x23,0xc4,0x40,0x02,0x2c,0x34,0x12,0x48,0x03,0xc0
};

constexpr int NUM_MAIN_ITEMS = 4;
const char* MAIN_TITLES[NUM_MAIN_ITEMS] = {
  "Sound & Volume",
  "Display Theme",
  "Hardware Test",
  "About & QR Code"
};

constexpr int NUM_SOUND_ITEMS = 3; // 0: Mute, 1: Volume, 2: Test Beep
constexpr int NUM_THEME_ITEMS = 2; // 0: Light/Dark, 1: Accent

constexpr unsigned long HOLD_B_EXIT_MS = 700;

int readPotRaw() {
  int v = analogRead(PIN_VOLUME);
  if (v < 0) v = 0;
  if (v > 4095) v = 4095;
  return v;
}

const char* buttonDisplayName(sdk::Button b) {
  switch (b) {
    case sdk::BTN_UP:     return "D-PAD UP";
    case sdk::BTN_DOWN:   return "D-PAD DN";
    case sdk::BTN_LEFT:   return "D-PAD LT";
    case sdk::BTN_RIGHT:  return "D-PAD RT";
    case sdk::BTN_A:      return "BTN A";
    case sdk::BTN_B:      return "BTN B";
    case sdk::BTN_SELECT: return "SELECT";
    case sdk::BTN_HOME:   return "HOME";
    default:              return "NONE";
  }
}

} // namespace

// ==============================================================================
// LIFECYCLE
// ==============================================================================

void SettingsMenu::enter(sdk::Console& console) {
  page_ = PAGE_MAIN;
  exitRequested_ = false;
  testFlashActive_ = false;
  testFlashUntilMs_ = 0;
  lastPotRaw_ = -1;
  lastPotPollMs_ = 0;
  holdBStartMs_ = 0;
  lastHoldBBarW_ = 0;
  lastPressedLabel_ = "NONE";

  for (int i = 0; i < sdk::BTN_COUNT; ++i) {
    lastBtnState_[i] = false;
  }

  console.input.clearEdges();
  drawMainPage(console.display.rawTft());
}

void SettingsMenu::update(sdk::Console& console) {
  switch (page_) {
    case PAGE_MAIN:     updateMainPage(console);     break;
    case PAGE_SOUND:    updateSoundPage(console);    break;
    case PAGE_THEME:    updateThemePage(console);    break;
    case PAGE_HARDWARE: updateHardwarePage(console); break;
    case PAGE_ABOUT:    updateAboutPage(console);    break;
  }
}

// ==============================================================================
// SHARED CHROME (HEADER & FOOTER)
// ==============================================================================

void SettingsMenu::drawHeader(Adafruit_ILI9341& tft, const char* title,
                              const char* rightBadge, bool showGear) {
  auto pal = sdk::SystemSettings::instance().palette();
  tft.fillRect(0, 0, SCREEN_WIDTH, 28, pal.topBar);
  tft.drawFastHLine(0, 27, SCREEN_WIDTH, pal.border);

  int titleX = 10;
  if (showGear) {
    tft.drawBitmap(8, 6, SETTINGS_GEAR_BITS, 16, 16, pal.textPrimary);
    titleX = 30;
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(titleX, 6);
  tft.print(title);

  if (rightBadge && rightBadge[0] != '\0') {
    tft.setTextSize(1);
    int bw = static_cast<int>(strlen(rightBadge)) * 6 + 10;
    int bx = SCREEN_WIDTH - bw - 8;
    tft.fillRoundRect(bx, 6, bw, 16, 3, pal.accent);
    tft.setTextColor(sdk::Colors::White);
    tft.setCursor(bx + 5, 10);
    tft.print(rightBadge);
  }
}

void SettingsMenu::drawFooter(Adafruit_ILI9341& tft, const char* text) {
  auto pal = sdk::SystemSettings::instance().palette();
  tft.fillRect(0, 218, SCREEN_WIDTH, 22, pal.topBar);
  tft.drawFastHLine(0, 218, SCREEN_WIDTH, pal.border);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  int w = static_cast<int>(strlen(text)) * 6;
  tft.setCursor(max(4, (SCREEN_WIDTH - w) / 2), 225);
  tft.print(text);
}

// ==============================================================================
// PAGE 0: SETTINGS MAIN LIST
// ==============================================================================

void SettingsMenu::drawMainRow(Adafruit_ILI9341& tft, int idx, bool selected) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();

  constexpr int x = 12;
  constexpr int w = 296;
  constexpr int h = 40;
  int y = 36 + idx * 44;

  tft.fillRect(x, y, w, h, selected ? pal.cardSelBg : pal.cardBg);
  tft.drawRect(x, y, w, h, selected ? pal.accent : pal.border);
  if (selected) {
    tft.drawRect(x + 1, y + 1, w - 2, h - 2, pal.accent);
    tft.fillRect(x + 1, y + 1, 5, h - 2, pal.accent);
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(x + 14, y + 12);
  tft.print(MAIN_TITLES[idx]);

  // Right-side summary badge
  tft.setTextSize(1);
  if (idx == 0) {
    if (cfg.isMuted() || cfg.volume() == 0) {
      tft.fillRoundRect(x + w - 50, y + 12, 42, 16, 3, sdk::Colors::rgb(215, 56, 56));
      tft.setTextColor(sdk::Colors::White);
      tft.setCursor(x + w - 44, y + 16);
      tft.print("MUTED");
    } else {
      char buf[8];
      snprintf(buf, sizeof(buf), "%u%%", cfg.volume());
      int bw = static_cast<int>(strlen(buf)) * 6;
      tft.setTextColor(pal.textSecondary);
      tft.setCursor(x + w - 10 - bw, y + 16);
      tft.print(buf);
      // Mini volume bar
      int barX = x + w - 76;
      int barY = y + 16;
      tft.drawRect(barX, barY, 34, 8, pal.border);
      int fillW = (32 * cfg.volume()) / 100;
      if (fillW > 0) {
        tft.fillRect(barX + 1, barY + 1, fillW, 6, pal.accent);
      }
    }
  } else if (idx == 1) {
    const char* modeLbl = cfg.isDarkMode() ? "Dark" : "Light";
    int lw = static_cast<int>(strlen(modeLbl)) * 6;
    tft.setTextColor(pal.textSecondary);
    tft.setCursor(x + w - 32 - lw, y + 16);
    tft.print(modeLbl);
    tft.fillRoundRect(x + w - 24, y + 13, 14, 14, 3, pal.accent);
    tft.drawRoundRect(x + w - 24, y + 13, 14, 14, 3, pal.border);
  } else if (idx == 2) {
    const char* lbl = "Inputs >";
    int lw = static_cast<int>(strlen(lbl)) * 6;
    tft.setTextColor(selected ? pal.accent : pal.textSecondary);
    tft.setCursor(x + w - 10 - lw, y + 16);
    tft.print(lbl);
  } else if (idx == 3) {
    const char* lbl = "Info >";
    int lw = static_cast<int>(strlen(lbl)) * 6;
    tft.setTextColor(selected ? pal.accent : pal.textSecondary);
    tft.setCursor(x + w - 10 - lw, y + 16);
    tft.print(lbl);
  }
}

void SettingsMenu::drawMainPage(Adafruit_ILI9341& tft) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();
  tft.fillScreen(pal.bg);
  drawHeader(tft, "SETTINGS", cfg.isDarkMode() ? "DARK" : "LIGHT", true);
  for (int i = 0; i < NUM_MAIN_ITEMS; ++i) {
    drawMainRow(tft, i, i == mainSel_);
  }
  drawFooter(tft, "UP/DOWN: Select   A: Open   B: Back");
}

void SettingsMenu::updateMainPage(sdk::Console& console) {
  auto& tft = console.display.rawTft();
  int prev = mainSel_;

  if (console.input.repeated(sdk::BTN_UP, 240, 120)) {
    mainSel_ = (mainSel_ + NUM_MAIN_ITEMS - 1) % NUM_MAIN_ITEMS;
  } else if (console.input.repeated(sdk::BTN_DOWN, 240, 120)) {
    mainSel_ = (mainSel_ + 1) % NUM_MAIN_ITEMS;
  }

  if (mainSel_ != prev) {
    console.audio.playMove();
    drawMainRow(tft, prev, false);
    drawMainRow(tft, mainSel_, true);
  }

  if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    exitRequested_ = true;
    return;
  }

  if (console.input.pressed(sdk::BTN_A)) {
    console.audio.playSelect();
    if (mainSel_ == 0) {
      page_ = PAGE_SOUND;
      soundSel_ = 0;
      lastPotRaw_ = -1;
      testFlashActive_ = false;
      drawSoundPage(tft);
    } else if (mainSel_ == 1) {
      page_ = PAGE_THEME;
      themeSel_ = 0;
      drawThemePage(tft);
    } else if (mainSel_ == 2) {
      page_ = PAGE_HARDWARE;
      lastPotRaw_ = -1;
      holdBStartMs_ = 0;
      lastHoldBBarW_ = 0;
      lastPressedLabel_ = "NONE";
      for (int i = 0; i < sdk::BTN_COUNT; ++i) {
        lastBtnState_[i] = console.input.held(static_cast<sdk::Button>(i));
      }
      drawHardwarePage(tft);
    } else if (mainSel_ == 3) {
      page_ = PAGE_ABOUT;
      drawAboutPage(tft);
    }
  }
}

// ==============================================================================
// PAGE 1: SOUND & VOLUME
// ==============================================================================

void SettingsMenu::drawSoundRow(Adafruit_ILI9341& tft, int idx, bool selected) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();

  constexpr int x = 12;
  constexpr int w = 296;
  const int ys[3] = {36, 80, 128};
  const int hs[3] = {38, 42, 36};
  int y = ys[idx];
  int h = hs[idx];

  tft.fillRect(x, y, w, h, selected ? pal.cardSelBg : pal.cardBg);
  tft.drawRect(x, y, w, h, selected ? pal.accent : pal.border);
  if (selected) {
    tft.fillRect(x + 1, y + 1, 5, h - 2, pal.accent);
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(pal.textPrimary);

  if (idx == 0) {
    tft.setCursor(x + 14, y + 11);
    tft.print("Sound");

    bool muted = cfg.isMuted();
    uint16_t pillCol = muted ? sdk::Colors::rgb(215, 56, 56) : sdk::Colors::rgb(42, 186, 88);
    tft.fillRoundRect(x + w - 76, y + 9, 66, 20, 4, pillCol);
    tft.setTextSize(1);
    tft.setTextColor(sdk::Colors::White);
    const char* txt = muted ? "MUTED" : "ENABLED";
    int tw = static_cast<int>(strlen(txt)) * 6;
    tft.setCursor(x + w - 76 + (66 - tw) / 2, y + 15);
    tft.print(txt);
  } else if (idx == 1) {
    tft.setCursor(x + 14, y + 13);
    tft.print("Volume");

    // 10-step segmented bar
    int filledSegs = cfg.volume() / 10;
    uint16_t segCol = cfg.isMuted() ? pal.border : pal.accent;
    for (int s = 0; s < 10; ++s) {
      int sx = x + 106 + s * 13;
      int sy = y + 13;
      if (s < filledSegs) {
        tft.fillRect(sx, sy, 10, 16, segCol);
      } else {
        tft.drawRect(sx, sy, 10, 16, pal.border);
      }
    }

    char buf[8];
    snprintf(buf, sizeof(buf), "%u%%", cfg.volume());
    tft.setTextSize(1);
    tft.setTextColor(pal.textPrimary);
    int bw = static_cast<int>(strlen(buf)) * 6;
    tft.setCursor(x + w - 10 - bw, y + 17);
    tft.print(buf);
  } else if (idx == 2) {
    tft.setCursor(x + 14, y + 10);
    tft.print("Test Sound");

    tft.setTextSize(1);
    if (testFlashActive_) {
      tft.fillRoundRect(x + w - 82, y + 9, 72, 18, 4, pal.accent);
      tft.setTextColor(sdk::Colors::White);
      tft.setCursor(x + w - 72, y + 14);
      tft.print("BEEP! )))");
    } else {
      const char* hint = "A: Play Beep";
      int hw = static_cast<int>(strlen(hint)) * 6;
      tft.setTextColor(selected ? pal.accent : pal.textSecondary);
      tft.setCursor(x + w - 10 - hw, y + 14);
      tft.print(hint);
    }
  }
}

void SettingsMenu::drawSoundPotCard(Adafruit_ILI9341& tft, int rawVal) {
  auto pal = sdk::SystemSettings::instance().palette();
  constexpr int x = 12;
  constexpr int y = 170;
  constexpr int w = 296;
  constexpr int h = 40;

  tft.fillRect(x, y, w, h, pal.cardBg);
  tft.drawRect(x, y, w, h, pal.border);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(x + 12, y + 8);
  tft.print("VOLUME DIAL (GPIO 8)");

  int pct = (rawVal * 100) / 4095;
  char buf[24];
  snprintf(buf, sizeof(buf), "%3d%%  ADC:%4d", pct, rawVal);
  int bw = static_cast<int>(strlen(buf)) * 6;
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(x + w - 10 - bw, y + 8);
  tft.print(buf);

  // Smooth horizontal bar
  int bx = x + 12;
  int by = y + 22;
  int barW = w - 24;
  tft.drawRect(bx, by, barW, 10, pal.border);
  int fillW = ((barW - 2) * rawVal) / 4095;
  if (fillW > 0) {
    tft.fillRect(bx + 1, by + 1, fillW, 8, pal.accent);
  }
}

void SettingsMenu::drawSoundPage(Adafruit_ILI9341& tft) {
  auto pal = sdk::SystemSettings::instance().palette();
  tft.fillScreen(pal.bg);
#if defined(ENABLE_AUDIO)
  drawHeader(tft, "< SOUND", "PIEZO ON");
#else
  drawHeader(tft, "< SOUND", "SIM");
#endif
  for (int i = 0; i < NUM_SOUND_ITEMS; ++i) {
    drawSoundRow(tft, i, i == soundSel_);
  }
  lastPotRaw_ = readPotRaw();
  drawSoundPotCard(tft, lastPotRaw_);
  drawFooter(tft, "UP/DN: Row  L/R: Vol  A: Act  B: Back");
}

void SettingsMenu::updateSoundPage(sdk::Console& console) {
  auto& tft = console.display.rawTft();
  auto& cfg = sdk::SystemSettings::instance();
  unsigned long now = millis();

  // Expire test beep flash
  if (testFlashActive_ && static_cast<long>(now - testFlashUntilMs_) >= 0) {
    testFlashActive_ = false;
    drawSoundRow(tft, 2, soundSel_ == 2);
  }

  // Poll volume potentiometer ~10 Hz
  if (now - lastPotPollMs_ >= 100) {
    lastPotPollMs_ = now;
    int raw = readPotRaw();
    if (lastPotRaw_ < 0 || abs(raw - lastPotRaw_) >= 28) {
      lastPotRaw_ = raw;
      drawSoundPotCard(tft, raw);
    }
  }

  // Row selection
  int prev = soundSel_;
  if (console.input.repeated(sdk::BTN_UP, 240, 120)) {
    soundSel_ = (soundSel_ + NUM_SOUND_ITEMS - 1) % NUM_SOUND_ITEMS;
  } else if (console.input.repeated(sdk::BTN_DOWN, 240, 120)) {
    soundSel_ = (soundSel_ + 1) % NUM_SOUND_ITEMS;
  }

  if (soundSel_ != prev) {
    console.audio.playMove();
    drawSoundRow(tft, prev, false);
    drawSoundRow(tft, soundSel_, true);
  }

  if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    page_ = PAGE_MAIN;
    drawMainPage(tft);
    return;
  }

  if (soundSel_ == 0) {
    if (console.input.pressed(sdk::BTN_A) ||
        console.input.pressed(sdk::BTN_LEFT) ||
        console.input.pressed(sdk::BTN_RIGHT)) {
      cfg.setMuted(!cfg.isMuted(), console.audio);
      if (!cfg.isMuted()) console.audio.playSelect();
      drawSoundRow(tft, 0, true);
      drawSoundRow(tft, 1, false); // Dim/restore volume bar tint
    }
  } else if (soundSel_ == 1) {
    int vol = cfg.volume();
    bool changed = false;
    if (console.input.repeated(sdk::BTN_LEFT, 220, 100)) {
      vol = max(0, vol - 10);
      changed = true;
    } else if (console.input.repeated(sdk::BTN_RIGHT, 220, 100)) {
      vol = min(100, vol + 10);
      changed = true;
    }
    if (changed && vol != cfg.volume()) {
      if (vol > 0 && cfg.isMuted()) {
        cfg.setMuted(false, console.audio);
        drawSoundRow(tft, 0, false);
      }
      cfg.setVolume(static_cast<uint8_t>(vol), console.audio);
      console.audio.tone(static_cast<uint16_t>(440 + vol * 5), 40);
      drawSoundRow(tft, 1, true);
    }
  } else if (soundSel_ == 2) {
    if (console.input.pressed(sdk::BTN_A)) {
      if (!cfg.isMuted() && cfg.volume() > 0) {
        console.audio.playTestChime();
      }
      testFlashActive_ = true;
      testFlashUntilMs_ = now + 350;
      drawSoundRow(tft, 2, true);
    }
  }
}

// ==============================================================================
// PAGE 2: DISPLAY THEME & ACCENT COLOR
// ==============================================================================

void SettingsMenu::drawThemeModeRow(Adafruit_ILI9341& tft, bool selected) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();

  constexpr int x = 12;
  constexpr int y = 36;
  constexpr int w = 296;
  constexpr int h = 38;

  tft.fillRect(x, y, w, h, selected ? pal.cardSelBg : pal.cardBg);
  tft.drawRect(x, y, w, h, selected ? pal.accent : pal.border);
  if (selected) {
    tft.fillRect(x + 1, y + 1, 5, h - 2, pal.accent);
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(x + 14, y + 11);
  tft.print("Color Mode");

  tft.fillRoundRect(x + w - 76, y + 9, 66, 20, 4, pal.accent);
  tft.setTextSize(1);
  tft.setTextColor(sdk::Colors::White);
  const char* lbl = cfg.isDarkMode() ? "DARK" : "LIGHT";
  int lw = static_cast<int>(strlen(lbl)) * 6;
  tft.setCursor(x + w - 76 + (66 - lw) / 2, y + 15);
  tft.print(lbl);
}

void SettingsMenu::drawThemeAccentRow(Adafruit_ILI9341& tft, bool selected) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();

  constexpr int x = 12;
  constexpr int y = 80;
  constexpr int w = 296;
  constexpr int h = 50;

  tft.fillRect(x, y, w, h, selected ? pal.cardSelBg : pal.cardBg);
  tft.drawRect(x, y, w, h, selected ? pal.accent : pal.border);
  if (selected) {
    tft.fillRect(x + 1, y + 1, 5, h - 2, pal.accent);
  }

  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(x + 14, y + 9);
  tft.print("Accent");

  tft.setTextSize(1);
  tft.setTextColor(pal.accent);
  tft.setCursor(x + 14, y + 32);
  tft.print(sdk::SystemSettings::accentOption(cfg.accentIndex()).name);

  // 5 Color Swatches
  for (uint8_t i = 0; i < sdk::SystemSettings::ACCENT_COUNT; ++i) {
    int sx = x + 114 + i * 34;
    int sy = y + 13;
    bool isCur = (i == cfg.accentIndex());
    uint16_t c = sdk::SystemSettings::accentOption(i).color;
    if (isCur) {
      tft.drawRoundRect(sx - 3, sy - 3, 30, 30, 5, pal.textPrimary);
      tft.drawRoundRect(sx - 2, sy - 2, 28, 28, 4, pal.textPrimary);
    }
    tft.fillRoundRect(sx, sy, 24, 24, 4, c);
  }
}

void SettingsMenu::drawThemePreview(Adafruit_ILI9341& tft) {
  auto pal = sdk::SystemSettings::instance().palette();
  constexpr int x = 12;
  constexpr int y = 138;
  constexpr int w = 296;
  constexpr int h = 72;

  tft.fillRect(x, y, w, h, pal.cardBg);
  tft.drawRect(x, y, w, h, pal.border);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(x + 12, y + 8);
  tft.print("MAIN MENU PREVIEW");

  // Miniature handheld screen preview
  constexpr int px = 136;
  constexpr int py = 144;
  constexpr int pw = 160;
  constexpr int ph = 60;

  tft.fillRect(px, py, pw, ph, pal.bg);
  tft.fillRect(px, py, pw, 11, pal.topBar);
  tft.drawRect(px, py, pw, ph, pal.border);

  tft.setTextColor(pal.textPrimary);
  tft.setCursor(px + 54, py + 2);
  tft.print("GAMES");

  // 3 mini app tiles; center tile highlighted with accent cursor
  for (int i = 0; i < 3; ++i) {
    int tx = px + 18 + i * 48;
    int ty = py + 21;
    tft.fillRect(tx, ty, 28, 28, pal.tileBg);
    if (i == 1) {
      tft.drawRect(tx - 2, ty - 2, 32, 32, pal.accent);
      tft.drawRect(tx - 1, ty - 1, 30, 30, pal.accent);
    }
  }
}

void SettingsMenu::drawThemePage(Adafruit_ILI9341& tft) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();
  tft.fillScreen(pal.bg);
  drawHeader(tft, "< THEME", cfg.isDarkMode() ? "DARK" : "LIGHT");
  drawThemeModeRow(tft, themeSel_ == 0);
  drawThemeAccentRow(tft, themeSel_ == 1);
  drawThemePreview(tft);
  drawFooter(tft, "UP/DN: Row   L/R: Change   B: Back");
}

void SettingsMenu::updateThemePage(sdk::Console& console) {
  auto& tft = console.display.rawTft();
  auto& cfg = sdk::SystemSettings::instance();

  int prev = themeSel_;
  if (console.input.pressed(sdk::BTN_UP) || console.input.pressed(sdk::BTN_DOWN)) {
    themeSel_ = (themeSel_ == 0) ? 1 : 0;
  }

  if (themeSel_ != prev) {
    console.audio.playMove();
    drawThemeModeRow(tft, themeSel_ == 0);
    drawThemeAccentRow(tft, themeSel_ == 1);
  }

  if (console.input.pressed(sdk::BTN_B)) {
    console.audio.playMove();
    page_ = PAGE_MAIN;
    drawMainPage(tft);
    return;
  }

  if (themeSel_ == 0) {
    if (console.input.pressed(sdk::BTN_A) ||
        console.input.pressed(sdk::BTN_LEFT) ||
        console.input.pressed(sdk::BTN_RIGHT)) {
      cfg.setDarkMode(!cfg.isDarkMode());
      console.audio.playSelect();
      drawThemePage(tft); // Full repaint in new light/dark palette
    }
  } else {
    uint8_t cur = cfg.accentIndex();
    uint8_t next = cur;
    if (console.input.pressed(sdk::BTN_LEFT)) {
      next = static_cast<uint8_t>((cur + sdk::SystemSettings::ACCENT_COUNT - 1) % sdk::SystemSettings::ACCENT_COUNT);
    } else if (console.input.pressed(sdk::BTN_RIGHT) || console.input.pressed(sdk::BTN_A)) {
      next = static_cast<uint8_t>((cur + 1) % sdk::SystemSettings::ACCENT_COUNT);
    }
    if (next != cur) {
      cfg.setAccentIndex(next);
      console.audio.playSelect();
      drawHeader(tft, "< THEME", cfg.isDarkMode() ? "DARK" : "LIGHT");
      drawThemeModeRow(tft, false);
      drawThemeAccentRow(tft, true);
      drawThemePreview(tft);
    }
  }
}

// ==============================================================================
// PAGE 3: HARDWARE INPUT TEST
// ==============================================================================

void SettingsMenu::drawHardwareButton(Adafruit_ILI9341& tft, sdk::Button btn, bool active) {
  auto pal = sdk::SystemSettings::instance().palette();
  uint16_t fill = active ? pal.accent : pal.cardBg;
  uint16_t txt  = active ? sdk::Colors::White : pal.textPrimary;
  uint16_t bdr  = active ? pal.textPrimary : pal.border;

  tft.setFont();
  tft.setTextSize(1);

  switch (btn) {
    case sdk::BTN_UP:
      tft.fillRoundRect(50, 44, 28, 28, 4, fill);
      tft.drawRoundRect(50, 44, 28, 28, 4, bdr);
      tft.setTextColor(txt);
      tft.setCursor(61, 54);
      tft.print("U");
      break;
    case sdk::BTN_DOWN:
      tft.fillRoundRect(50, 104, 28, 28, 4, fill);
      tft.drawRoundRect(50, 104, 28, 28, 4, bdr);
      tft.setTextColor(txt);
      tft.setCursor(61, 114);
      tft.print("D");
      break;
    case sdk::BTN_LEFT:
      tft.fillRoundRect(20, 74, 28, 28, 4, fill);
      tft.drawRoundRect(20, 74, 28, 28, 4, bdr);
      tft.setTextColor(txt);
      tft.setCursor(31, 84);
      tft.print("L");
      break;
    case sdk::BTN_RIGHT:
      tft.fillRoundRect(80, 74, 28, 28, 4, fill);
      tft.drawRoundRect(80, 74, 28, 28, 4, bdr);
      tft.setTextColor(txt);
      tft.setCursor(91, 84);
      tft.print("R");
      break;
    case sdk::BTN_SELECT:
      tft.fillRoundRect(130, 88, 60, 24, 6, fill);
      tft.drawRoundRect(130, 88, 60, 24, 6, bdr);
      tft.setTextColor(txt);
      tft.setCursor(142, 96);
      tft.print("SELECT");
      break;
    case sdk::BTN_B:
      tft.fillCircle(232, 106, 18, fill);
      tft.drawCircle(232, 106, 18, bdr);
      tft.setTextSize(2);
      tft.setTextColor(txt);
      tft.setCursor(227, 99);
      tft.print("B");
      break;
    case sdk::BTN_A:
      tft.fillCircle(280, 76, 18, fill);
      tft.drawCircle(280, 76, 18, bdr);
      tft.setTextSize(2);
      tft.setTextColor(txt);
      tft.setCursor(275, 69);
      tft.print("A");
      break;
    default:
      break;
  }
}

void SettingsMenu::drawHardwareLastLabel(Adafruit_ILI9341& tft) {
  auto pal = sdk::SystemSettings::instance().palette();
  constexpr int x = 118;
  constexpr int y = 40;
  constexpr int w = 84;
  constexpr int h = 36;

  tft.fillRect(x, y, w, h, pal.cardBg);
  tft.drawRect(x, y, w, h, pal.border);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(x + 12, y + 6);
  tft.print("LAST INPUT");

  int lw = static_cast<int>(strlen(lastPressedLabel_)) * 6;
  tft.setTextColor(pal.accent);
  tft.setCursor(x + max(2, (w - lw) / 2), y + 21);
  tft.print(lastPressedLabel_);
}

void SettingsMenu::drawHardwareHoldBBar(Adafruit_ILI9341& tft, int fillW) {
  auto pal = sdk::SystemSettings::instance().palette();
  constexpr int x = 122;
  constexpr int y = 136;
  constexpr int w = 76;
  constexpr int h = 10;

  tft.fillRect(x + 1, y + 1, w - 2, h - 2, pal.cardBg);
  tft.drawRect(x, y, w, h, pal.border);
  if (fillW > 0) {
    tft.fillRect(x + 1, y + 1, min(fillW, w - 2), h - 2, pal.accent);
  }
}

void SettingsMenu::drawHardwarePotCard(Adafruit_ILI9341& tft, int rawVal) {
  auto pal = sdk::SystemSettings::instance().palette();
  constexpr int x = 12;
  constexpr int y = 166;
  constexpr int w = 296;
  constexpr int h = 44;

  tft.fillRect(x, y, w, h, pal.cardBg);
  tft.drawRect(x, y, w, h, pal.border);

  int pct = (rawVal * 100) / 4095;
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(x + 12, y + 8);
  tft.print("POTENTIOMETER (GPIO 8)");

  char buf[24];
  snprintf(buf, sizeof(buf), "%3d%%  (%4d)", pct, rawVal);
  int bw = static_cast<int>(strlen(buf)) * 6;
  tft.setTextColor(pal.textPrimary);
  tft.setCursor(x + w - 10 - bw, y + 8);
  tft.print(buf);

  int bx = x + 12;
  int by = y + 24;
  int barW = w - 24;
  tft.drawRect(bx, by, barW, 10, pal.border);
  int fillW = ((barW - 2) * rawVal) / 4095;
  if (fillW > 0) {
    tft.fillRect(bx + 1, by + 1, fillW, 8, pal.accent);
  }
}

void SettingsMenu::drawHardwarePage(Adafruit_ILI9341& tft) {
  auto pal = sdk::SystemSettings::instance().palette();
  tft.fillScreen(pal.bg);
  drawHeader(tft, "< INPUT TEST", "LIVE");

  // D-Pad center hub
  tft.fillRect(50, 74, 28, 28, pal.cardBg);
  tft.drawRect(50, 74, 28, 28, pal.border);

  drawHardwareButton(tft, sdk::BTN_UP,     lastBtnState_[sdk::BTN_UP]);
  drawHardwareButton(tft, sdk::BTN_DOWN,   lastBtnState_[sdk::BTN_DOWN]);
  drawHardwareButton(tft, sdk::BTN_LEFT,   lastBtnState_[sdk::BTN_LEFT]);
  drawHardwareButton(tft, sdk::BTN_RIGHT,  lastBtnState_[sdk::BTN_RIGHT]);
  drawHardwareButton(tft, sdk::BTN_SELECT, lastBtnState_[sdk::BTN_SELECT]);
  drawHardwareButton(tft, sdk::BTN_B,      lastBtnState_[sdk::BTN_B]);
  drawHardwareButton(tft, sdk::BTN_A,      lastBtnState_[sdk::BTN_A]);

  drawHardwareLastLabel(tft);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(126, 123);
  tft.print("HOLD B: Back");
  drawHardwareHoldBBar(tft, 0);

  lastPotRaw_ = readPotRaw();
  drawHardwarePotCard(tft, lastPotRaw_);
  drawFooter(tft, "Tap buttons to test   HOLD B: Back");
}

void SettingsMenu::updateHardwarePage(sdk::Console& console) {
  auto& tft = console.display.rawTft();
  unsigned long now = millis();

  // Check all interactive buttons (HOME is handled globally by main.cpp)
  static constexpr sdk::Button TEST_BTNS[7] = {
    sdk::BTN_UP, sdk::BTN_DOWN, sdk::BTN_LEFT, sdk::BTN_RIGHT,
    sdk::BTN_SELECT, sdk::BTN_A, sdk::BTN_B
  };

  for (int i = 0; i < 7; ++i) {
    sdk::Button b = TEST_BTNS[i];
    bool down = console.input.held(b);
    if (down != lastBtnState_[b]) {
      lastBtnState_[b] = down;
      drawHardwareButton(tft, b, down);
      if (down) {
        console.audio.playMove();
        lastPressedLabel_ = buttonDisplayName(b);
        drawHardwareLastLabel(tft);
      }
    }
  }

  // Hold B for 700ms to return to Settings list (so tapping B tests B!)
  if (console.input.held(sdk::BTN_B)) {
    if (holdBStartMs_ == 0) {
      holdBStartMs_ = now;
    }
    unsigned long elapsed = now - holdBStartMs_;
    int fillW = static_cast<int>((74UL * min(elapsed, HOLD_B_EXIT_MS)) / HOLD_B_EXIT_MS);
    if (fillW != lastHoldBBarW_) {
      lastHoldBBarW_ = fillW;
      drawHardwareHoldBBar(tft, fillW);
    }
    if (elapsed >= HOLD_B_EXIT_MS) {
      holdBStartMs_ = 0;
      lastHoldBBarW_ = 0;
      console.audio.playSelect();
      page_ = PAGE_MAIN;
      drawMainPage(tft);
      return;
    }
  } else if (holdBStartMs_ != 0) {
    holdBStartMs_ = 0;
    lastHoldBBarW_ = 0;
    drawHardwareHoldBBar(tft, 0);
  }

  // Poll potentiometer ~12 Hz
  if (now - lastPotPollMs_ >= 80) {
    lastPotPollMs_ = now;
    int raw = readPotRaw();
    if (lastPotRaw_ < 0 || abs(raw - lastPotRaw_) >= 24) {
      lastPotRaw_ = raw;
      drawHardwarePotCard(tft, raw);
    }
  }
}

// ==============================================================================
// PAGE 4: ABOUT & QR CODE
// ==============================================================================

void SettingsMenu::drawAboutPage(Adafruit_ILI9341& tft) {
  auto& cfg = sdk::SystemSettings::instance();
  auto pal = cfg.palette();
  tft.fillScreen(pal.bg);
  drawHeader(tft, "< ABOUT", "v1.0");

  // Left: Scannable QR Code (135x135 inside clean frame)
  constexpr int qx = 10;
  constexpr int qy = 36;
  tft.fillRect(qx, qy, 141, 141, sdk::Colors::White);
  tft.drawRect(qx, qy, 141, 141, pal.border);
  tft.drawBitmap(qx + 3, qy + 3, QR_CODE_BITS, 135, 135, sdk::Colors::White, sdk::Colors::Black);

  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(pal.textSecondary);
  tft.setCursor(qx + 22, 185);
  tft.print("Scan for Website");
  tft.setCursor(qx + 28, 198);
  tft.print("& Project Docs");

  // Right: System & Hardware Info Card
  constexpr int ix = 158;
  constexpr int iy = 36;
  constexpr int iw = 152;
  constexpr int ih = 174;

  tft.fillRect(ix, iy, iw, ih, pal.cardBg);
  tft.drawRect(ix, iy, iw, ih, pal.border);
  tft.fillRect(ix + 1, iy + 1, iw - 2, 20, pal.accent);

  tft.setTextColor(sdk::Colors::White);
  tft.setCursor(ix + 10, iy + 7);
  tft.print("ESP32-S3 HANDHELD");

  auto drawInfoLine = [&](int row, const char* label, const char* value) {
    int ry = iy + 30 + row * 17;
    tft.setTextColor(pal.textSecondary);
    tft.setCursor(ix + 8, ry);
    tft.print(label);
    tft.setTextColor(pal.textPrimary);
    int vw = static_cast<int>(strlen(value)) * 6;
    tft.setCursor(ix + iw - 8 - vw, ry);
    tft.print(value);
  };

#if defined(TARGET_WOKWI)
  drawInfoLine(0, "Target:", "WOKWI");
#else
  drawInfoLine(0, "Target:", "HARDWARE");
#endif

  char buf[24];
  snprintf(buf, sizeof(buf), "%u MHz", getCpuFrequencyMhz());
  drawInfoLine(1, "CPU:", buf);

  snprintf(buf, sizeof(buf), "%d Loaded", sdk::GameRegistry::count());
  drawInfoLine(2, "Games:", buf);

  snprintf(buf, sizeof(buf), "%u KB", static_cast<unsigned>(ESP.getFreeHeap() / 1024));
  drawInfoLine(3, "Free RAM:", buf);

  size_t psram = ESP.getPsramSize();
  if (psram > 0) {
    snprintf(buf, sizeof(buf), "%u MB", static_cast<unsigned>(psram / (1024 * 1024)));
  } else {
    snprintf(buf, sizeof(buf), "None");
  }
  drawInfoLine(4, "PSRAM:", buf);

#if defined(ENABLE_AUDIO)
  drawInfoLine(5, "Audio:", cfg.isMuted() ? "Muted" : "Piezo ON");
#else
  drawInfoLine(5, "Audio:", "Sim Mode");
#endif

  drawInfoLine(6, "Theme:", cfg.isDarkMode() ? "Dark" : "Light");
  drawInfoLine(7, "Accent:", sdk::SystemSettings::accentOption(cfg.accentIndex()).name);

  drawFooter(tft, "B: Back   HOME: Main Menu");
}

void SettingsMenu::updateAboutPage(sdk::Console& console) {
  if (console.input.pressed(sdk::BTN_B) || console.input.pressed(sdk::BTN_A)) {
    console.audio.playMove();
    page_ = PAGE_MAIN;
    drawMainPage(console.display.rawTft());
  }
}
