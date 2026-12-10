#include "USB.h"
#include "USBHIDConsumerControl.h"

USBHIDConsumerControl Consumer;

#define CLK 5
#define DT  6
#define SW  4

// Encoder state
int lastCLK;
uint8_t lastEncoded = 0;
volatile int encoderDelta = 0;

// Button state
bool lastSW = HIGH;
bool isDim = false;  // Track Dim state
unsigned long lastButtonTime = 0;
const unsigned long DEBOUNCE_DELAY = 50;

// Encoder debounce
unsigned long lastEncoderTime = 0;
const unsigned long ENCODER_DEBOUNCE = 2;

void IRAM_ATTR encoderISR() {
  uint8_t clk = digitalRead(CLK);
  uint8_t dt = digitalRead(DT);
  uint8_t encoded = (clk << 1) | dt;
  uint8_t sum = (lastEncoded << 2) | encoded;
  
  // Valid CW transitions
  if (sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) {
    encoderDelta = 1;
  }
  // Valid CCW transitions
  if (sum == 0b1110 || sum == 0b0111 || sum == 0b0001 || sum == 0b1000) {
    encoderDelta = -1;
  }
  
  lastEncoded = encoded;
}

void setup() {
  Serial.begin(115200);
  
  pinMode(CLK, INPUT_PULLUP);
  pinMode(DT, INPUT_PULLUP);
  pinMode(SW, INPUT_PULLUP);
  
  // Initialize encoder state
  lastEncoded = (digitalRead(CLK) << 1) | digitalRead(DT);
  
  // Attach interrupts
  attachInterrupt(digitalPinToInterrupt(CLK), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(DT), encoderISR, CHANGE);
  
  USB.begin();
  delay(500);
  
  Consumer.begin();
  
  Serial.println("========================================");
  Serial.println("  BRIGHTNESS ENCODER - WITH TOGGLE Dim");
  Serial.println("  Press button: Toggle Dim");
  Serial.println("  Adjust BRIGHTNESS: Auto unDim");
  Serial.println("========================================");
  Serial.println();
  Serial.println("Dim: OFF");
}

void loop() {
  // ===== Encoder =====
  noInterrupts();
  int delta = encoderDelta;
  encoderDelta = 0;
  interrupts();
  
  if (delta != 0) {
    // If Dimd, unDim first
    if (isDim) {
      isDim = false;
      // Send Dim toggle to unDim
      for(int i = 0; i < 300; i++) {
          Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
          delay(5);
          Consumer.release();
      }
      Serial.println("UNDimD (by BRIGHTNESS change)");
    }
    
    // Now adjust BRIGHTNESS
    if (delta > 0) {
      // CW - BRIGHTNESS Up
      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
      delay(5);
      Consumer.release();
      Serial.println("VOL +");
    } else {
      // CCW - BRIGHTNESS Down
      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_INCREMENT);
      delay(5);
      Consumer.release();
      Serial.println("VOL -");
    }
  }
  
  // ===== Button - Toggle Dim =====
  bool currentSW = digitalRead(SW);
  
  if (lastSW == HIGH && currentSW == LOW) {
    if (millis() - lastButtonTime > DEBOUNCE_DELAY) {
      lastButtonTime = millis();
      
      // Toggle Dim state
      isDim = !isDim;
      
      // Send Dim command (toggles Dim on/off)
      for(int i = 0; i < 300; i++) {
          Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
          delay(5);
          Consumer.release();
      }
      
      if (isDim) {
        Serial.println("Dim: ON");
      } else {
        Serial.println("Dim: OFF");
      }
    }
  }
  
  lastSW = currentSW;
  
  delay(1);
}