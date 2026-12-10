#define NUM_BUTTONS 10

const unsigned long longPressThreshold = 600;
const unsigned long debounceDelay = 50;

// ================= STRUCT =================
struct Button {
  int pin;
  bool lastState;
  bool pressed;
  bool longPressFired;
  unsigned long pressStartTime;
};

// ================= BUTTONS =================

Button buttons[NUM_BUTTONS] = {
  {2,  HIGH, false, false, 0}, // PLAY
  {3,  HIGH, false, false, 0}, // NEXT
  {1,  HIGH, false, false, 0}, // PREV

  {35,  HIGH, false, false, 0}, // BT
  {36,  HIGH, false, false, 0}, // WIFI

  {42, HIGH, false, false, 0}, // BTN1
  {41, HIGH, false, false, 0}, // BTN2
  {40, HIGH, false, false, 0}, // BTN3
  {45, HIGH, false, false, 0}, // BTN4
  {46, HIGH, false, false, 0}  // BTN5
};

// ================= SETUP =================

void setupButtons() {

  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttons[i].pin, INPUT_PULLUP);
  }
}

// ================= CHECK =================

int buttonCheck() {

  for (int i = 0; i < NUM_BUTTONS; i++) {

    bool currentState = digitalRead(buttons[i].pin);

    if (currentState == LOW &&
        buttons[i].lastState == HIGH) {

      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == LOW) {

        buttons[i].pressStartTime = millis();
        buttons[i].pressed = true;
        buttons[i].longPressFired = false;
      }
    }

    if (buttons[i].pressed &&
        !buttons[i].longPressFired) {

      if (millis() - buttons[i].pressStartTime >= longPressThreshold) {

        buttons[i].longPressFired = true;

        return NUM_BUTTONS + i;
      }
    }

    if (currentState == HIGH &&
        buttons[i].lastState == LOW) {

      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == HIGH &&
          buttons[i].pressed) {

        unsigned long pressDuration =
          millis() - buttons[i].pressStartTime;

        buttons[i].pressed = false;

        if (!buttons[i].longPressFired &&
            pressDuration < longPressThreshold) {

          return i;
        }
      }
    }

    buttons[i].lastState = currentState;
  }

  return -1;
}

// ================= MAIN =================

void setup() {

  Serial.begin(115200);

  setupButtons();

  Serial.println("Button Test Ready");
}

void loop() {

  int event = buttonCheck();

  if (event == -1) return;

  int btn = event % NUM_BUTTONS;
  bool isLong = event >= NUM_BUTTONS;

  Serial.print("Button ");
  Serial.print(btn);

  Serial.print(" -> ");

  Serial.println(isLong ? "LONG" : "SHORT");
}





case 0:
      // Short press → Play / Pause
      bleKeyboard.tap(MEDIA_PLAY_PAUSE);
      break;

    // =====================================
    // NEXT BUTTON
    // =====================================
    case 1:
      // Short press → PREV Track
      bleKeyboard.tap(MEDIA_PREV_TRACK);
      break;

    // =====================================
    // PREVIOUS BUTTON
    // =====================================
    case 2:
      // Short press → NEXT Track
      bleKeyboard.tap(MEDIA_NEXT_TRACK);
      break;

    // =====================================
    // PLAY LONG PRESS
    // =====================================
    case 10:
      // Long press PLAY → Show Desktop
      bleKeyboard.tap(KEY_D, KEY_MOD_LGUI);
      break;

    // =====================================
    // NEXT LONG PRESS
    // =====================================
    case 12:
      // Long press NEXT → Mouse Forward
      bleKeyboard.mouseClick(MouseButton::Forward);
      break;

    // =====================================
    // PREVIOUS LONG PRESS
    // =====================================
    case 11:
      // Long press PREVIOUS → Mouse Backward
      bleKeyboard.mouseClick(MouseButton::Back);
      break;

    // =====================================
    // BT SWITCH LONG PRESS
    // =====================================
    case 14:
    // Long press BT Switch → Switch Bluetooth device
    bleKeyboard.switchToNextDevice();
    break;