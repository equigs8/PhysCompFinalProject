#pragma once

#include <Arduino.h>
#include "Sprite.h"
#include "Audio.h"

namespace sdk {

struct AccentOption {
  const char* name;
  uint16_t color;
  uint16_t softLight; // Highlight tint for pulse on light background
  uint16_t softDark;  // Highlight tint for pulse on dark background
};

struct ThemePalette {
  uint16_t bg;
  uint16_t topBar;
  uint16_t cardBg;
  uint16_t cardSelBg;
  uint16_t tileBg;
  uint16_t border;
  uint16_t textPrimary;
  uint16_t textSecondary;
  uint16_t accent;
  uint16_t accentSoft;
};

/**
 * @brief Persistent console-wide settings (volume, mute, theme, accent color).
 *        Saved to ESP32 NVS via Preferences so choices survive reboots.
 */
class SystemSettings {
public:
  static constexpr uint8_t ACCENT_COUNT = 5;

  static SystemSettings& instance();

  void load(Audio& audio);
  void save();

  uint8_t volume() const { return volume_; }
  bool isMuted() const { return muted_; }
  bool isDarkMode() const { return darkMode_; }
  uint8_t accentIndex() const { return accentIndex_; }

  void setVolume(uint8_t percent, Audio& audio);
  void setMuted(bool muted, Audio& audio);
  void setDarkMode(bool dark);
  void setAccentIndex(uint8_t idx);

  ThemePalette palette() const;
  static const AccentOption& accentOption(uint8_t idx);

private:
  uint8_t volume_ = 70;
  bool muted_ = false;
  bool darkMode_ = false;
  uint8_t accentIndex_ = 0; // 0 = Red (matches classic menu cursor)
};

} // namespace sdk
