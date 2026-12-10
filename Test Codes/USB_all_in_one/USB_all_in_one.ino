#include "USB.h"
#include "USBHIDConsumerControl.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"
#include <SPI.h>


USBHIDKeyboard Keyboard;
USBHIDConsumerControl Consumer;
USBHIDMouse Mouse;

////Display Definitions//////
#define TFT_CS     10
#define TFT_DC     9
#define TFT_RST    8
#define TFT_LED    7

#define TFT_WIDTH  240
#define TFT_HEIGHT 320

///////Volume & Brightness Definitions////////
#define VolCLK 15
#define VolDT  16
#define VolSW  17

#define BrightCLK 5
#define BrightDT  6
#define BrightSW  4

// Encoder state
// int lastCLK1;
// int lastCLK2;
uint8_t lastEncoded1 = 0;
uint8_t lastEncoded2 = 0;
volatile int encoderDelta1 = 0;
volatile int encoderDelta2 = 0;

// Button state
bool lastSW1 = HIGH;
bool lastSW2 = HIGH;
bool isMuted = false;  // Track mute state
bool isDim = false;  // Track Dim state
unsigned long lastButtonTime1 = 0;
unsigned long lastButtonTime2 = 0;
const unsigned long DEBOUNCE_DELAY = 50;

// Encoder debounce
// unsigned long lastEncoderTime = 0;
// const unsigned long ENCODER_DEBOUNCE = 2;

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

////////PPN Buttons Definitions ///////////
#define NUM_BUTTONS 3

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
  {1, HIGH, false, false, 0}  // PREVIOUS
};

/////////Scroll Encoders Definition////////
#define VERT_CLK 38 
#define VERT_DT  39  

#define HORZ_CLK 18  
#define HORZ_DT  21  

int lastVertCLK;
int lastHorzCLK;

/////////Display Function Start////////////
//--------------------------------

void writeCommand(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
}

void writeData(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data);
  digitalWrite(TFT_CS, HIGH);
}


void writeData16(uint16_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data >> 8);
  SPI.transfer(data & 0xFF);
  digitalWrite(TFT_CS, HIGH);
}


void initDisplay() {
  digitalWrite(TFT_LED, HIGH);

  digitalWrite(TFT_RST, HIGH);
  delay(100);
  digitalWrite(TFT_RST, LOW);
  delay(100);
  digitalWrite(TFT_RST, HIGH);
  delay(100);

  writeCommand(0x01);
  delay(150);

  writeCommand(0x11);
  delay(120);

  writeCommand(0x3A);
  writeData(0x55); // RGB565

  writeCommand(0x36);
  writeData(0x00); // orientation (change if needed)

  writeCommand(0x29);
  delay(100);
}


void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  writeCommand(0x2A);
  writeData16(x0);
  writeData16(x1);

  writeCommand(0x2B);
  writeData16(y0);
  writeData16(y1);

  writeCommand(0x2C);
}


void fillScreen(uint16_t color) {
  setWindow(0, 0, TFT_WIDTH - 1, TFT_HEIGHT - 1);

  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);

  for (uint32_t i = 0; i < TFT_WIDTH * TFT_HEIGHT; i++) {
    SPI.transfer(color >> 8);
    SPI.transfer(color & 0xFF);
  }

  digitalWrite(TFT_CS, HIGH);
}
//--------------------------------


void DisplayInit()
{
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_LED, OUTPUT);

  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_LED, HIGH);

  // ✅ Use FSPI pins explicitly
  SPI.begin(12, -1, 11, 10);
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  initDisplay();
}

////////Display Functions END ///////////


