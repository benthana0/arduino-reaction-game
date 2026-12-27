#include <SPI.h>
#include <RF24.h>

const byte buttons[] = {2, 3, 4};
const byte leds[] = {5, 6, 7};
const byte speaker = 8;
const byte potentiometer = A0;
const byte buttonCount = 3;

const int baseTones[] = {330, 440, 550};  // Red, yellow, green

// Set true for buttons wired between the input pin and GND.
const bool useInternalPullups = false;
const byte pressedState = useInternalPullups ? LOW : HIGH;
const byte releasedState = useInternalPullups ? HIGH : LOW;

const unsigned long reactionWindow = 2000;
const unsigned long roundDelay = 500;
const unsigned long debounceTime = 30;

unsigned long score = 0;
unsigned long startTime = 0;
unsigned long waitTime = 0;
byte activeLED = 0;
bool roundActive = false;

byte lastRawState[buttonCount];
byte stableState[buttonCount];
unsigned long lastChangeTime[buttonCount] = {0, 0, 0};

RF24 radio(9, 10);  // CE, CSN
const byte radioAddress[6] = "SCORE";
bool radioReady = false;

void beginScoreRadio() {
  radioReady = radio.begin();

  if (!radioReady) {
    Serial.println(F("Nano radio not detected. Check wiring and 3.3 V."));
    return;
  }

  radio.setDataRate(RF24_1MBPS);
  radio.setPayloadSize(sizeof(uint16_t));
  radio.openWritingPipe(radioAddress);
  radio.stopListening();
}

void sendScore(unsigned long total) {
  if (!radioReady) {
    Serial.println(F("TX skipped: Nano radio not initialized"));
    return;
  }

  const uint16_t payload = total > 9999UL ? 9999 : total;
  const bool acknowledged = radio.write(&payload, sizeof(payload));

  Serial.print(F("TX score: "));
  Serial.print(payload);
  Serial.println(acknowledged ? F(" ACK") : F(" NO ACK"));
}

void endRound() {
  digitalWrite(leds[activeLED], LOW);
  roundActive = false;
  waitTime = millis();
}

void setup() {
  Serial.begin(9600);

  for (byte i = 0; i < buttonCount; i++) {
    pinMode(buttons[i], useInternalPullups ? INPUT_PULLUP : INPUT);
    lastRawState[i] = releasedState;
    stableState[i] = releasedState;

    pinMode(leds[i], OUTPUT);
    digitalWrite(leds[i], LOW);
  }

  pinMode(speaker, OUTPUT);
  pinMode(potentiometer, INPUT);
  randomSeed(analogRead(A1));

  beginScoreRadio();
  sendScore(score);

  waitTime = millis();
  Serial.println(F("Reaction Game Started!"));
  Serial.println(F("Score: 0"));
}

void loop() {
  const unsigned long currentTime = millis();
  const int potValue = analogRead(potentiometer);
  const int pitchPercent = map(potValue, 0, 1023, 50, 400);

  if (roundActive && currentTime - startTime >= reactionWindow) {
    endRound();
    Serial.println(F("Time expired!"));
  }

  bool allReleased = true;

  for (byte i = 0; i < buttonCount; i++) {
    const byte reading = digitalRead(buttons[i]);

    if (reading != lastRawState[i]) {
      lastRawState[i] = reading;
      lastChangeTime[i] = currentTime;
    }

    if (reading != stableState[i] &&
        currentTime - lastChangeTime[i] >= debounceTime) {
      stableState[i] = reading;

      if (stableState[i] == pressedState && roundActive) {
        if (i != activeLED) {
          Serial.println(F("Wrong button!"));
        } else if (millis() - startTime < reactionWindow) {
          score += 100;

          const int frequency = (long)baseTones[i] * pitchPercent / 100;
          tone(speaker, frequency, 200);
          endRound();
          sendScore(score);

          Serial.print(F("Correct! Score: "));
          Serial.println(score);
          Serial.print(F("Tone: "));
          Serial.print(frequency);
          Serial.println(F(" Hz"));
        }
      }
    }

    if (lastRawState[i] == pressedState || stableState[i] == pressedState) {
      allReleased = false;
    }
  }

  if (!roundActive && allReleased && millis() - waitTime >= roundDelay) {
    activeLED = random(0, buttonCount);
    digitalWrite(leds[activeLED], HIGH);
    startTime = millis();
    roundActive = true;

    Serial.print(F("New round - LED: "));
    Serial.println(activeLED);
  }
}