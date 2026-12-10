#pragma once
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "display.h"

// USB stays enumerated: standby, not explicit CPU light sleep.
// Wireless modes stop their radio before light sleep and restart on wake.
static bool kiraUSBStandby = false;
static const uint8_t kiraEncoderPins[] = {
  VolCLK, VolDT, BrightCLK, BrightDT,
  VERT_CLK, VERT_DT, HORZ_CLK, HORZ_DT
};

// Live diagnostic on Settings > Display Control. Does not count as activity.
static inline void KiraSleepStatus(const char* status) {
  using namespace KiraDisplay;
  static uint32_t lastDraw = 0;
  if (currentScreen != DISPLAY_SCREEN || displayAsleep) return;
  if (millis() - lastDraw < 500UL) return;
  lastDraw = millis();
  SPI.beginTransaction(displaySPI);
  fillRect(5, 186, 310, 13, TFT_BLACK);
  drawText(10, 190, status, 1);
  SPI.endTransaction();
}

static inline void KiraPowerUpdate() {
  using namespace KiraDisplay;
  const uint32_t timeout = sleepTimeoutSeconds[sleepTimeoutIndex] * 1000UL;
  const uint32_t idle = millis() - lastDisplayActivity;
  char status[48];
  const char* blocker = nullptr;
  if (!timeout) blocker = "SLEEP OFF";
  else if (timerRunning) blocker = "BLOCK TIMER";
  else if (kiraProgrammingSession) blocker = "BLOCK PROGRAMMING";
  else if (chargingEstimate) blocker = "BLOCK CHARGING";
  else if (blinking) blocker = "BLOCK MODE ALERT";
  else if (timerAlert) blocker = "BLOCK TIMER ALERT";
  if (!blocker) {
    for (int i=0; i<NUM_BUTTONS; ++i) {
      // Only a physically held button blocks sleep. A stale software
      // press flag must not keep the system awake indefinitely.
      if (digitalRead(buttons[i].pin)==LOW) {
        snprintf(status,sizeof(status),"BLOCK GPIO %d",buttons[i].pin);
        blocker=status; break;
      }
    }
  }
  bool due = !blocker && idle >= timeout;
  if (blocker) KiraSleepStatus(blocker);
  else if (!due) {
    snprintf(status,sizeof(status),"SLEEP IN %lu SEC",(unsigned long)((timeout-idle+999UL)/1000UL));
    KiraSleepStatus(status);
  } else KiraSleepStatus("ENTERING SLEEP");
  if (!due) {
    if (kiraUSBStandby) { kiraUSBStandby=false; ledSuspended=false; LEDApply(); displayActivity(); }
    return;
  }
  if (currentMode==USB_MODE) {
    if (!kiraUSBStandby) {
      kiraUSBStandby=true; ledSuspended=true;
      displayAsleep=true; ledcWrite(TFT_LED,0);
      strip.clear(); strip.show();
    }
    return;
  }
  if (kiraUSBStandby) { kiraUSBStandby=false; ledSuspended=false; LEDApply(); }
  gpio_num_t pins[NUM_BUTTONS + sizeof(kiraEncoderPins)];
  bool levels[NUM_BUTTONS + sizeof(kiraEncoderPins)];
  const size_t n=sizeof(pins)/sizeof(pins[0]);
  for (int i=0;i<NUM_BUTTONS;++i) pins[i]=(gpio_num_t)buttons[i].pin;
  for (size_t i=0;i<sizeof(kiraEncoderPins);++i) pins[NUM_BUTTONS+i]=(gpio_num_t)kiraEncoderPins[i];
  for (size_t i=0;i<n;++i) levels[i]=gpio_get_level(pins[i]);
  size_t armed=0;
  for (;armed<n;++armed) {
    // Wake on the opposite level, even if an encoder rests LOW.
    if (gpio_wakeup_enable(pins[armed],levels[armed]?GPIO_INTR_LOW_LEVEL:GPIO_INTR_HIGH_LEVEL)!=ESP_OK) break;
  }
  if (armed!=n || esp_sleep_enable_gpio_wakeup()!=ESP_OK) {
    for(size_t i=0;i<armed;++i) gpio_wakeup_disable(pins[i]);
    displayActivity(); return;
  }
  const Mode mode=currentMode;
  if (mode==BLE_MODE && bleRunning) { bleKeyboard.end(); bleRunning=false; }
  if (mode==ESPNOW_MODE) { esp_now_deinit(); WiFi.mode(WIFI_OFF); }
  displayAsleep=true; ledcWrite(TFT_LED,0);
  strip.clear(); strip.show();
  bool changed=false;
  for(size_t i=0;i<n;++i) if(bool(gpio_get_level(pins[i]))!=levels[i]) changed=true;
  if (!changed) esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  for(size_t i=0;i<n;++i) gpio_wakeup_disable(pins[i]);
  if (mode==BLE_MODE) { bleKeyboard.begin(); bleRunning=true; }
  if (mode==ESPNOW_MODE) espnow_Init();
  displayActivity(); LEDApply();
}