///////////Volume & Brightness Functions START////////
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
      Consumer.press(CONSUMER_CONTROL_MUTE);
      delay(10);
      Consumer.release();
    }
    
    // Now adjust volume
    if (delta > 0) {
      // CW - Volume Up
      Consumer.press(CONSUMER_CONTROL_VOLUME_DECREMENT);
      delay(5);
      Consumer.release();
    } else {
      // CCW - Volume Down
      Consumer.press(CONSUMER_CONTROL_VOLUME_INCREMENT);
      delay(5);
      Consumer.release();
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
      Consumer.press(CONSUMER_CONTROL_MUTE);
      delay(10);
      Consumer.release();
    }
  }
  
  lastSW1 = currentSW;
  
  delay(1);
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
      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
      delay(5);
      Consumer.release();
    } else {
      // CCW - BRIGHTNESS Down
      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_INCREMENT);
      delay(5);
      Consumer.release();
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
          Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
          delay(5);
          Consumer.release();
      }
    }
  }
  
  lastSW2 = currentSW;
  
  delay(1);
}

/////////Volume & Brightness Functions END//////////////

///////Buttons Functions Start///////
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

      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == LOW) {
        buttons[i].pressStartTime = millis();
        buttons[i].pressed = true;
        buttons[i].longPressFired = false;
      }
    }

    // ----- Long Press -----
    if (buttons[i].pressed &&
        !buttons[i].longPressFired) {

      if (millis() - buttons[i].pressStartTime >= longPressThreshold) {

        buttons[i].longPressFired = true;

        return 5 + i;
      }
    }

    // ----- Release -----
    if (currentState == HIGH &&
        buttons[i].lastState == LOW) {

      delay(debounceDelay);

      if (digitalRead(buttons[i].pin) == HIGH &&
          buttons[i].pressed) {

        unsigned long duration =
          millis() - buttons[i].pressStartTime;

        buttons[i].pressed = false;

        if (!buttons[i].longPressFired &&
            duration < longPressThreshold) {

          return i;
        }
      }
    }

    buttons[i].lastState = currentState;
  }

  return -1;
}



//////Buttons Functions end///////


/////////PPN  Buttons Functions START/////////////////
void PPN()
{
    int event = buttonCheck();

  if (event == -1) return;

  switch (event) {
    ////////Short Press////////
    // PLAY BUTTON
    case 0:

      Consumer.press(CONSUMER_CONTROL_PLAY_PAUSE);
      delay(5);
      Consumer.release();

      Serial.println("PLAY / PAUSE");
      break;

    // NEXT BUTTON
    case 1:

      Consumer.press(CONSUMER_CONTROL_SCAN_NEXT);
      delay(5);
      Consumer.release();

      Serial.println("NEXT TRACK");
      break;

    // PREVIOUS BUTTON
    case 2:

      Consumer.press(CONSUMER_CONTROL_SCAN_PREVIOUS);
      delay(5);
      Consumer.release();

      Serial.println("PREVIOUS TRACK");
      break;

    /////////Long Press/////////////
    // PLAY LONG
    case 5:

    Keyboard.press(KEY_LEFT_GUI);
    Keyboard.press('d');
    delay(50);
    Keyboard.releaseAll();
    Serial.println("SHOW DESKTOP");
    
    break;

    // NEXT LONG
    case 6:

      Mouse.click(MOUSE_FORWARD);

      Serial.println("FORWARD");
      break;

    // PREVIOUS LONG
    case 7:

      Mouse.click(MOUSE_BACKWARD);

      Serial.println("BACKWARD");
      break;
  }
}

///////////////PPN Buttons Function END////////////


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
      Mouse.move(0, 0, -1);
    else
      Mouse.move(0, 0, 1);
  }

  lastVertCLK = currentVertCLK;

  // ===== Encoder 4 =====

  int currentHorzCLK = digitalRead(HORZ_CLK);

  if (currentHorzCLK != lastHorzCLK &&
      currentHorzCLK == HIGH) {

    if (digitalRead(HORZ_DT) == currentHorzCLK)
      Mouse.move(0, 0, 0, 1);
    else
      Mouse.move(0, 0, 0, -1);
  }

  lastHorzCLK = currentHorzCLK;
}
/////////////Scroll Functions END/////////

/////HID INIT START///
void HidInit()
{
  USB.begin();
  delay(500);
  Consumer.begin();
  Mouse.begin();
  Keyboard.begin();
}

void setup() {
  Serial.begin(115200);
  HidInit();
  DisplayInit();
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
