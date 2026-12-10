#include <Arduino.h>
#include "HijelHID_BLEKeyboard.h"

// ============================================================
// Bluetooth HID
// ============================================================
HijelHID_BLEKeyboard bleKeyboard("KIRA", "KIRA", 100);
// ============================================================
// Bluetooth Device Switching
// GPIO 36 = Bluetooth device switch button
// ============================================================

bool bleRunning = false;

// ============================================================
// PPN BUTTONS DEFINITIONS
// Same button logic as wired mode
// ============================================================
///////Volume & Brightness Definitions////////
#define VolCLK 15
#define VolDT  16
#define VolSW  17

#define BrightCLK 5
#define BrightDT  6
#define BrightSW  4

/////////Scroll Encoders Definition////////
#define VERT_CLK 38 
#define VERT_DT  39  

#define HORZ_CLK 18  
#define HORZ_DT  21  

#define NUM_BUTTONS 4

const unsigned long longPressThreshold = 600;
const unsigned long debounceDelay = 50;

struct Button {
  int pin;
  bool lastState;
  bool pressed;
  bool longPressFired;
  unsigned long pressStartTime;
};

Button buttons[NUM_BUTTONS] = {
  {2, HIGH, false, false, 0}, // PLAY
  {3, HIGH, false, false, 0}, // NEXT
  {1, HIGH, false, false, 0}, // PREVIOUS
  {36, HIGH, false, false, 0}  // BT Switch
};

// Encoder state
uint8_t lastEncoded1 = 0;
uint8_t lastEncoded2 = 0;
volatile int encoderDelta1 = 0;
volatile int encoderDelta2 = 0;

// Button state
bool lastSW1 = HIGH;
bool lastSW2 = HIGH;
unsigned long lastButtonTime1 = 0;
unsigned long lastButtonTime2 = 0;
const unsigned long DEBOUNCE_DELAY = 50;
bool isMuted = false;
bool isDim=false;

int lastVertCLK;
int lastHorzCLK;

void IRAM_ATTR encoderISR() {
  uint8_t clk1 = digitalRead(VolCLK);
  uint8_t clk2 = digitalRead(BrightCLK);
  uint8_t dt1 = digitalRead(VolDT);
  uint8_t dt2 = digitalRead(BrightDT);
  uint8_t encoded1 = (clk1 << 1) | dt1;
  uint8_t encoded2 = (clk2 << 1) | dt2;
  uint8_t sum1 = (lastEncoded1 << 2) | encoded1;
  uint8_t sum2 = (lastEncoded2 << 2) | encoded2;
  
  // Valid CW transitions
  if (sum1 == 0b1101 || sum1 == 0b0100 || sum1 == 0b0010 || sum1 == 0b1011) {
    encoderDelta1 = 1;
  }
  // Valid CCW transitions
  if (sum1 == 0b1110 || sum1 == 0b0111 || sum1 == 0b0001 || sum1 == 0b1000) {
    encoderDelta1 = -1;
  }
  lastEncoded1 = encoded1;

  if (sum2 == 0b1101 || sum2 == 0b0100 || sum2 == 0b0010 || sum2 == 0b1011) {
    encoderDelta2 = 1;
  }
  // Valid CCW transitions
  if (sum2 == 0b1110 || sum2 == 0b0111 || sum2 == 0b0001 || sum2 == 0b1000) {
    encoderDelta2 = -1;
  }
  
  lastEncoded2 = encoded2;
}


// ============================================================
// BUTTON INITIALIZATION
// ============================================================

void setupButtons()
{
  for (int i = 0; i < NUM_BUTTONS; i++)
  {
    pinMode(buttons[i].pin, INPUT_PULLUP);
  }
}


// =====================================
// BUTTON CHECK
// Same press / long-press / release
// logic as wired mode
// =====================================

