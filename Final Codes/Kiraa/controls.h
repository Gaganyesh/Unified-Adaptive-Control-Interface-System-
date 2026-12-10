#pragma once
#include "wired.h"
#include "kira_wifi.h"
#include "mode.h"
#include "parameters.h"
////NEW////
#include <Preferences.h>
#include <ArduinoJson.h>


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

void ScrollInit()
{
  pinMode(VERT_CLK, INPUT_PULLUP);
  pinMode(VERT_DT, INPUT_PULLUP);

  pinMode(HORZ_CLK, INPUT_PULLUP);
  pinMode(HORZ_DT, INPUT_PULLUP);

  lastVertCLK = digitalRead(VERT_CLK);
  lastHorzCLK = digitalRead(HORZ_CLK);
}

// ================= USB Control =================

void USBVolControl()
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

void USBBrightControl()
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
      for (int i = 0; i < 300; i++) {
        Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
        delay(5);
        Consumer.release();
      }
    }
  }

  lastSW2 = currentSW;

  delay(1);
}

void USBScroll()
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

void USBPPN(int event)
{
  //int event = buttonCheck();

  if (event == -1) return;

  switch (event) {
    ////////Short Press////////
    // PLAY BUTTON
    case 0:

      Consumer.press(CONSUMER_CONTROL_PLAY_PAUSE);
      delay(5);
      Consumer.release();

      //Serial.println("PLAY / PAUSE");
      break;

    // NEXT BUTTON
    case 2:

      Consumer.press(CONSUMER_CONTROL_SCAN_NEXT);
      delay(5);
      Consumer.release();

      //Serial.println("NEXT TRACK");
      break;

    // PREVIOUS BUTTON
    case 1:

      Consumer.press(CONSUMER_CONTROL_SCAN_PREVIOUS);
      delay(5);
      Consumer.release();

      //Serial.println("PREVIOUS TRACK");
      break;

    /////////Long Press/////////////
    // PLAY LONG
    case 10:

    Keyboard.press(KEY_LEFT_GUI);
    Keyboard.press('d');
    delay(50);
    Keyboard.releaseAll();
    //Serial.println("SHOW DESKTOP");
    
    break;

    // NEXT LONG
    case 12:

      Mouse.click(MOUSE_FORWARD);

      //Serial.println("FORWARD");
      break;

    // PREVIOUS LONG
    case 11:

      Mouse.click(MOUSE_BACKWARD);

     // Serial.println("BACKWARD");
      break;
  }
}

void USBControl(int event)
{
  USBVolControl();
  USBBrightControl();
  USBScroll();
  USBPPN(event);
}

// ================= Bluetooth Control =================

void BTVolControl()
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

void BTBrightControl()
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
      for (int i = 0; i < 300; i++) {
        bleKeyboard.tap(MEDIA_BRIGHTNESS_DOWN);
      }
    }
  }

  lastSW2 = currentSW;

  delay(1);
}

void BTScroll()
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

void BTPPN(int event)
{
  //int action = buttonCheck();

  if (event == -1) return;

  switch (event)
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

  }
}

void BTControl(int event)
{
  BTVolControl();
  BTBrightControl();
  BTScroll();
  BTPPN(event);
}

// ================= WiFi Control =================

void WiFiVolControl()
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

void WiFiBrightControl()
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
      for (int i = 0; i < 300; i++) {
        sendCommand(CMD_BRIGHTNESS_DOWN);
      }
    }
  }

  lastSW2 = currentSW;

  delay(1);
}

void WiFiScroll()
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

void WiFiPPN(int event)
{
  //int event = buttonCheck();

  if (event == -1) return;

  switch (event) {
    ////////Short Press////////
    // PLAY BUTTON
    case 0:
    sendCommand(CMD_PLAY_PAUSE);
    break;

    // NEXT BUTTON
    case 2:

      sendCommand(CMD_NEXT);
      break;

    // PREVIOUS BUTTON
    case 1:
      sendCommand(CMD_PREVIOUS);
      break;

    /////////Long Press/////////////
    // PLAY LONG
    case 10:

    sendCommand(CMD_WIN_D);
    break;

    // NEXT LONG
    case 12:
    sendCommand(CMD_MOUSE_FORWARD);
      break;

    // PREVIOUS LONG
    case 11:
    sendCommand(CMD_MOUSE_BACK);
      break;
  }
}

void WiFiControl(int event)
{
  WiFiVolControl();
  WiFiBrightControl();
  WiFiScroll();
  WiFiPPN(event);
}

