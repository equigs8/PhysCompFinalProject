#include "Audio.h"
#include "BoardConfig.h"

namespace sdk {

void Audio::begin() {
#if defined(ENABLE_AUDIO)
  // Attach at 10-bit resolution to match ledcWriteTone()'s internal 10-bit timer
  ledcAttach(PIN_PIEZO, 2000, 10);
  ledcWrite(PIN_PIEZO, 0);
#endif
}

void Audio::setVolume(uint8_t percent) {
  volume_ = (percent > 100) ? 100 : percent;
  if (volume_ == 0) {
    stop();
  }
}

void Audio::setMuted(bool muted) {
  muted_ = muted;
  if (muted_) {
    stop();
  }
}

void Audio::tone(uint16_t freqHz, uint16_t durationMs) {
#if defined(ENABLE_AUDIO)
  if (muted_ || volume_ == 0 || freqHz == 0 || durationMs == 0) {
    stop();
    return;
  }
  // ledcWriteTone() configures 10-bit resolution (0..1023); 512 (~50% duty) is max loudness
  uint32_t duty = static_cast<uint32_t>(map(volume_, 1, 100, 32, 512));
  ledcWriteTone(PIN_PIEZO, freqHz);
  ledcWrite(PIN_PIEZO, duty);
  playing_ = true;
  stopAtMs_ = millis() + durationMs;
#else
  (void)freqHz;
  (void)durationMs;
#endif
}

void Audio::update(unsigned long nowMs) {
#if defined(ENABLE_AUDIO)
  if (playing_ && static_cast<long>(nowMs - stopAtMs_) >= 0) {
    stop();
  }
#else
  (void)nowMs;
#endif
}

void Audio::stop() {
#if defined(ENABLE_AUDIO)
  ledcWriteTone(PIN_PIEZO, 0);
  ledcWrite(PIN_PIEZO, 0);
  playing_ = false;
#endif
}

} // namespace sdk
