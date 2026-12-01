#include "Settings.h"
#include <Preferences.h>

namespace sdk {

namespace {

constexpr const char* PREFS_NAMESPACE = "console_cfg";

constexpr AccentOption ACCENTS[SystemSettings::ACCENT_COUNT] = {
  { "Red",    Colors::rgb(245, 42, 42),  Colors::rgb(255, 130, 130), Colors::rgb(255, 110, 110) },
  { "Blue",   Colors::rgb(48, 136, 255), Colors::rgb(138, 192, 255), Colors::rgb(110, 178, 255) },
  { "Gold",   Colors::rgb(238, 172, 24), Colors::rgb(255, 220, 128), Colors::rgb(255, 212, 108) },
  { "Green",  Colors::rgb(38, 196, 86),  Colors::rgb(132, 232, 162), Colors::rgb(112, 228, 148) },
  { "Purple", Colors::rgb(168, 78, 245), Colors::rgb(212, 160, 255), Colors::rgb(200, 138, 255) }
};

} // namespace

SystemSettings& SystemSettings::instance() {
  static SystemSettings inst;
  return inst;
}

const AccentOption& SystemSettings::accentOption(uint8_t idx) {
  if (idx >= ACCENT_COUNT) idx = 0;
  return ACCENTS[idx];
}

void SystemSettings::load(Audio& audio) {
  Preferences prefs;
  if (prefs.begin(PREFS_NAMESPACE, true)) {
    volume_      = prefs.getUChar("vol", 70);
    muted_       = prefs.getBool("mute", false);
    darkMode_    = prefs.getBool("dark", false);
    accentIndex_ = prefs.getUChar("accent", 0);
    prefs.end();
  }
  if (volume_ > 100) volume_ = 70;
  if (accentIndex_ >= ACCENT_COUNT) accentIndex_ = 0;

  audio.setVolume(volume_);
  audio.setMuted(muted_);
}

void SystemSettings::save() {
  Preferences prefs;
  if (prefs.begin(PREFS_NAMESPACE, false)) {
    prefs.putUChar("vol", volume_);
    prefs.putBool("mute", muted_);
    prefs.putBool("dark", darkMode_);
    prefs.putUChar("accent", accentIndex_);
    prefs.end();
  }
}

void SystemSettings::setVolume(uint8_t percent, Audio& audio) {
  if (percent > 100) percent = 100;
  if (volume_ == percent) return;
  volume_ = percent;
  audio.setVolume(volume_);
  save();
}

void SystemSettings::setMuted(bool muted, Audio& audio) {
  if (muted_ == muted) return;
  muted_ = muted;
  audio.setMuted(muted_);
  save();
}

void SystemSettings::setDarkMode(bool dark) {
  if (darkMode_ == dark) return;
  darkMode_ = dark;
  save();
}

void SystemSettings::setAccentIndex(uint8_t idx) {
  if (idx >= ACCENT_COUNT) idx = 0;
  if (accentIndex_ == idx) return;
  accentIndex_ = idx;
  save();
}

ThemePalette SystemSettings::palette() const {
  const AccentOption& acc = accentOption(accentIndex_);
  ThemePalette p = {};
  if (darkMode_) {
    p.bg            = Colors::rgb(14, 18, 28);
    p.topBar        = Colors::rgb(24, 30, 44);
    p.cardBg        = Colors::PanelBg;             // 0x18E3
    p.cardSelBg     = Colors::rgb(32, 44, 64);
    p.tileBg        = Colors::rgb(34, 42, 58);
    p.border        = Colors::PanelLine;           // 0x4208
    p.textPrimary   = Colors::White;
    p.textSecondary = Colors::LightGray;
    p.accent        = acc.color;
    p.accentSoft    = acc.softDark;
  } else {
    p.bg            = Colors::White;
    p.topBar        = Colors::rgb(220, 224, 232);
    p.cardBg        = Colors::rgb(242, 244, 248);
    p.cardSelBg     = Colors::rgb(228, 234, 244);
    p.tileBg        = Colors::rgb(196, 200, 208);  // Close to classic 0xBDF7
    p.border        = Colors::rgb(168, 174, 186);
    p.textPrimary   = Colors::Black;
    p.textSecondary = Colors::rgb(86, 92, 106);
    p.accent        = acc.color;
    p.accentSoft    = acc.softLight;
  }
  return p;
}

} // namespace sdk
