#include <esp_now.h>
#include <WiFi.h>

// USB HID
#include "USB.h"
#include "USBHIDConsumerControl.h"

USBHIDConsumerControl Consumer;

typedef struct {
  uint8_t direction;
} Data;

Data incoming;

// ================= RECEIVE =================
void onReceive(const uint8_t * mac, const uint8_t *data, int len) {
  memcpy(&incoming, data, sizeof(incoming));

  if (incoming.direction == 1) {
    Consumer.press(CONSUMER_CONTROL_VOLUME_INCREMENT);
    delay(80);
    Consumer.release();
    delay(50);

    Serial.println("Volume UP");
  }

  else if (incoming.direction == 2) {
    Consumer.press(CONSUMER_CONTROL_VOLUME_DECREMENT);
    delay(80);
    Consumer.release();
    delay(50);

    Serial.println("Volume DOWN");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(2000);   // 🔥 USB stabilize

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  USB.begin();
  delay(500);    // 🔥 USB enumeration

  Consumer.begin();

  Serial.println("Dongle Ready");
}

// ================= LOOP =================
void loop() {}