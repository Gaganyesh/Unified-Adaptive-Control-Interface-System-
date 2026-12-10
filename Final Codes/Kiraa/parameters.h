#pragma once
///////Volume & Brightness Definitions////////
#define VolCLK 15
#define VolDT  16
#define VolSW  17

#define BrightCLK 5
#define BrightDT  6
#define BrightSW  4
// Encoder state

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

/////////Scroll Encoders Definition////////
#define VERT_CLK 38 
#define VERT_DT  39  

#define HORZ_CLK 18  
#define HORZ_DT  21  

int lastVertCLK;
int lastHorzCLK;
