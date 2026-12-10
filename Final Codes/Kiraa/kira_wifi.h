#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

uint8_t receiverMAC[] = {
  0x1c,0xdb,0xd4,0x44,0x55,0xb8
};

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

  CMD_WIN_D,
  CMD_LAUNCH_APP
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

  // if (result == ESP_OK)
  // {
  //   Serial.print("Sent command: ");
  //   Serial.print(command);
  //   Serial.print("  value: ");
  //   Serial.println(value);
  // }
  // else
  // {
  //   Serial.print("Send failed: ");
  //   Serial.println(result);
  // }
}

void espnow_Init()
{
  WiFi.mode(WIFI_STA);

  // Serial.print("Controller MAC: ");
  // Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK)
  {
    //Serial.println("ESP-NOW initialization FAILED!");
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
   // Serial.println("Failed to add receiver!");
    return;
  }
}


//////NEW/////////
// ============================================================
// TEMPORARILY STOP ESP-NOW FOR PROGRAMMING MODE
// ============================================================

void espnow_StopForProgramming()
{
  esp_now_deinit();
  //Serial.println("[ESP-NOW] Temporarily stopped for programming");
}


// ============================================================
// RESTORE ESP-NOW AFTER PROGRAMMING MODE
// ============================================================

void espnow_RestoreAfterProgramming()
{
  espnow_Init();
  //Serial.println("[ESP-NOW] Restored after programming");
}
