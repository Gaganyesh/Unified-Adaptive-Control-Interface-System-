#pragma once
#include <Preferences.h>
#include "buttons.h"
#include "led.h"
#include "btooth.h"
////
#include <WiFi.h>
#include "kira_wifi.h"
////

enum Mode
{
  USB_MODE = 0,
  BLE_MODE,
  ESPNOW_MODE
};

Mode currentMode = USB_MODE;

/////NEW/////
// =====================================================
// KIRA PROGRAMMING SESSION
// =====================================================

bool kiraProgrammingSession = false;
bool kiraRestoreESPNow = false;

extern bool kiraAPActive;

void startKiraProgrammingAP();
void stopKiraProgrammingAP();
/////NEW-END///////

void printMode()
{
  // Serial.println();
  // Serial.println("==============================");

  switch (currentMode)
  {
    case USB_MODE:
      // Serial.println("Current Mode : USB");
      break;

    case BLE_MODE:
      // Serial.println("Current Mode : BLUETOOTH");
      break;

    case ESPNOW_MODE:
      // Serial.println("Current Mode : ESP-NOW");
      break;
  }

  // Serial.println("==============================");
}

void setMode(Mode mode);

void ModeInit()
{
  currentMode = USB_MODE;
  uint32_t saved=KiraGet("mode",0);
  if(saved<=2 && saved!=0) setMode((Mode)saved);
  printMode();
}

// void setMode(Mode mode)
// {
//   if (currentMode == mode)
//     return;

//   currentMode = mode;

//   switch (currentMode)
//   {
//     case USB_MODE:
     
//        if (bleRunning)
//         {
//             bleKeyboard.end();
//             bleRunning = false;
//         }
//       Serial.println("Switched to USB Mode");

//       break;

//     case BLE_MODE:

//       if (!bleRunning)
//       {
//           bleKeyboard.begin();
//           bleRunning = true;
//       }
      
//       Serial.println("Switched to BLE Mode");

//       break;

//     case ESPNOW_MODE:
//       if (bleRunning)
//         {
//             bleKeyboard.end();
//             bleRunning = false;
//         }

//       Serial.println("Switched to WIFI Mode");
//       break;
//   }

//   printMode();
// }


/////NEW/////
void setMode(Mode mode)
{
  if (kiraProgrammingSession) return;
  
  if (currentMode == mode)
    return;

  // Stop ESP-NOW if we are leaving ESP-NOW mode
  if (currentMode == ESPNOW_MODE) {
    esp_now_deinit();
    WiFi.mode(WIFI_OFF);
  }

  // Stop BLE if we are leaving BLE mode
  if (bleRunning && mode != BLE_MODE) {
    bleKeyboard.end();
    bleRunning = false;
  }

  currentMode = mode;

  switch (currentMode)
  {
    case USB_MODE:

      WiFi.mode(WIFI_OFF);

      //Serial.println("Switched to USB Mode");
      break;

    case BLE_MODE:

      WiFi.mode(WIFI_OFF);

      if (!bleRunning) {
        bleKeyboard.begin();
        bleRunning = true;
      }

      //Serial.println("Switched to BLE Mode");
      break;

    case ESPNOW_MODE:

      espnow_Init();

      //Serial.println("Switched to WIFI Mode");
      break;
  }

  KiraSave("mode",(uint32_t)currentMode);
  printMode();
  LEDModeBlink((uint8_t)currentMode);
}
//////NEW-END//////


// void ModeControl()
// {
//   int event = buttonCheck();

//   // =========================
//   // WIFI BUTTON
//   // =========================

//   if (event == 3)
//   {
//     setMode(ESPNOW_MODE);
//   }

//   if (event == 13)
//   {
//     setMode(USB_MODE);
//   }


//   // =========================
//   // BT BUTTON
//   // =========================

//   if (event == 4)
//   {
//     setMode(BLE_MODE);
//   }

//   if (event == 14)
//   {
//     if (currentMode == BLE_MODE)
//     {
//       SwitchBluetoothDevice();
//     }
//   }
// }


//////NEW////
void startKiraProgrammingSession() {

  if (kiraProgrammingSession) return;

  kiraProgrammingSession = true;

  // Remember whether ESP-NOW needs to be restored
  kiraRestoreESPNow = (currentMode == ESPNOW_MODE);

  // Pause ESP-NOW while the programming AP is active
  if (kiraRestoreESPNow) {
    esp_now_deinit();
    //Serial.println("[KIRA] ESP-NOW paused");
  }

  startKiraProgrammingAP();

  if (!kiraAPActive) {
    kiraProgrammingSession = false;

    if (kiraRestoreESPNow) {
      espnow_Init();
    }
    else {
      WiFi.mode(WIFI_OFF);
    }

    kiraRestoreESPNow = false;
    return;
  }

  LEDModeBlink(3);
 // Serial.println("[KIRA] Programming session started");
}


void stopKiraProgrammingSession() {

  if (!kiraProgrammingSession) return;

  stopKiraProgrammingAP();

  // Restore the previous radio operation
  if (kiraRestoreESPNow) {
    //WiFi.mode(WIFI_STA);
    espnow_Init();
    //Serial.println("[KIRA] ESP-NOW restored");
  }
  else {
    WiFi.mode(WIFI_OFF);
    //Serial.println("[KIRA] WiFi radio turned off");
  }

  kiraProgrammingSession = false;
  kiraRestoreESPNow = false;

  LEDModeBlink((uint8_t)currentMode);
  //Serial.println("[KIRA] Programming session ended");
}

///////NEW-END////////

void ModeControl(int event) {
    if(event == 3) setMode(ESPNOW_MODE);

    if(event == 13) setMode(USB_MODE);

    if(event == 4) setMode(BLE_MODE);

    if(event == 14) {
        if(currentMode == BLE_MODE) {
            SwitchBluetoothDevice();
        }
    }
}