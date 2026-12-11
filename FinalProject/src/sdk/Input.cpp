#include "Input.h"
#include "BoardConfig.h"

namespace sdk {

const char* Input::buttonName(Button b) {
  switch (b) {
    case BTN_UP:     return "UP";
    case BTN_DOWN:   return "DOWN";
    case BTN_LEFT:   return "LEFT";
    case BTN_RIGHT:  return "RIGHT";
    case BTN_A:      return "BTN_A";
    case BTN_B:      return "BTN_B";
    case BTN_SELECT: return "SELECT";
    case BTN_HOME:   return "HOME";
    default:         return "UNKNOWN";
  }
}

void Input::begin() {
  pins_[BTN_UP]     = PIN_UP;
  pins_[BTN_DOWN]   = PIN_DOWN;
  pins_[BTN_LEFT]   = PIN_LEFT;
  pins_[BTN_RIGHT]  = PIN_RIGHT;
  pins_[BTN_A]      = PIN_BUTTONA;
  pins_[BTN_B]      = PIN_BUTTONB;
  pins_[BTN_SELECT] = PIN_SELECT;
  pins_[BTN_HOME]   = PIN_HOME;

  unsigned long now = millis();
  lastUpdateMs_ = now;
  escState_ = 0;
  for (uint8_t i = 0; i < BTN_COUNT; ++i) {
    pinMode(pins_[i], INPUT_PULLUP);
    bool down = (digitalRead(pins_[i]) == LOW);
    physRaw_[i] = down;
    physStable_[i] = down;
    virtualActive_[i] = false;
    virtualUntilMs_[i] = 0;
    stableState_[i] = down;
    prevStableState_[i] = down;
    lastDebounceMs_[i] = now;
    pressStartMs_[i] = now;
    lastRepeatMs_[i] = now;
  }
}

void Input::triggerVirtual(Button b, unsigned long nowMs) {
  if (b >= BTN_COUNT) return;
  virtualActive_[b] = true;
  virtualUntilMs_[b] = nowMs + VIRTUAL_HOLD_MS;
  if (serialLogging_) {
    Serial.printf("[BTN] SER   %-7s (GPIO %2d) -> PRESSED\n", buttonName(b), pins_[b]);
  }
}

void Input::pollSerial(unsigned long nowMs) {
  while (Serial.available() > 0) {
    int raw = Serial.read();
    if (raw < 0) break;
    char c = static_cast<char>(raw);

    // Handle ANSI arrow key escape sequences: ESC [ A/B/C/D
    if (escState_ == 1) {
      if (c == '[') {
        escState_ = 2;
        continue;
      }
      escState_ = 0;
    } else if (escState_ == 2) {
      escState_ = 0;
      switch (c) {
        case 'A': triggerVirtual(BTN_UP, nowMs);    continue;
        case 'B': triggerVirtual(BTN_DOWN, nowMs);  continue;
        case 'C': triggerVirtual(BTN_RIGHT, nowMs); continue;
        case 'D': triggerVirtual(BTN_LEFT, nowMs);  continue;
        default:  continue;
      }
    }

    if (c == 0x1B) {
      escState_ = 1;
      continue;
    }

    if (c == '\r' || c == '\n') {
      continue;
    }

    switch (c) {
      case 'w': case 'W': triggerVirtual(BTN_UP, nowMs);     break;
      case 's': case 'S': triggerVirtual(BTN_DOWN, nowMs);   break;
      case 'a': case 'A': triggerVirtual(BTN_LEFT, nowMs);   break;
      case 'd': case 'D': triggerVirtual(BTN_RIGHT, nowMs);  break;
      case 'g': case 'G':
      case 'j': case 'J':
      case ' ':           triggerVirtual(BTN_A, nowMs);      break;
      case 'h': case 'H':
      case 'k': case 'K': triggerVirtual(BTN_B, nowMs);      break;
      case 'e': case 'E':
      case 'z': case 'Z': triggerVirtual(BTN_SELECT, nowMs); break;
      case 'q': case 'Q':
      case 'x': case 'X':
      case 0x08: case 0x7F: triggerVirtual(BTN_HOME, nowMs); break;
      case '?':
        printHelp();
        printStatus();
        break;
      default:
        if (serialLogging_) {
          Serial.printf("[BTN] Unknown key '%c' (0x%02X). Send '?' for help.\n",
                        (c >= 32 && c < 127) ? c : '.', static_cast<uint8_t>(c));
        }
        break;
    }
  }
}

void Input::update(unsigned long nowMs) {
  lastUpdateMs_ = nowMs;
  pollSerial(nowMs);

  for (uint8_t i = 0; i < BTN_COUNT; ++i) {
    prevStableState_[i] = stableState_[i];

    // Physical button debounce
    bool reading = (digitalRead(pins_[i]) == LOW);
    physRaw_[i] = reading;
    if (reading != physStable_[i] && (nowMs - lastDebounceMs_[i]) >= DEBOUNCE_MS) {
      physStable_[i] = reading;
      lastDebounceMs_[i] = nowMs;
      if (serialLogging_) {
        Serial.printf("[BTN] PHYS  %-7s (GPIO %2d) -> %s\n",
                      buttonName(static_cast<Button>(i)),
                      pins_[i],
                      physStable_[i] ? "PRESSED" : "released");
      }
    }

    // Expire virtual serial button hold
    if (virtualActive_[i] && static_cast<long>(nowMs - virtualUntilMs_[i]) >= 0) {
      virtualActive_[i] = false;
    }

    bool combined = physStable_[i] || virtualActive_[i];
    if (combined && !stableState_[i]) {
      pressStartMs_[i] = nowMs;
      lastRepeatMs_[i] = nowMs;
    }
    stableState_[i] = combined;
  }
}

void Input::clearEdges() {
  unsigned long now = millis();
  lastUpdateMs_ = now;
  for (uint8_t i = 0; i < BTN_COUNT; ++i) {
    bool down = (digitalRead(pins_[i]) == LOW);
    physRaw_[i] = down;
    physStable_[i] = down;
    virtualActive_[i] = false;
    virtualUntilMs_[i] = 0;
    stableState_[i] = down;
    prevStableState_[i] = down;
    lastDebounceMs_[i] = now;
    pressStartMs_[i] = now;
    lastRepeatMs_[i] = now;
  }
}

void Input::printHelp() const {
  Serial.println("\n=== SERIAL BUTTON CONTROLS ===");
  Serial.println("  w / Up Arrow    = UP       s / Down Arrow  = DOWN");
  Serial.println("  a / Left Arrow  = LEFT     d / Right Arrow = RIGHT");
  Serial.println("  g / j / Space   = BTN_A    h / k           = BTN_B");
  Serial.println("  e / z           = SELECT   q / x / Bksp    = HOME");
  Serial.println("  ?               = Show this help & live pin states");
  Serial.println("==============================\n");
}

void Input::printStatus() const {
  Serial.println("--- Button Pin Snapshot (LOW = PRESSED) ---");
  for (uint8_t i = 0; i < BTN_COUNT; ++i) {
    bool down = (digitalRead(pins_[i]) == LOW);
    Serial.printf("  %-7s (GPIO %2d): %s\n",
                  buttonName(static_cast<Button>(i)),
                  pins_[i],
                  down ? "LOW  [PRESSED]" : "HIGH (released)");
  }
  Serial.println("-------------------------------------------");
}

bool Input::pressed(Button b) const {
  if (b >= BTN_COUNT) return false;
  return stableState_[b] && !prevStableState_[b];
}

bool Input::held(Button b) const {
  if (b >= BTN_COUNT) return false;
  return stableState_[b];
}

bool Input::released(Button b) const {
  if (b >= BTN_COUNT) return false;
  return !stableState_[b] && prevStableState_[b];
}

bool Input::repeated(Button b, uint16_t initialDelayMs, uint16_t repeatMs) {
  if (b >= BTN_COUNT) return false;
  if (pressed(b)) {
    lastRepeatMs_[b] = lastUpdateMs_;
    return true;
  }
  if (!stableState_[b]) return false;

  if ((lastUpdateMs_ - pressStartMs_[b]) >= initialDelayMs &&
      (lastUpdateMs_ - lastRepeatMs_[b]) >= repeatMs) {
    lastRepeatMs_[b] = lastUpdateMs_;
    return true;
  }
  return false;
}

int Input::axisX() const {
  int x = 0;
  if (held(BTN_LEFT))  x -= 1;
  if (held(BTN_RIGHT)) x += 1;
  return x;
}

int Input::axisY() const {
  int y = 0;
  if (held(BTN_UP))   y -= 1;
  if (held(BTN_DOWN)) y += 1;
  return y;
}

} // namespace sdk