// ================= Programmable Button Controls =================

void programmableButtonControl(int event)
{
  if (event < 5 || (event > 9 && event < 15) || event > 19)
    return;

  // Events 5-9 = BTN1-BTN5 single press
  // Events 15-19 = BTN1-BTN5 long press

  int buttonNumber;
  String key;

  if (event >= 5 && event <= 9)
  {
    buttonNumber = event - 4;
    key = String(buttonNumber) + "_s";
  }
  else
  {
    buttonNumber = event - 14;
    key = String(buttonNumber) + "_l";
  }

  // Read saved configuration
  Preferences prefs;

  if (!prefs.begin("KIRA_CFG", true))
    return;

  String config = prefs.getString(key.c_str(), "");
  prefs.end();

  if (config.length() == 0)
    return;

  // Parse configuration
  DynamicJsonDocument doc(256);

  DeserializationError error = deserializeJson(doc, config);

  if (error)
    return;

  const char* action = doc["action"] | "none";

  if (strcmp(action, "none") == 0)
    return;

  // Serial.print("Programmable BTN");
  // Serial.print(buttonNumber);
  // Serial.print(": ");
  // Serial.println(action);

  // Execute according to current mode
  switch (currentMode)
  {
    // ================= USB =================

    case USB_MODE:

      if (strcmp(action, "play_pause") == 0)
        Consumer.press(CONSUMER_CONTROL_PLAY_PAUSE);

      else if (strcmp(action, "next") == 0)
        Consumer.press(CONSUMER_CONTROL_SCAN_NEXT);

      else if (strcmp(action, "previous") == 0)
        Consumer.press(CONSUMER_CONTROL_SCAN_PREVIOUS);

      else if (strcmp(action, "volume_up") == 0)
        Consumer.press(CONSUMER_CONTROL_VOLUME_INCREMENT);

      else if (strcmp(action, "volume_down") == 0)
        Consumer.press(CONSUMER_CONTROL_VOLUME_DECREMENT);

      else if (strcmp(action, "mute") == 0)
        Consumer.press(CONSUMER_CONTROL_MUTE);

      else if (strcmp(action, "show_desktop") == 0)
      {
        Keyboard.press(KEY_LEFT_GUI);
        Keyboard.press('d');
        delay(50);
        Keyboard.releaseAll();
        return;
      }
      else
        return;

      delay(10);
      Consumer.release();
      break;


    // ================= BLUETOOTH =================

    case BLE_MODE:

      if (strcmp(action, "play_pause") == 0)
        bleKeyboard.tap(MEDIA_PLAY_PAUSE);

      else if (strcmp(action, "next") == 0)
        bleKeyboard.tap(MEDIA_NEXT_TRACK);

      else if (strcmp(action, "previous") == 0)
        bleKeyboard.tap(MEDIA_PREV_TRACK);

      else if (strcmp(action, "volume_up") == 0)
        bleKeyboard.tap(MEDIA_VOLUME_UP);

      else if (strcmp(action, "volume_down") == 0)
        bleKeyboard.tap(MEDIA_VOLUME_DOWN);

      else if (strcmp(action, "mute") == 0)
        bleKeyboard.tap(MEDIA_MUTE);

      else if (strcmp(action, "show_desktop") == 0)
        bleKeyboard.tap(KEY_D, KEY_MOD_LGUI);

      break;


    // ================= ESP-NOW =================

    case ESPNOW_MODE:

      if (strcmp(action, "play_pause") == 0)
        sendCommand(CMD_PLAY_PAUSE);

      else if (strcmp(action, "next") == 0)
        sendCommand(CMD_NEXT);

      else if (strcmp(action, "previous") == 0)
        sendCommand(CMD_PREVIOUS);

      else if (strcmp(action, "volume_up") == 0)
        sendCommand(CMD_VOLUME_UP);

      else if (strcmp(action, "volume_down") == 0)
        sendCommand(CMD_VOLUME_DOWN);

      else if (strcmp(action, "mute") == 0)
        sendCommand(CMD_MUTE);

      else if (strcmp(action, "show_desktop") == 0)
        sendCommand(CMD_WIN_D);

      break;
  }
}


// ================= Mode Dispatcher =================

void currentModeControl(int event)
{
  switch (currentMode)
  {
    case USB_MODE:
      USBControl(event);
      break;

    case BLE_MODE:
      BTControl(event);
      break;

    case ESPNOW_MODE:
      WiFiControl(event);
      break;
  }

  // Programmable BTN1-BTN5 controls
  programmableButtonControl(event);
}