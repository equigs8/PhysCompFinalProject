#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_system.h>

// PCB / Hardware display pins
static constexpr int PIN_TFT_CS   = 5;
static constexpr int PIN_TFT_DC   = 4;
static constexpr int PIN_TFT_MOSI = 11;
static constexpr int PIN_TFT_SCK  = 12;
static constexpr int PIN_TFT_MISO = 13; // Unconnected on PCB J2 Pin 9 unless jumpered
static constexpr int PIN_TFT_RST  = -1; // Tied to ESP32 RST on PCB J2 Pin 4
static constexpr int PIN_BOOT_BTN = 0;  // Onboard BOOT button on ESP32-S3-DevKitC-1

struct NamedPin {
  const char* name;
  int gpio;
};

static const NamedPin SPI_PINS[] = {
  { "CS   (J2-3)", PIN_TFT_CS   },
  { "DC   (J2-5)", PIN_TFT_DC   },
  { "MOSI (J2-6)", PIN_TFT_MOSI },
  { "SCK  (J2-7)", PIN_TFT_SCK  },
  { "MISO (opt) ", PIN_TFT_MISO },
};
static constexpr int NUM_SPI_PINS = sizeof(SPI_PINS) / sizeof(SPI_PINS[0]);

static const NamedPin BTN_PINS[] = {
  { "UP",        45 },
  { "DOWN",       2 },
  { "LEFT",      48 },
  { "RIGHT",      1 },
  { "HOME",      40 },
  { "BTN_A",     41 },
  { "SEL_16",    16 },
  { "SEL_39",    39 },
  { "BTN_B_17",  17 },
  { "BTN_B_42",  42 },
  { "CENTER_47", 47 },
};
static constexpr int NUM_BTN_PINS = sizeof(BTN_PINS) / sizeof(BTN_PINS[0]);

static bool prevBtnState[NUM_BTN_PINS];
static bool toggleMode = false;
static bool seqProbeMode = false;
static bool manualCycleMode = false;
static int manualStep = 0; // 0=CS, 1=DC, 2=MOSI, 3=SCK, 4=ALL ON, 5=ALL OFF

void printResetReason() {
  esp_reset_reason_t r = esp_reset_reason();
  Serial.print("Reset reason: ");
  switch (r) {
    case ESP_RST_POWERON:  Serial.println("POWERON"); break;
    case ESP_RST_SW:       Serial.println("SW"); break;
    case ESP_RST_PANIC:    Serial.println("PANIC"); break;
    case ESP_RST_INT_WDT:  Serial.println("INT_WDT"); break;
    case ESP_RST_TASK_WDT: Serial.println("TASK_WDT"); break;
    case ESP_RST_BROWNOUT: Serial.println("BROWNOUT"); break;
    default:               Serial.println((int)r); break;
  }
}

void prepareProbeOutputs() {
  SPI.end();
  pinMode(PIN_TFT_CS, OUTPUT);
  pinMode(PIN_TFT_DC, OUTPUT);
  pinMode(PIN_TFT_MOSI, OUTPUT);
  pinMode(PIN_TFT_SCK, OUTPUT);
}

void applyManualStep(int step) {
  manualStep = ((step % 6) + 6) % 6;
  prepareProbeOutputs();

  const int pins[4] = { PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK };
  for (int i = 0; i < 4; i++) {
    bool hi = (manualStep == 4) || (manualStep == i);
    digitalWrite(pins[i], hi ? HIGH : LOW);
  }

  switch (manualStep) {
    case 0: Serial.println("\n>>> [PIN 1/6] HIGH: CS   (GPIO  5 / J2-3)  [others LOW]"); break;
    case 1: Serial.println("\n>>> [PIN 2/6] HIGH: DC   (GPIO  4 / J2-5)  [others LOW]"); break;
    case 2: Serial.println("\n>>> [PIN 3/6] HIGH: MOSI (GPIO 11 / J2-6)  [others LOW]"); break;
    case 3: Serial.println("\n>>> [PIN 4/6] HIGH: SCK  (GPIO 12 / J2-7)  [others LOW]"); break;
    case 4: Serial.println("\n>>> [PIN 5/6] HIGH: ALL 4 SPI PINS (CS, DC, MOSI, SCK)"); break;
    case 5: Serial.println("\n>>> [PIN 6/6] LOW:  ALL 4 SPI PINS OFF"); break;
  }
  Serial.println("    Tap ESP32 BOOT button (or send 'n' / Space) for next pin.");
}