int buttonCheck()
{
  for (int i = 0; i < NUM_BUTTONS; i++)
  {
    bool currentState = digitalRead(buttons[i].pin);

    // ----- Press -----
    if (currentState == LOW &&
        buttons[i].lastState == HIGH)
    {
      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == LOW)
      {
        buttons[i].pressStartTime = millis();
        buttons[i].pressed = true;
        buttons[i].longPressFired = false;
      }
    }

    // ----- Long Press -----
    if (buttons[i].pressed &&
        !buttons[i].longPressFired)
    {
      if (millis() - buttons[i].pressStartTime >=
          longPressThreshold)
      {
        buttons[i].longPressFired = true;

        return 5 + i;
      }
    }

    // ----- Release -----
    if (currentState == HIGH &&
        buttons[i].lastState == LOW)
    {
      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == HIGH &&
          buttons[i].pressed)
      {
        unsigned long duration =
          millis() - buttons[i].pressStartTime;

        buttons[i].pressed = false;

        if (!buttons[i].longPressFired &&
            duration < longPressThreshold)
        {
          return i;
        }
      }
    }

    buttons[i].lastState = currentState;
  }

  return -1;
}


void PPN()
{
  int action = buttonCheck();

  if (action == -1) return;

  switch (action)
  {
    // =====================================
    // PLAY BUTTON
    // =====================================
    case 0:
      // Short press → Play / Pause
      bleKeyboard.tap(MEDIA_PLAY_PAUSE);
      break;

    // =====================================
    // NEXT BUTTON
    // =====================================
    case 1:
      // Short press → Next Track
      bleKeyboard.tap(MEDIA_NEXT_TRACK);
      break;

    // =====================================
    // PREVIOUS BUTTON
    // =====================================
    case 2:
      // Short press → Previous Track
      bleKeyboard.tap(MEDIA_PREV_TRACK);
      break;

    // =====================================
    // PLAY LONG PRESS
    // =====================================
    case 5:
      // Long press PLAY → Show Desktop
      bleKeyboard.tap(KEY_D, KEY_MOD_LGUI);
      break;

    // =====================================
    // NEXT LONG PRESS
    // =====================================
    case 6:
      // Long press NEXT → Mouse Forward
      bleKeyboard.mouseClick(MouseButton::Forward);
      break;

    // =====================================
    // PREVIOUS LONG PRESS
    // =====================================
    case 7:
      // Long press PREVIOUS → Mouse Backward
      bleKeyboard.mouseClick(MouseButton::Back);
      break;

    // =====================================
    // BT SWITCH LONG PRESS
    // =====================================
    case 8:
    // Long press BT Switch → Switch Bluetooth device
    bleKeyboard.switchToNextDevice();
    break;

  }
}


//volume Encoder 
void VolEncoder()
{
 pinMode(VolCLK, INPUT_PULLUP);
  pinMode(VolDT, INPUT_PULLUP);
  pinMode(VolSW, INPUT_PULLUP);
  
  // Initialize encoder state
  lastEncoded1 = (digitalRead(VolCLK) << 1) | digitalRead(VolDT);
  
  // Attach interrupts
  attachInterrupt(digitalPinToInterrupt(VolCLK), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(VolDT), encoderISR, CHANGE);
}

void VolControl()
{
  noInterrupts();
  int delta = encoderDelta1;
  encoderDelta1 = 0;
  interrupts();
  
  if (delta != 0) {
    // If muted, unmute first
    if (isMuted) {
      isMuted = false;
      // Send mute toggle to unmute
      bleKeyboard.tap(MEDIA_MUTE);
    }
    
    // Now adjust volume
    if (delta > 0) {
      // CW - Volume Up
      bleKeyboard.tap(MEDIA_VOLUME_DOWN);
    } else {
      // CCW - Volume Down
      bleKeyboard.tap(MEDIA_VOLUME_UP);
    }
  }
  
  // ===== Button - Toggle Mute =====
  bool currentSW = digitalRead(VolSW);
  
  if (lastSW1 == HIGH && currentSW == LOW) {
    if (millis() - lastButtonTime1 > DEBOUNCE_DELAY) {
      lastButtonTime1 = millis();
      
      // Toggle mute state
      isMuted = !isMuted;
      
      // Send mute command (toggles mute on/off)
      bleKeyboard.tap(MEDIA_MUTE);
    }
  }
  
  lastSW1 = currentSW;
  
  delay(1);
}

