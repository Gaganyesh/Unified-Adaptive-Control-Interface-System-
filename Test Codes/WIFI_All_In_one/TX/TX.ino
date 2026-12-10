// 0x1c,0xdb,0xd4,0x44,0x55,0xb8
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

// ============================================================
// RECEIVER MAC
// ============================================================

uint8_t receiverMAC[] = {
  0x1c,0xdb,0xd4,0x44,0x55,0xb8
};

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
//const unsigned long DEBOUNCE_DELAY = 50;

#define NUM_BUTTONS 4

struct Button {
  int pin;
  bool lastState;
  bool pressed;
  bool longPressFired;
  unsigned long pressStartTime;
};

Button buttons[NUM_BUTTONS] = {
  {2, HIGH, false, 0},   // PLAY
  {3, HIGH, false, 0},   // NEXT
  {1, HIGH, false, 0},   // PREVIOUS
  {35, HIGH, false, 0}   // WiFi
};

const unsigned long LONG_PRESS_THRESHOLD = 600;
const unsigned long DEBOUNCE_DELAY = 50;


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

// ============================================================
// KIRA COMMANDS
// ============================================================

enum KiraCommand : uint8_t
{
  CMD_NONE = 0,

  CMD_PLAY_PAUSE,
  CMD_NEXT,
  CMD_PREVIOUS,

  CMD_VOLUME_UP,
  CMD_VOLUME_DOWN,
  CMD_MUTE,

  CMD_BRIGHTNESS_UP,
  CMD_BRIGHTNESS_DOWN,

  CMD_MOUSE_BACK,
  CMD_MOUSE_FORWARD,

  CMD_SCROLL,
  CMD_SCROLL_H,

  CMD_WIN_D
};


// ============================================================
// PACKET
// ============================================================

struct KiraPacket
{
  uint8_t command;
  int16_t value;
};


// ============================================================
// SEND COMMAND
// ============================================================

void sendCommand(uint8_t command, int16_t value = 0)
{
  KiraPacket packet;

  packet.command = command;
  packet.value = value;

  esp_err_t result = esp_now_send(
    receiverMAC,
    (uint8_t *)&packet,
    sizeof(packet)
  );

  if (result == ESP_OK)
  {
    Serial.print("Sent command: ");
    Serial.print(command);
    Serial.print("  value: ");
    Serial.println(value);
  }
  else
  {
    Serial.print("Send failed: ");
    Serial.println(result);
  }
}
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

        return 5 + i;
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



//////Buttons Functions end///////
// ============================================================
// SETUP
// ============================================================
void espnow_Init()
{
  WiFi.mode(WIFI_STA);

  Serial.print("Controller MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK)
  {
    Serial.println("ESP-NOW initialization FAILED!");
    return;
  }

  esp_now_peer_info_t peerInfo = {};

  memcpy(
    peerInfo.peer_addr,
    receiverMAC,
    6
  );

  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK)
  {
    Serial.println("Failed to add receiver!");
    return;
  }
}

////////CONTORLS//////
/////////PPN  Buttons Functions START/////////////////
void PPN()
{
    int event = buttonCheck();

  if (event == -1) return;

  switch (event) {
    ////////Short Press////////
    // PLAY BUTTON
    case 0:
    sendCommand(CMD_PLAY_PAUSE);
    break;

    // NEXT BUTTON
    case 1:

      sendCommand(CMD_NEXT);
      break;

    // PREVIOUS BUTTON
    case 2:
      sendCommand(CMD_PREVIOUS);
      break;

    /////////Long Press/////////////
    // PLAY LONG
    case 5:

    sendCommand(CMD_WIN_D);
    break;

    // NEXT LONG
    case 6:
    sendCommand(CMD_MOUSE_FORWARD);
      break;

    // PREVIOUS LONG
    case 7:
    sendCommand(CMD_MOUSE_BACK);
      break;
  }
}

///////////////PPN Buttons Function END////////////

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
      sendCommand(CMD_MUTE);
    }
    
    // Now adjust volume
    if (delta > 0) {
      // CW - Volume Up
      sendCommand(CMD_VOLUME_DOWN);
    } else {
      // CCW - Volume Down
      sendCommand(CMD_VOLUME_UP);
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
      sendCommand(CMD_MUTE);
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
    // If Dimd, unDim first
    if (isDim) {
      isDim = false;
    }
    
    // Now adjust BRIGHTNESS
    if (delta > 0) {
      // CW - BRIGHTNESS Up
      sendCommand(CMD_BRIGHTNESS_DOWN);
    } else {
      // CCW - BRIGHTNESS Down
      sendCommand(CMD_BRIGHTNESS_UP);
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
        sendCommand(CMD_BRIGHTNESS_DOWN);
      }
    }
  }
  
  lastSW2 = currentSW;
  
  delay(1);
}

/////////Volume & Brightness Functions END//////////////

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
      sendCommand(CMD_SCROLL, -1);
    else
      sendCommand(CMD_SCROLL, 1);
  }

  lastVertCLK = currentVertCLK;

  // ===== Encoder 4 =====

  int currentHorzCLK = digitalRead(HORZ_CLK);

  if (currentHorzCLK != lastHorzCLK &&
      currentHorzCLK == HIGH) {

    if (digitalRead(HORZ_DT) == currentHorzCLK)
      sendCommand(CMD_SCROLL_H, -1);
    else
      sendCommand(CMD_SCROLL_H, 1);
  }

  lastHorzCLK = currentHorzCLK;
}
/////////////Scroll Functions END/////////


void setup()
{
  Serial.begin(115200);
  delay(1000);
  espnow_Init();
  VolEncoder();
  BrightEncoder();
  setupButtons();
  ScrollInit();
}

// ============================================================
// TEST LOOP
// ============================================================

void loop()
{
  VolControl();
  BrightControl();
  PPN();
  Scroll();
}