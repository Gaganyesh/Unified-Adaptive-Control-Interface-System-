#include <esp_now.h>
#include <WiFi.h>

#define PIN_A 41
#define PIN_B 42

uint8_t receiverMAC[] = {0x1C,0xDB,0xD4,0x44,0x55,0xB8}; // 🔴 replace

typedef struct {
  uint8_t direction; // 1 = up, 2 = down
} Data;

Data data;

int lastA;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMAC, 6);
  peer.channel = 0;
  peer.encrypt = false;

  esp_now_add_peer(&peer);

  lastA = digitalRead(PIN_A);

  Serial.println("Sender Ready");
}

void loop() {
  int currentA = digitalRead(PIN_A);

  if (currentA != lastA) {
    if (digitalRead(PIN_B) != currentA) {
      data.direction = 1;  // 🔊 Volume Up
      Serial.println("UP");
    } else {
      data.direction = 2;  // 🔊 Volume Down
      Serial.println("DOWN");
    }

    esp_now_send(receiverMAC, (uint8_t*)&data, sizeof(data));
  }

  lastA = currentA;
}