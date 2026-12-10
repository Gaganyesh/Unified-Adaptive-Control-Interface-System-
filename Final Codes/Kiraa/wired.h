#pragma once
#include "USB.h"
#include "USBHIDConsumerControl.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"

USBHIDKeyboard Keyboard;
USBHIDConsumerControl Consumer;
USBHIDMouse Mouse;

void HidInit()
{
  USB.begin();
  delay(500);
  Consumer.begin();
  Mouse.begin();
  Keyboard.begin();
}
