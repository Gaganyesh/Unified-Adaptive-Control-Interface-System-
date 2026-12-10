#include "USB.h"
#include "USBHIDConsumerControl.h"

USBHIDConsumerControl Consumer;

#define CLK 15
#define DT  16
#define SW  17

// Encoder state
int lastCLK;
uint8_t lastEncoded = 0;
volatile int encoderDelta = 0;

// Button state
bool lastSW = HIGH;
bool isMuted = false;  // Track mute state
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
  Serial.println("  VOLUME ENCODER - WITH TOGGLE MUTE");
  Serial.println("  Press button: Toggle mute");
  Serial.println("  Adjust volume: Auto unmute");
  Serial.println("========================================");
  Serial.println();
  Serial.println("Mute: OFF");
}

void loop() {
  // ===== Encoder =====
  noInterrupts();
  int delta = encoderDelta;
  encoderDelta = 0;
  interrupts();
  
  if (delta != 0) {
    // If muted, unmute first
    if (isMuted) {
      isMuted = false;
      // Send mute toggle to unmute
      Consumer.press(CONSUMER_CONTROL_MUTE);
      delay(10);
      Consumer.release();
      Serial.println("UNMUTED (by volume change)");
    }
    
    // Now adjust volume
    if (delta > 0) {
      // CW - Volume Up
      Consumer.press(CONSUMER_CONTROL_VOLUME_DECREMENT);
      delay(5);
      Consumer.release();
      Serial.println("VOL +");
    } else {
      // CCW - Volume Down
      Consumer.press(CONSUMER_CONTROL_VOLUME_INCREMENT);
      delay(5);
      Consumer.release();
      Serial.println("VOL -");
    }
  }
  
  // ===== Button - Toggle Mute =====
  bool currentSW = digitalRead(SW);
  
  if (lastSW == HIGH && currentSW == LOW) {
    if (millis() - lastButtonTime > DEBOUNCE_DELAY) {
      lastButtonTime = millis();
      
      // Toggle mute state
      isMuted = !isMuted;
      
      // Send mute command (toggles mute on/off)
      Consumer.press(CONSUMER_CONTROL_MUTE);
      delay(10);
      Consumer.release();
      
      if (isMuted) {
        Serial.println("MUTE: ON");
      } else {
        Serial.println("MUTE: OFF");
      }
    }
  }
  
  lastSW = currentSW;
  
  delay(1);
}