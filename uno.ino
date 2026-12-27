#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10);  // CE, CSN
const byte radioAddress[6] = "SCORE";

const byte segmentPins[] = {2, 7, 4, 5, 6, 3, 8};  // A, B, C, D, E, F, G
const byte digitPins[] = {A0, A1, A2, A3};          // Left to right
const uint16_t placeValues[] = {1000, 100, 10, 1};

// Bit 0 controls segment A. Bit 6 controls segment G.
const byte segmentPatterns[] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66,  // 0 through 4
  0x6D, 0x7D, 0x07, 0x7F, 0x6F   // 5 through 9
};

uint16_t displayedScore = 0;
bool radioReady = false;

void refreshDisplay() {
  static byte activeDigit = 3;
  static unsigned long lastRefresh = 0;

  const unsigned long now = micros();
  if (now - lastRefresh < 2000UL) return;
  lastRefresh = now;

  digitalWrite(digitPins[activeDigit], HIGH);  // Turn off old digit
  activeDigit = (activeDigit + 1) % 4;

  const uint16_t place = placeValues[activeDigit];
  const byte numeral = (displayedScore / place) % 10;
  const bool showDigit = activeDigit == 3 || displayedScore >= place;
  const byte pattern = showDigit ? segmentPatterns[numeral] : 0;

  for (byte segment = 0; segment < 7; segment++) {
    digitalWrite(segmentPins[segment], (pattern >> segment) & 1);
  }

  digitalWrite(digitPins[activeDigit], LOW);  // Enable common cathode
}

void setup() {
  Serial.begin(9600);

  for (byte pin : digitPins) {
    digitalWrite(pin, HIGH);
    pinMode(pin, OUTPUT);
  }

  for (byte pin : segmentPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  radioReady = radio.begin();
  if (!radioReady) {
    Serial.println(F("Uno radio not detected. Check wiring and 3.3 V."));
    return;
  }

  radio.setDataRate(RF24_1MBPS);
  radio.setPayloadSize(sizeof(uint16_t));
  radio.openReadingPipe(1, radioAddress);
  radio.startListening();

  Serial.println(F("Waiting for score packets..."));
}

void loop() {
  refreshDisplay();

  if (radioReady && radio.available()) {
    uint16_t receivedScore;
    radio.read(&receivedScore, sizeof(receivedScore));
    Serial.print(F("RX raw score: "));
    Serial.println(receivedScore);

    if (receivedScore <= 9999) {
      displayedScore = receivedScore;
      Serial.print(F("Score: "));
      Serial.println(displayedScore);
    }
  }
}