void runPinElectricalCheck() {
  Serial.println("\n=== [1] SPI PIN ELECTRICAL & SHORT CHECK ===");
  SPI.end();

  for (int i = 0; i < NUM_SPI_PINS; i++) {
    int p = SPI_PINS[i].gpio;
    pinMode(p, INPUT_PULLUP);
    delay(5);
    int hi = digitalRead(p);

    pinMode(p, INPUT_PULLDOWN);
    delay(5);
    int lo = digitalRead(p);

    pinMode(p, INPUT);

    Serial.printf("  GPIO %2d %-12s | PULLUP=%d PULLDOWN=%d  -> ", p, SPI_PINS[i].name, hi, lo);
    if (hi == 1 && lo == 0) {
      Serial.println("OK (free / normal input)");
    } else if (hi == 0 && lo == 0) {
      Serial.println("WARN: STUCK LOW (short to GND or strong pull-down!)");
    } else if (hi == 1 && lo == 1) {
      Serial.println("WARN: STUCK HIGH (short to 3V3 or strong pull-up!)");
    } else {
      Serial.println("WARN: UNEXPECTED");
    }
  }

  bool anyShort = false;
  for (int i = 0; i < NUM_SPI_PINS; i++) {
    for (int k = 0; k < NUM_SPI_PINS; k++) {
      pinMode(SPI_PINS[k].gpio, INPUT_PULLUP);
    }
    pinMode(SPI_PINS[i].gpio, OUTPUT);
    digitalWrite(SPI_PINS[i].gpio, LOW);
    delay(5);

    for (int j = i + 1; j < NUM_SPI_PINS; j++) {
      if (digitalRead(SPI_PINS[j].gpio) == LOW) {
        Serial.printf("  [SHORT!] GPIO %d (%s) <-> GPIO %d (%s)\n",
                      SPI_PINS[i].gpio, SPI_PINS[i].name,
                      SPI_PINS[j].gpio, SPI_PINS[j].name);
        anyShort = true;
      }
    }
    pinMode(SPI_PINS[i].gpio, INPUT);
  }
  if (!anyShort) {
    Serial.println("  Cross-pin short check: OK (no shorts between SPI pins)");
  }
}

void runSoftwareSpiTest() {
  Serial.println("\n=== [2] SOFTWARE (BIT-BANG) SPI TEST ===");
  Serial.println("  Pins: CS=5, DC=4, MOSI=11, SCK=12, RST=-1");
  SPI.end();

  Adafruit_ILI9341 swTft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK, PIN_TFT_RST, PIN_TFT_MISO);
  swTft.begin();
  swTft.setRotation(3);

  Serial.println("  [SW-SPI] Filling BLACK...");
  swTft.fillScreen(ILI9341_BLACK);
  delay(800);

  Serial.println("  [SW-SPI] Filling RED...");
  swTft.fillScreen(ILI9341_RED);
  swTft.setTextColor(ILI9341_WHITE);
  swTft.setTextSize(3);
  swTft.setCursor(30, 100);
  swTft.print("SW SPI OK!");
  delay(800);

  Serial.println("  [SW-SPI] Filling BLUE...");
  swTft.fillScreen(ILI9341_BLUE);
  swTft.setCursor(30, 100);
  swTft.print("SW SPI BLUE");
  delay(500);
  Serial.println("  [SW-SPI] Done.");
}

