#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"

VR myVR(2, 3);           // 2: Arduino RX <- module TXD, 3: Arduino TX -> module RXD

const uint8_t RELAY_PIN = 7;

// Relay logic
const bool RELAY_ACTIVE_LOW = true;
inline void relayOn()  { digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? LOW  : HIGH); }
inline void relayOff() { digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW); }

uint8_t buf[64];

bool pumpRunning = false;
unsigned long pumpStartedMs = 0;
const unsigned long RUN_MS = 15000UL;

// 👇 Put your 9 names here in order
const char* personNames[] = {
  "Darren",   // Person 1 → records 0–9
  "Bunda",    // Person 2 → records 10–19
  "Dreamy",   // Person 3 → records 20–29
  "Yoonchae", // Person 4 → records 30–39
  "Megan",    // Person 5 → records 40–49
  "Sophia",   // Person 6 → records 50–59
  "Nissan",   // Person 7 → records 60–69
  "PunoNgSaging",  // Person 8 → records 70–79
  "Hollowblocks"   // Person 9 → records 80–89
};

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  relayOff();

  Serial.begin(115200);
  myVR.begin(9600);       // VR3 default baud

  delay(100);
  myVR.clear();           // clear recognizer slots

  // Load all trained records (0–89)
  for (uint8_t i = 0; i < 90; i++) {
    myVR.load(i);
  }

  Serial.println(F("VR3 ready. Records 0–89 loaded."));
  Serial.println(F("Each person has 10 slots: 0–4 ON, 5–9 STOP, etc."));
}

void loop() {
  int ret = myVR.recognize(buf, 50);
  if (ret > 0) {
    uint8_t rec = buf[1];

    // Determine which group this record belongs to
    uint8_t group = rec / 10;     // 0=Person1, 1=Person2, etc.
    uint8_t index = rec % 10;     // 0–4 = ON, 5–9 = STOP

    const char* name = personNames[group]; // get their name

    if (index <= 4) { // ON command
      if (!pumpRunning) {
        pumpRunning = true;
        pumpStartedMs = millis();
        relayOn();
        Serial.print(F("✅ Pump ON by "));
        Serial.print(name);
        Serial.print(F(" (record #"));
        Serial.print(rec);
        Serial.println(F(")"));
      } else {
        Serial.print(F("⚠️ Pump already running ("));
        Serial.print(name);
        Serial.println(F(" tried to turn ON again)"));
      }
    }
    else { // STOP command
      if (pumpRunning) {
        pumpRunning = false;
        relayOff();
        Serial.print(F("🛑 Pump STOP by "));
        Serial.print(name);
        Serial.print(F(" (record #"));
        Serial.print(rec);
        Serial.println(F(")"));
      } else {
        Serial.print(F("⚠️ Pump already OFF ("));
        Serial.print(name);
        Serial.println(F(" tried to stop it)"));
      }
    }
  }

  // Auto-off after 15 seconds
  if (pumpRunning && (millis() - pumpStartedMs >= RUN_MS)) {
    pumpRunning = false;
    relayOff();
    Serial.println(F("⏱ Pump AUTO-OFF (15s elapsed)"));
  }
}
