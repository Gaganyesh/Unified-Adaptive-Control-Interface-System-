#include "controls.h"
#include "kira_web.h"
#include "display.h"
#include "power.h"
//#include "led.h"

void setup() {
  //Serial.begin(115200);
  setupButtons();
  DisplayInit();
  DisplayLogo();
  VolEncoder();
  BrightEncoder();
  ScrollInit();
  HidInit();
  LEDInit();
  ModeInit();
  //espnow_Init();
  //ClearKiraStorage();
  // NEW: start web server
  setupKiraWebServer();
}

// void loop() {
//   //buttonValue();
//   int event = buttonCheck();
//   ModeControl(event);
//   currentModeControl(event);
//   // NEW: handle web requests
//   handleKiraWebClient();
// }

/////NEW////////
void loop() {

  bool programmingChord = checkKiraProgrammingChord();

  int event = buttonCheck();

  // Ignore individual BT/WiFi events belonging to the chord
  if (kiraChordLockout &&
      (event == 3 || event == 4 ||
       event == 13 || event == 14)) {
    event = -1;
  }

  if (programmingChord) {
    if (kiraProgrammingSession) {
      stopKiraProgrammingSession();
    } else {
      startKiraProgrammingSession();
    }
  }

  if (event != -1) {
    ModeControl(event);
    
  }


  currentModeControl(event);
  BatteryDisplayUpdate();
  DisplayTouchUpdate();
  LEDUpdate();


  // Release chord lockout after button processing is complete
  if (kiraChordLockout &&
      kiraWiFiStable == HIGH &&
      kiraBTStable == HIGH &&
      !buttons[3].pressed &&
      !buttons[4].pressed) {
    kiraChordLockout = false;
  }

  handleKiraWebClient();
  KiraPowerUpdate();
}
///////NEW-END/////