void runHardwareSpiTest(uint32_t freqHz, bool readBack) {
  Serial.printf("\n=== [3] HARDWARE SPI TEST @ %lu Hz ===\n", (unsigned long)freqHz);
  SPI.end();
  bool ok = SPI.begin(PIN_TFT_SCK, PIN_TFT_MISO, PIN_TFT_MOSI, -1);
  Serial.printf("  SPI.begin(SCK=%d, MISO=%d, MOSI=%d, SS=-1) -> %s\n",
                PIN_TFT_SCK, PIN_TFT_MISO, PIN_TFT_MOSI, ok ? "OK" : "FAILED");

  Adafruit_ILI9341 hwTft(&SPI, PIN_TFT_DC, PIN_TFT_CS, PIN_TFT_RST);
  hwTft.begin(freqHz);
  hwTft.setRotation(3);

  if (readBack) {
    uint8_t rdmode  = hwTft.readcommand8(ILI9341_RDMODE);
    uint8_t rdmad   = hwTft.readcommand8(ILI9341_RDMADCTL);
    uint8_t rdpix   = hwTft.readcommand8(ILI9341_RDPIXFMT);
    uint8_t rdimg   = hwTft.readcommand8(ILI9341_RDIMGFMT);
    uint8_t rddiag  = hwTft.readcommand8(ILI9341_RDSELFDIAG);
    Serial.printf("  ILI9341 Readback (requires SDO/MISO->GPIO13):\n");
    Serial.printf("    Power Mode (0x0A): 0x%02X  (expected 0x9C)\n", rdmode);
    Serial.printf("    MADCTL     (0x0B): 0x%02X\n", rdmad);
    Serial.printf("    Pixel Fmt  (0x0C): 0x%02X  (expected 0x05)\n", rdpix);
    Serial.printf("    Image Fmt  (0x0D): 0x%02X\n", rdimg);
    Serial.printf("    Self Diag  (0x0F): 0x%02X  (expected 0xC0)\n", rddiag);
    if ((rdmode == 0x00 && rdpix == 0x00 && rddiag == 0x00) ||
        (rdmode == 0xFF && rdpix == 0xFF && rddiag == 0xFF)) {
      Serial.println("    -> All 0x00/0xFF (normal if J2 Pin 9 SDO/MISO is not wired to GPIO13).");
    }
  }

  Serial.println("  [HW-SPI] Filling GREEN...");
  hwTft.fillScreen(ILI9341_GREEN);
  hwTft.setTextColor(ILI9341_BLACK);
  hwTft.setTextSize(3);
  hwTft.setCursor(20, 100);
  hwTft.printf("HW %luM OK", (unsigned long)(freqHz / 1000000));
  delay(800);

  Serial.println("  [HW-SPI] Filling BLACK + white border...");
  hwTft.fillScreen(ILI9341_BLACK);
  hwTft.drawRect(0, 0, 320, 240, ILI9341_WHITE);
  hwTft.setTextColor(ILI9341_YELLOW);
  hwTft.setCursor(25, 105);
  hwTft.printf("HW SPI %lu Hz", (unsigned long)freqHz);
  Serial.println("  [HW-SPI] Done.");
}

void printButtons() {
  Serial.println("\n=== BUTTON SNAPSHOT (LOW = PRESSED) ===");
  for (int i = 0; i < NUM_BTN_PINS; i++) {
    int v = digitalRead(BTN_PINS[i].gpio);
    prevBtnState[i] = (v == LOW);
    Serial.printf("  %-10s (GPIO %2d): %s\n", BTN_PINS[i].name, BTN_PINS[i].gpio,
                  v == LOW ? "LOW  [PRESSED!]" : "HIGH (released)");
  }
}

void printMenu() {
  Serial.println("\n--- Interactive Commands (send a single char) ---");
  Serial.println("  n / Space / BOOT btn = Step to NEXT pin (CS -> DC -> MOSI -> SCK -> ALL ON -> ALL OFF)");
  Serial.println("  c/d/m/k              = Jump directly to CS(5) / DC(4) / MOSI(11) / SCK(12)");
  Serial.println("  1 = Pin electrical & short check");
  Serial.println("  2 = Software SPI color test (BLACK / RED / BLUE)");
  Serial.println("  3 = Hardware SPI 1 MHz test + MISO readback");
  Serial.println("  4 = Hardware SPI 16 MHz test");
  Serial.println("  5 = Blink all 4 SPI pins together (1 Hz)");
  Serial.println("  6 = Auto-cycle pins one by one (every 2.5s)");
  Serial.println("  b = Print all button states");
  Serial.println("-------------------------------------------------");
}

void setup() {
  Serial.begin(115200);
  delay(600);

  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);

  Serial.println("\n=================================================");
  Serial.println("  ESP32-S3 HANDHELD DISPLAY DIAGNOSTIC");
  Serial.println("=================================================");
  Serial.printf("Chip: %s rev %d | Cores: %d | CPU: %d MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(), ESP.getCpuFreqMHz());
  Serial.printf("Flash: %u KB | PSRAM: %s (%u KB)\n",
                ESP.getFlashChipSize() / 1024,
                psramFound() ? "FOUND" : "NOT FOUND",
                ESP.getPsramSize() / 1024);
  printResetReason();

  for (int i = 0; i < NUM_BTN_PINS; i++) {
    pinMode(BTN_PINS[i].gpio, INPUT_PULLUP);
  }

  runPinElectricalCheck();
  printMenu();

  // Start immediately in manual pin-cycle mode on Pin 1 (CS = GPIO 5)
  manualCycleMode = true;
  applyManualStep(0);
}

