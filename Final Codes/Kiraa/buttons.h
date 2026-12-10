#pragma once
#define NUM_BUTTONS 10

struct Button {
  int pin;
  bool lastState;
  bool pressed;
  bool longPressFired;
  unsigned long pressStartTime;
};

Button buttons[NUM_BUTTONS] = { 
  {2,  HIGH, false, false, 0},   // PLAY
  {3,  HIGH, false, false, 0},   // NEXT
  {1,  HIGH, false, false, 0},   // PREVIOUS

  {35, HIGH, false, false, 0},   // WiFi
  {36, HIGH, false, false, 0},   // BT

  {42, HIGH, false, false, 0}, // BTN1
  {41, HIGH, false, false, 0}, // BTN2
  {40, HIGH, false, false, 0}, // BTN3
  {45, HIGH, false, false, 0}, // BTN4
  {46, HIGH, false, false, 0},  // BTN5

};

const unsigned long LONG_PRESS_THRESHOLD = 600;
const unsigned long DEBOUNCE_DELAY = 50;


void setupButtons() {
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttons[i].pin, INPUT_PULLUP);
  }
}

// =====================================
// BUTTON CHECK
// =====================================

int buttonCheck() {

  for (int i = 0; i < NUM_BUTTONS; i++) {

    bool currentState = digitalRead(buttons[i].pin);

    // ----- Press -----
    if (currentState == LOW &&
        buttons[i].lastState == HIGH) {

      delay(DEBOUNCE_DELAY);

      if (digitalRead(buttons[i].pin) == LOW) {
        buttons[i].pressStartTime = millis();
        buttons[i].pressed = true;
        buttons[i].longPressFired = false;
      }
    }

    // ----- Long Press -----
    if (buttons[i].pressed &&
        !buttons[i].longPressFired) {

      if (millis() - buttons[i].pressStartTime >= LONG_PRESS_THRESHOLD) {

        buttons[i].longPressFired = true;

        return NUM_BUTTONS + i;
      }
    }

    // ----- Release -----
    if (currentState == HIGH &&
        buttons[i].lastState == LOW) {

      delay(DEBOUNCE_DELAY);

      if (digitalRead(buttons[i].pin) == HIGH &&
          buttons[i].pressed) {

        unsigned long duration =
          millis() - buttons[i].pressStartTime;

        buttons[i].pressed = false;

        if (!buttons[i].longPressFired &&
            duration < LONG_PRESS_THRESHOLD) {

          return i;
        }
      }
    }

    buttons[i].lastState = currentState;
  }

  return -1;
}

void buttonValue()
{
  int event = buttonCheck();

  if (event == -1) return;

  int btn = event % NUM_BUTTONS;
  bool isLong = event >= NUM_BUTTONS;

  // Serial.print("Button ");
  // Serial.print(btn);

  // Serial.print(" -> ");

  // Serial.println(isLong ? "LONG" : "SHORT");
}

///////NEW/////
// =====================================================
// BT + WIFI PROGRAMMING CHORD
// =====================================================

const unsigned long CHORD_DEBOUNCE = 30;
const unsigned long CHORD_WINDOW = 300;
const unsigned long CHORD_MAX_PRESS = 600;

bool kiraChordInProgress = false;
bool kiraChordLockout = false;

int kiraFirstChordButton = 0; // 1 = WiFi, 2 = BT

unsigned long kiraFirstChordPress = 0;
unsigned long kiraChordStart = 0;

bool kiraWiFiStable = HIGH;
bool kiraBTStable = HIGH;

bool kiraWiFiRaw = HIGH;
bool kiraBTRaw = HIGH;

unsigned long kiraWiFiChangeTime = 0;
unsigned long kiraBTChangeTime = 0;

bool kiraUpdateChordButton(
  int pin,
  bool &rawState,
  bool &stableState,
  unsigned long &changeTime
) {
  bool raw = digitalRead(pin);
  unsigned long now = millis();

  if (raw != rawState) {
    rawState = raw;
    changeTime = now;
  }

  if (now - changeTime >= CHORD_DEBOUNCE &&
      stableState != rawState) {
    stableState = rawState;
    return true;
  }

  return false;
}

bool checkKiraProgrammingChord() {

  unsigned long now = millis();

  bool wifiChanged = kiraUpdateChordButton(
    35, kiraWiFiRaw, kiraWiFiStable, kiraWiFiChangeTime
  );

  bool btChanged = kiraUpdateChordButton(
    36, kiraBTRaw, kiraBTStable, kiraBTChangeTime
  );

  // Record the first button pressed
  if (wifiChanged && kiraWiFiStable == LOW &&
      kiraFirstChordButton == 0) {
    kiraFirstChordButton = 1;
    kiraFirstChordPress = now;
  }

  if (btChanged && kiraBTStable == LOW &&
      kiraFirstChordButton == 0) {
    kiraFirstChordButton = 2;
    kiraFirstChordPress = now;
  }

  // Detect both buttons pressed within the chord window
  if (!kiraChordInProgress &&
      kiraWiFiStable == LOW &&
      kiraBTStable == LOW &&
      kiraFirstChordButton != 0 &&
      now - kiraFirstChordPress <= CHORD_WINDOW) {

    kiraChordInProgress = true;
    kiraChordLockout = true;
    kiraChordStart = now;

    //Serial.println("[KIRA] Programming chord detected");
  }

  // Wait until both buttons are released
  if (kiraChordInProgress &&
      kiraWiFiStable == HIGH &&
      kiraBTStable == HIGH) {

    unsigned long duration = now - kiraChordStart;

    kiraChordInProgress = false;
    kiraFirstChordButton = 0;

    if (duration < CHORD_MAX_PRESS) {
      //Serial.println("[KIRA] Programming mode requested");
      return true;
    }

    kiraChordLockout = false;
  }

  // Reset an incomplete chord attempt
  if (!kiraChordInProgress &&
      kiraWiFiStable == HIGH &&
      kiraBTStable == HIGH) {
    kiraFirstChordButton = 0;
  }

  return false;
}
/////NEW-END///////
