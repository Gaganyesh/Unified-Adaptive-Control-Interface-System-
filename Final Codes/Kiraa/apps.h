
#pragma once

#include "wired.h"
#include "mode.h"

// ==========================================
// KIRA APP LAUNCH TIMING
// ==========================================

// USB timing
#define APP_USB_KEY_HOLD      30
#define APP_USB_RUN_DELAY    100
#define APP_USB_ENTER_DELAY   25

// Bluetooth timing
#define APP_BLE_RELEASE_DELAY 20
#define APP_BLE_KEY_HOLD      25
#define APP_BLE_KEY_GAP       25
#define APP_BLE_RUN_DELAY    150
#define APP_BLE_ENTER_DELAY   30

// ==========================================
// UNIVERSAL WINDOWS APP LAUNCHER
// ==========================================

static inline bool launchKiraApp(uint8_t id) {

  static const char* const commands[] = {
    "https://www.youtube.com",
    "https://music.youtube.com",
    "https://open.spotify.com",
    "chrome.exe",
    "whatsapp:",
    "https://www.instagram.com",
    "https://www.netflix.com",
    "https://www.primevideo.com"
  };

  if (id >= sizeof(commands) / sizeof(commands[0])
      || kiraProgrammingSession) {

    return false;
  }

  const char* command = commands[id];

  switch (currentMode) {

    // ======================================
    // USB WIRED MODE
    // ======================================

    case USB_MODE: {

      Keyboard.releaseAll();

      // Open Windows Run
      Keyboard.press(0x83);
      Keyboard.press('r');

      delay(APP_USB_KEY_HOLD);

      Keyboard.releaseAll();

      // Wait for Run dialog
      delay(APP_USB_RUN_DELAY);

      // Type application command
      Keyboard.print(command);

      delay(APP_USB_ENTER_DELAY);

      // Launch application
      Keyboard.press(0xB0);

      delay(APP_USB_KEY_HOLD);

      Keyboard.releaseAll();

      return true;
    }

    // ======================================
    // BLUETOOTH MODE
    // ======================================

    case BLE_MODE: {

      if (!bleKeyboard.isConnected() ||
          !bleKeyboard.isPaired()) {

        return false;
      }

      bleKeyboard.releaseAll();

      delay(APP_BLE_RELEASE_DELAY);

      // Windows + R
      bleKeyboard.tap(
        (uint8_t)0x15,
        (uint8_t)0x08,
        APP_BLE_KEY_HOLD,
        APP_BLE_KEY_GAP
      );

      delay(APP_BLE_RUN_DELAY);

      if (!bleKeyboard.isConnected())
        return false;

      // Type application command
      if (bleKeyboard.print(command) !=
          strlen(command)) {

        bleKeyboard.releaseAll();

        return false;
      }

      delay(APP_BLE_ENTER_DELAY);

      if (!bleKeyboard.isConnected())
        return false;

      // Launch application
      bleKeyboard.tap(
        (uint8_t)0x28,
        (uint8_t)0,
        APP_BLE_KEY_HOLD,
        APP_BLE_KEY_GAP
      );

      bleKeyboard.releaseAll();

      return true;
    }

    // ======================================
    // ESP-NOW MODE
    // ======================================

    case ESPNOW_MODE: {

      KiraPacket packet = {};

      packet.command = CMD_LAUNCH_APP;
      packet.value = id;

      return esp_now_send(
        receiverMAC,
        (const uint8_t*)&packet,
        sizeof(packet)
      ) == ESP_OK;
    }

    default:
      return false;
  }
}
