#pragma once
#include <Arduino.h>
#include "HijelHID_BLEKeyboard.h"
#include <Preferences.h>

HijelHID_BLEKeyboard bleKeyboard("KIRA", "KIRA", 100);

bool bleRunning = false;
static int lastBLEBattery = -1;
inline void KiraBLEBattery(int percent) {
  if(percent<0 || percent>100) return;
  int level=percent==0?1:percent;
  if(level==lastBLEBattery) return;
  bleKeyboard.setBatteryLevel((uint8_t)level);
  lastBLEBattery=level;
}


void SetupBLE()
{
    bleKeyboard.setLogLevel(HIDLogLevel::Verbose);
    Serial.println("BLE Ready");
}


void SwitchBluetoothDevice()
{
    // Serial.println();
    // Serial.println("==========");
    // Serial.println("Switching Bluetooth Device");
    // Serial.println("==========");

    bleKeyboard.switchToNextDevice();
}

void ShowStoredDevices()
{
    // Serial.println();
    // Serial.println("========== STORED DEVICES ==========");

    bleKeyboard.printStoredDevices();

    //Serial.println("====================================");
}
//==================================================

void ClearKiraStorage()
{
    Preferences prefs;

    if (prefs.begin("KIRA_BT", false))
    {
        prefs.clear();
        prefs.end();

        //Serial.println("[KIRA] Custom device storage CLEARED.");
    }
    // else
    // {
    //     Serial.println("[KIRA] Failed to open custom storage.");
    // }
}
//==================================================