//Brightness Encoder 
void BrightEncoder()
{
 pinMode(BrightCLK, INPUT_PULLUP);
  pinMode(BrightDT, INPUT_PULLUP);
  pinMode(BrightSW, INPUT_PULLUP);
  
  // Initialize encoder state
  lastEncoded2 = (digitalRead(BrightCLK) << 1) | digitalRead(BrightDT);
  
  // Attach interrupts
  attachInterrupt(digitalPinToInterrupt(BrightCLK), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(BrightDT), encoderISR, CHANGE);
}

void BrightControl()
{
  noInterrupts();
  int delta = encoderDelta2;
  encoderDelta2 = 0;
  interrupts();
  
  if (delta != 0) {
    if (isDim) {
      isDim = false;
    }
    
    // Now adjust BRIGHTNESS
    if (delta > 0) {
      // CW - BRIGHTNESS Up
      bleKeyboard.tap(MEDIA_BRIGHTNESS_DOWN);
    } else {
      // CCW - BRIGHTNESS Down
      bleKeyboard.tap(MEDIA_BRIGHTNESS_UP);
    }
  }
  
  // ===== Button - Toggle Dim =====
  bool currentSW = digitalRead(BrightSW);
  
  if (lastSW2 == HIGH && currentSW == LOW) {
    if (millis() - lastButtonTime2 > DEBOUNCE_DELAY) {
      lastButtonTime2 = millis();
      
      // Toggle Dim state
      isDim = !isDim;
      
      // Send Dim command (toggles Dim on/off)
      for(int i = 0; i < 300; i++) {
        bleKeyboard.tap(MEDIA_BRIGHTNESS_DOWN);
      }
    }
  }
  
  lastSW2 = currentSW;
  
  delay(1);
}

/////////Scroll Functions Start/////////
void ScrollInit()
{
  pinMode(VERT_CLK, INPUT_PULLUP);
  pinMode(VERT_DT, INPUT_PULLUP);

  pinMode(HORZ_CLK, INPUT_PULLUP);
  pinMode(HORZ_DT, INPUT_PULLUP);

  lastVertCLK = digitalRead(VERT_CLK);
  lastHorzCLK = digitalRead(HORZ_CLK);
}

void Scroll()
{
  int currentVertCLK = digitalRead(VERT_CLK);

  if (currentVertCLK != lastVertCLK &&
      currentVertCLK == HIGH) {

    if (digitalRead(VERT_DT) == currentVertCLK)
      bleKeyboard.mouseScroll(-1);
    else
      bleKeyboard.mouseScroll(1);
  }

  lastVertCLK = currentVertCLK;

  // ===== Encoder 4 =====

  int currentHorzCLK = digitalRead(HORZ_CLK);

  if (currentHorzCLK != lastHorzCLK &&
      currentHorzCLK == HIGH) {

    if (digitalRead(HORZ_DT) == currentHorzCLK)
      bleKeyboard.mouseScrollH(1);
    else
      bleKeyboard.mouseScrollH(-1);
  }

  lastHorzCLK = currentHorzCLK;
}
/////////////Scroll Functions END/////////

void setup()
{
    Serial.begin(115200);
    delay(1000);
    setupButtons();
    // Start Bluetooth HID
    bleKeyboard.begin();
    bleRunning = true;
    VolEncoder();
    BrightEncoder();
    setupButtons();
    ScrollInit();
}

void loop()
{
  VolControl();
  BrightControl();
  PPN();
  Scroll();
}