void loop() {
  // Onboard BOOT button (GPIO 0) steps to the next pin
  static bool prevBootDown = false;
  static unsigned long lastBootMs = 0;
  bool bootDown = (digitalRead(PIN_BOOT_BTN) == LOW);
  if (bootDown && !prevBootDown && (millis() - lastBootMs > 250)) {
    lastBootMs = millis();
    toggleMode = false;
    seqProbeMode = false;
    if (!manualCycleMode) {
      manualCycleMode = true;
      applyManualStep(0);
    } else {
      applyManualStep(manualStep + 1);
    }
  }
  prevBootDown = bootDown;

  if (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') return;
    toggleMode = false;
    seqProbeMode = false;
    switch (c) {
      case 'n':
      case 'N':
      case ' ':
        if (!manualCycleMode) {
          manualCycleMode = true;
          applyManualStep(0);
        } else {
          applyManualStep(manualStep + 1);
        }
        break;
      case 'c':
      case 'C':
        manualCycleMode = true;
        applyManualStep(0);
        break;
      case 'd':
      case 'D':
        manualCycleMode = true;
        applyManualStep(1);
        break;
      case 'm':
      case 'M':
        manualCycleMode = true;
        applyManualStep(2);
        break;
      case 'k':
      case 'K':
        manualCycleMode = true;
        applyManualStep(3);
        break;
      case '1':
        manualCycleMode = false;
        runPinElectricalCheck();
        break;
      case '2':
        manualCycleMode = false;
        runSoftwareSpiTest();
        break;
      case '3':
        manualCycleMode = false;
        runHardwareSpiTest(1000000, true);
        break;
      case '4':
        manualCycleMode = false;
        runHardwareSpiTest(16000000, false);
        break;
      case '5':
        manualCycleMode = false;
        toggleMode = true;
        prepareProbeOutputs();
        Serial.println("\n[5] Slow 1 Hz pin-probe mode ON (send any char or tap BOOT to stop)");
        break;
      case '6':
        manualCycleMode = false;
        seqProbeMode = true;
        prepareProbeOutputs();
        digitalWrite(PIN_TFT_CS, LOW);
        digitalWrite(PIN_TFT_DC, LOW);
        digitalWrite(PIN_TFT_MOSI, LOW);
        digitalWrite(PIN_TFT_SCK, LOW);
        Serial.println("\n[6] Auto-cycle mode ON: CS -> DC -> MOSI -> SCK every 2.5s (send any char or tap BOOT to stop)");
        break;
      case 'b':
      case 'B':
        printButtons();
        break;
      default:
        printMenu();
        break;
    }
  }

  // Live button edge monitor
  static unsigned long lastBtnPoll = 0;
  if (millis() - lastBtnPoll >= 40) {
    lastBtnPoll = millis();
    for (int i = 0; i < NUM_BTN_PINS; i++) {
      bool down = (digitalRead(BTN_PINS[i].gpio) == LOW);
      if (down != prevBtnState[i]) {
        prevBtnState[i] = down;
        Serial.printf("[BTN] %-10s (GPIO %2d) -> %s\n",
                      BTN_PINS[i].name, BTN_PINS[i].gpio,
                      down ? "PRESSED" : "released");
      }
    }
  }

  // Slow toggle mode for multimeter/LED probing on J2
  if (toggleMode) {
    static unsigned long lastToggle = 0;
    static int step = 0;
    if (millis() - lastToggle >= 1000) {
      lastToggle = millis();
      bool hi = (step & 1) == 0;
      digitalWrite(PIN_TFT_CS,   hi);
      digitalWrite(PIN_TFT_DC,   hi);
      digitalWrite(PIN_TFT_MOSI, hi);
      digitalWrite(PIN_TFT_SCK,  hi);
      Serial.printf("[PROBE] CS(5), DC(4), MOSI(11), SCK(12) -> %s (%.1fV)\n",
                    hi ? "HIGH" : "LOW ", hi ? 3.3f : 0.0f);
      step++;
    }
  }

  // Auto-cycle single-pin probe mode for LED wire-order verification
  if (seqProbeMode) {
    static unsigned long lastSeq = 0;
    static int seqIdx = 0;
    if (millis() - lastSeq >= 2500) {
      lastSeq = millis();
      const int pins[4] = { PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_MOSI, PIN_TFT_SCK };
      const char* names[4] = { "CS (GPIO 5)", "DC (GPIO 4)", "MOSI (GPIO 11)", "SCK (GPIO 12)" };
      for (int i = 0; i < 4; i++) {
        digitalWrite(pins[i], i == seqIdx ? HIGH : LOW);
      }
      Serial.printf("[AUTO] HIGH -> %s\n", names[seqIdx]);
      seqIdx = (seqIdx + 1) % 4;
    }
  }
}
