#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <stdio.h>
#include <string.h>
#include "logo.h"
#include "led.h"
#include "applogo.h"
#include "apps.h"

// ==========================================
// TFT CONFIGURATION
// ==========================================

#define TFT_CS        10
#define TFT_DC         9
#define TFT_RST        8
#define TFT_LED        7

#define TFT_SCK       12
#define TFT_MOSI      11
#define TFT_MISO      48
#define TOUCH_CS      47

#define TFT_WIDTH    320
#define TFT_HEIGHT   240

#define TFT_BLACK    0x0000
#define TFT_WHITE    0xFFFF
#define TFT_GREY     0x4208

#define TFT_BRIGHTNESS 80

#define LOGO_SRC_WIDTH  180
#define LOGO_SRC_HEIGHT 100

// ==========================================
// BATTERY CONFIGURATION
// ==========================================

#define BATTERY_ADC1 14
#define BATTERY_ADC2 13

#define BATTERY_DIVIDER_RATIO 3.35f
#define BM_DIVIDER_RATIO      2.0f

#define BATTERY_SAMPLE_COUNT    30
#define BATTERY_UPDATE_INTERVAL 5000

#define BATTERY_MIN_VOLTAGE 6.4f
#define BATTERY_MAX_VOLTAGE 8.4f

// ==========================================
// TOUCH CONFIGURATION
// ==========================================

#define RAW_X_MIN 200
#define RAW_X_MAX 3900
#define RAW_Y_MIN 200
#define RAW_Y_MAX 3900

#define TOUCH_INTERVAL 30

namespace KiraDisplay {

static XPT2046_Touchscreen touch(TOUCH_CS);

static SPISettings displaySPI(
  40000000, MSBFIRST, SPI_MODE0
);

// ==========================================
// SCREEN MANAGEMENT
// ==========================================

enum Screen : uint8_t {
  HOME_SCREEN,
  APPS_SCREEN,
  SETTINGS_SCREEN,
  LED_SCREEN, DISPLAY_SCREEN, CONNECTION_SCREEN, ABOUT_SCREEN, RESET_SCREEN, TIMER_SCREEN, LED_COLOUR_SCREEN
};

static Screen currentScreen = HOME_SCREEN;
static uint8_t displayBrightness = TFT_BRIGHTNESS;
static uint8_t displayTimeoutIndex = 1;
static uint8_t sleepTimeoutIndex = 2;
static const uint16_t displayTimeoutSeconds[] = {0,60,120,300,600};
static const uint16_t sleepTimeoutSeconds[] = {0,300,600,900,1800};
static unsigned long lastDisplayActivity = 0;
static bool displayAsleep = false;
static inline void displayActivity() {
  lastDisplayActivity = millis();
  if (displayAsleep) {
    displayAsleep = false;
    ledcWrite(TFT_LED, displayBrightness);
  }
}


static uint8_t timerMinutes = 5;
static uint32_t timerRemaining = 300000UL, timerStarted = 0;
static bool timerRunning = false, timerFinished = false, timerCustom = false;
static uint32_t timerLeft() {
  if (!timerRunning) return timerRemaining;
  uint32_t elapsed = millis() - timerStarted;
  return elapsed >= timerRemaining ? 0 : timerRemaining - elapsed;
}
static void timerSelect(uint8_t minutes) {
  timerMinutes = minutes; timerRemaining = minutes * 60000UL;
  timerRunning = false; timerFinished = false;
}

static int batteryPercentage = -1;

static float batteryVoltage = 0;
static float cell1Voltage = 0;
static float cell2Voltage = 0;

// ==========================================
// LOW LEVEL DISPLAY FUNCTIONS
// ==========================================

static inline void writeCommand(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);

  SPI.transfer(cmd);

  digitalWrite(TFT_CS, HIGH);
}

static inline void writeData(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);

  SPI.transfer(data);

  digitalWrite(TFT_CS, HIGH);
}

static inline void sendPixel(uint16_t data) {
  SPI.transfer(data >> 8);
  SPI.transfer(data & 0xFF);
}

static inline void writeData16(uint16_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);

  sendPixel(data);

  digitalWrite(TFT_CS, HIGH);
}

static inline void setWindow(
  uint16_t x0, uint16_t y0,
  uint16_t x1, uint16_t y1
) {
  writeCommand(0x2A);
  writeData16(x0);
  writeData16(x1);

  writeCommand(0x2B);
  writeData16(y0);
  writeData16(y1);

  writeCommand(0x2C);
}

static inline void beginPixels() {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
}

static inline void endPixels() {
  digitalWrite(TFT_CS, HIGH);
}

// ==========================================
// RECTANGLE DRAWING
// ==========================================

static inline void fillRect(
  int x, int y, int w, int h,
  uint16_t color
) {
  if (w <= 0 || h <= 0) return;

  if (x < 0 || y < 0 ||
      x + w > TFT_WIDTH ||
      y + h > TFT_HEIGHT) return;

  // Correct horizontal display mirroring
  uint16_t bx = TFT_WIDTH - x - w;

  setWindow(
    bx, y,
    bx + w - 1,
    y + h - 1
  );

  beginPixels();

  uint32_t count = (uint32_t)w * h;

  while (count--) {
    sendPixel(color);
  }

  endPixels();
}

static inline void fillScreen(uint16_t color) {
  fillRect(
    0, 0,
    TFT_WIDTH, TFT_HEIGHT,
    color
  );
}

static inline void drawBorder(
  int x, int y, int w, int h,
  uint16_t color
) {
  fillRect(x, y, w, 1, color);
  fillRect(x, y + h - 1, w, 1, color);

  fillRect(x, y, 1, h, color);
  fillRect(x + w - 1, y, 1, h, color);
}

// ==========================================
// ORIGINAL KIRA LOGO
// ==========================================

static inline void drawLogo() {

  setWindow(
    0, 0,
    TFT_WIDTH - 1,
    TFT_HEIGHT - 1
  );

  beginPixels();

  for (uint16_t y = 0; y < TFT_HEIGHT; y++) {

    uint32_t offset =
      ((uint32_t)y * LOGO_SRC_HEIGHT /
       TFT_HEIGHT) * LOGO_SRC_WIDTH;

    for (uint16_t x = 0; x < TFT_WIDTH; x++) {

      uint16_t sx = LOGO_SRC_WIDTH - 1 -
        ((uint32_t)x * LOGO_SRC_WIDTH /
         TFT_WIDTH);

      sendPixel(
        pgm_read_word(&kiraa[offset + sx])
      );
    }
  }

  endPixels();
}

// ==========================================
// COMPACT 5x7 FONT
// ==========================================

static inline uint8_t getGlyphRow(
  char c, uint8_t row
) {
  if (c == ':') return (row == 2 || row == 4) ? 0x04 : 0;

  static const uint8_t digits[][7] = {
    {14,17,19,21,25,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
  };

  static const uint8_t letters[][7] = {
    {14,17,17,31,17,17,17}, // A
    {30,17,17,30,17,17,30}, // B
    {14,17,16,16,16,17,14}, // C
    {30,17,17,17,17,17,30}, // D
    {31,16,16,30,16,16,31}, // E
    {31,16,16,30,16,16,16}, // F
    {14,17,16,23,17,17,14}, // G
    {17,17,17,31,17,17,17}, // H
    {14,4,4,4,4,4,14},     // I
    {7,2,2,2,2,18,12},     // J
    {17,18,20,24,20,18,17}, // K
    {16,16,16,16,16,16,31}, // L
    {17,27,21,21,17,17,17}, // M
    {17,25,21,19,17,17,17}, // N
    {14,17,17,17,17,17,14}, // O
    {30,17,17,30,16,16,16}, // P
    {14,17,17,17,21,18,13}, // Q
    {30,17,17,30,20,18,17}, // R
    {15,16,16,14,1,1,30},   // S
    {31,4,4,4,4,4,4},       // T
    {17,17,17,17,17,17,14}, // U
    {17,17,17,17,17,10,4},  // V
    {17,17,17,21,21,21,10}, // W
    {17,17,10,4,10,17,17},  // X
    {17,17,10,4,4,4,4},     // Y
    {31,1,2,4,8,16,31}      // Z
  };

  static const uint8_t percent[7] = {
    25,26,2,4,8,11,19
  };

  if (row >= 7) return 0;

  if (c >= '0' && c <= '9')
    return digits[c - '0'][row];

  if (c >= 'A' && c <= 'Z')
    return letters[c - 'A'][row];

  if (c == '%')
    return percent[row];

  if (c == '-')
    return row == 3 ? 31 : 0;

  if (c == '.')
    return row >= 5 ? 12 : 0;

  if (c == '+') {
    if (row == 3) return 31;
    if (row >= 1 && row <= 5) return 4;
    return 0;
  }

  return 0;
}

// ==========================================
// TEXT DRAWING
// ==========================================

static inline void drawText(
  int x, int y,
  const char* text,
  uint8_t scale = 2,
  uint16_t color = TFT_WHITE
) {
  if (!scale) return;

  uint16_t w = strlen(text) * 6 * scale;
  uint16_t h = 7 * scale;

  if (!w || x < 0 || y < 0 ||
      x + w > TFT_WIDTH ||
      y + h > TFT_HEIGHT) return;

  uint16_t bx = TFT_WIDTH - x - w;

  setWindow(
    bx, y,
    bx + w - 1,
    y + h - 1
  );

  beginPixels();

  for (uint16_t py = 0; py < h; py++) {

    for (uint16_t px = 0; px < w; px++) {

      uint16_t rx = w - 1 - px;

      uint16_t index = rx / (6 * scale);
      uint8_t gx = (rx / scale) % 6;
      uint8_t gy = py / scale;

      bool white = false;

      if (gx < 5) {

        white =
          getGlyphRow(text[index], gy) &
          (1 << (4 - gx));
      }

      sendPixel(
        white ? color : TFT_BLACK
      );
    }
  }

  endPixels();
}

static inline void drawCenteredText(
  int y,
  const char* text,
  uint8_t scale = 2
) {
  int w = strlen(text) * 6 * scale;

  drawText(
    (TFT_WIDTH - w) / 2,
    y, text, scale
  );
}

// ==========================================
// BUTTON DRAWING
// ==========================================

static inline void drawButton(
  int x, int y, int w, int h,
  const char* text
) {
  fillRect(x, y, w, h, TFT_BLACK);

  drawBorder(x, y, w, h, TFT_GREY);

  int tw = strlen(text) * 12;

  drawText(
    x + (w - tw) / 2,
    y + (h - 14) / 2,
    text, 2
  );
}

// ==========================================
// BATTERY MEASUREMENT
// ==========================================

static inline float readADC(
  uint8_t pin, float ratio
) {
  uint32_t total = 0;

  for (uint8_t i = 0;
       i < BATTERY_SAMPLE_COUNT; i++) {

    total += analogReadMilliVolts(pin);

    delay(2);
  }

  return total * ratio /
    (BATTERY_SAMPLE_COUNT * 1000.0f);
}

static inline float readBatteryVoltage() {

  return readADC(
    BATTERY_ADC1,
    BATTERY_DIVIDER_RATIO
  );
}

static inline float readBMVoltage() {

  return readADC(
    BATTERY_ADC2,
    BM_DIVIDER_RATIO
  );
}

static inline uint8_t calculateBatteryPercentage(
  float voltage
) {
  if (voltage <= BATTERY_MIN_VOLTAGE)
    return 0;

  if (voltage >= BATTERY_MAX_VOLTAGE)
    return 100;

  return (uint8_t)(
    (voltage - BATTERY_MIN_VOLTAGE) *
    100.0f /
    (BATTERY_MAX_VOLTAGE -
     BATTERY_MIN_VOLTAGE) + 0.5f
  );
}

static inline void measureBattery() {

  batteryVoltage = readBatteryVoltage();

  cell1Voltage = readBMVoltage();

  cell2Voltage =
    batteryVoltage - cell1Voltage;

  batteryPercentage = -1;

  if (cell1Voltage >= 2.5f &&
      cell1Voltage <= 4.3f &&
      cell2Voltage >= 2.5f &&
      cell2Voltage <= 4.3f) {

    batteryPercentage =
      calculateBatteryPercentage(
        batteryVoltage
      );
  }
  LEDBatteryUpdate(batteryPercentage, batteryVoltage);
  KiraBLEBattery(batteryPercentage);
}

// ==========================================
// BATTERY PERCENTAGE ONLY
// ==========================================

static inline void drawBatteryPercentage() {

  char text[8];

  if (batteryPercentage >= 0) {

    snprintf(
      text, sizeof(text),
      "%d%%", batteryPercentage
    );

  } else {

    strcpy(text, "--%");
  }

  fillRect(
    255, 5, 60, 22, TFT_BLACK
  );

  int w = strlen(text) * 12;

  drawText(
    315 - w, 9, text, 2
  );
}

// ==========================================
// HOME SCREEN
// ==========================================

static inline void drawHomeScreen() {

  drawLogo();

  drawBatteryPercentage();

  drawButton(
    5, 201, 84, 34, "APPS"
  );

  drawButton(
    203, 201, 112, 34, "SETTINGS"
  );
}

// ==========================================
// APPS SCREEN
// ==========================================

// App positions use physical screen coordinates.
struct AppTile {
  const uint16_t* logo;
  const char* label;
  uint16_t centerX;
  uint8_t topY;
};

static const AppTile appTiles[] = {
  {yt,      "YOUTUBE",  40, 49},
  {ytm,     "YT MUSIC",120, 49},
  {spotify, "SPOTIFY", 200, 49},
  {chrome,  "CHROME",  280, 49},
  {wa,      "WHATSAPP", 40, 123},
  {ig,      "INSTAGRAM",120,123},
  {nf,      "NETFLIX", 200, 123},
  {prime,   "PRIME",   280, 123}
};
static constexpr uint8_t APP_COUNT = sizeof(appTiles) / sizeof(appTiles[0]);
static int8_t selectedApp = -1;

static inline void drawAppLogo(int x, int y, const uint16_t* logo) {
  constexpr int size = 48;
  uint16_t bx = TFT_WIDTH - x - size;
  setWindow(bx, y, bx + size - 1, y + size - 1);
  beginPixels();
  for (int py = 0; py < size; ++py) {
    for (int px = 0; px < size; ++px) {
      int sx = 23 - px / 2;
      int sy = py / 2;
      sendPixel(pgm_read_word(logo + sy * 24 + sx));
    }
  }
  endPixels();
}

static inline void drawAppTile(uint8_t index) {
  const AppTile& a = appTiles[index];
  drawAppLogo(a.centerX - 24, a.topY, a.logo);
  int tw = strlen(a.label) * 6;
  drawText(a.centerX - tw / 2, a.topY + 52, a.label, 1);
  drawBorder(a.centerX - 36, a.topY - 2, 72, 65,
             selectedApp == index ? 0x07E0 : TFT_BLACK);
}

static inline void drawAppsScreen() {
  fillScreen(TFT_BLACK);
  drawCenteredText(15, "APPS", 3);
  fillRect(10, 43, 300, 1, TFT_GREY);
  for (uint8_t i = 0; i < APP_COUNT; ++i) drawAppTile(i);
  drawButton(5, 201, 84, 34, "BACK");
}

// ==========================================
// SETTINGS SCREEN
// ==========================================

static inline void drawPageTitle(const char* title) {
  fillScreen(TFT_BLACK);
  drawCenteredText(15, title, 2);
  fillRect(10, 43, 300, 1, TFT_GREY);
  drawButton(5, 201, 84, 34, "BACK");
}
static inline void drawSettingsScreen() {
  drawPageTitle("SETTINGS");
  const char* labels[] = {"LED CONTROL", "DISPLAY CONTROL", "CONNECTION INFO", "ABOUT KIRA", "FACTORY RESET"};
  for (int i=0;i<5;i++) drawButton(10,48+i*30,300,27,labels[i]);
  drawBorder(10,168,300,27,0xF800);
}
static inline void drawDisplayControlScreen() {
  drawPageTitle("DISPLAY CONTROL");
  const char* labels[] = {"BRIGHTNESS", "DISPLAY TIMEOUT", "SYSTEM SLEEP"};
  for (int i=0;i<3;i++) {
    int y=53+i*48;
    drawText(10,y+10,labels[i],1);
    drawButton(175,y,35,32,"-");
    drawButton(275,y,35,32,"+");
    char value[8];
    unsigned v = i==0 ? displayBrightness : (i==1 ? displayTimeoutSeconds[displayTimeoutIndex] : sleepTimeoutSeconds[sleepTimeoutIndex]);
    if(i==0) snprintf(value,sizeof(value),"%u",v);
    else if(!v) strcpy(value,"OFF");
    else snprintf(value,sizeof(value),"%uM",v/60);
    drawText(242-strlen(value)*6,y+9,value,2);
  }
  drawText(10,190,"CHECKING SLEEP",1);
}
static inline void drawConnectionScreen() {
  drawPageTitle("CONNECTION INFO");
  drawCenteredText(62,kiraProgrammingSession ? "PROGRAMMING" : currentMode==USB_MODE ? "USB WIRED" : currentMode==BLE_MODE ? "BLUETOOTH" : "ESP-NOW",2);
  drawCenteredText(100,kiraProgrammingSession ? (kiraAPActive ? "AP ACTIVE" : "AP INACTIVE") : currentMode==BLE_MODE ? (bleKeyboard.isPaired() ? "READY" : bleKeyboard.isConnected() ? "CONNECTING" : "DISCONNECTED") : "MODE SELECTED",2);
  if(!kiraProgrammingSession && currentMode!=BLE_MODE) drawCenteredText(135,"HOST STATUS UNKNOWN",1);
}
static inline void drawAboutScreen() {
  drawPageTitle("ABOUT KIRA");
  drawCenteredText(58,"KIRA",3);
  drawCenteredText(98,"UNIFIED MULTIMEDIA",2);
  drawCenteredText(120,"CONTROLLER",2);
  drawCenteredText(151,"ESP32-S3",2);
  drawCenteredText(177,"V1.0 DEVELOPMENT",1);
}
static inline void drawResetScreen() {
  drawPageTitle("FACTORY RESET");
  drawCenteredText(70,"ERASE SAVED SETTINGS",2);
  drawCenteredText(96,"AND BUTTON CONFIGS",2);
  drawCenteredText(130,"BLUETOOTH PAIRINGS TOO",1);
  drawCenteredText(155,"ARE YOU SURE",2);
  drawButton(205,201,110,34,"RESET");
  drawBorder(205,201,110,34,0xF800);
}

// ==========================================
// RGB LED CONTROL AND STATIC COLOUR
// ==========================================
static inline uint16_t ledRGB565(uint32_t rgb) {
  return ((rgb >> 8) & 0xF800) | ((rgb >> 5) & 0x07E0) | ((rgb >> 3) & 0x001F);
}
static inline void drawLEDValues() {
  drawButton(130,48,180,27,LEDGetPower()?"ON":"OFF");
  drawBorder(130,48,180,27,LEDGetPower()?0x07E0:0xF800);
  char brightness[5];
  snprintf(brightness,sizeof(brightness),"%u",(unsigned)LEDGetBrightness());
  const char* values[]={brightness,LEDGetEffectName(),LEDGetEffect()==LED_STATIC?"-":LEDGetVariantName(),LEDGetEffect()==LED_STATIC?"-":LEDGetSpeedName()};
  for(int i=0;i<4;++i) {
    int y=78+i*30;
    fillRect(161,y,118,27,TFT_BLACK);
    int scale=strlen(values[i])<=9?2:1;
    drawText(220-strlen(values[i])*3*scale,y+(27-7*scale)/2,values[i],scale);
  }
}
static inline void drawLEDControlScreen() {
  drawPageTitle("LED CONTROL");
  const char* labels[]={"POWER","BRIGHTNESS","EFFECT","VARIANT","SPEED"};
  for(int i=0;i<5;++i) {
    int y=48+i*30;
    drawText(10,y+7,labels[i],2);
    if(i) { drawButton(130,y,30,27,"-"); drawButton(280,y,30,27,"+"); }
  }
  drawLEDValues();
  drawButton(130,201,185,34,"STATIC COLOUR");
}
static const uint32_t ledPalette[]={
  0xFF0000,0xFF6400,0xFFFF00,0x8CFF00,0x00FF00,0x00FF96,
  0x00FFFF,0x00A0FF,0x0000FF,0x8000FF,0xFF00FF,0xFF288C,
  0xFFB464,0xFFFFFF,0xB4B4B4,0x00B496,0xFFBE00,0xDC003C
};
static inline void drawLEDColourScreen() {
  drawPageTitle("STATIC COLOUR");
  uint32_t selected=LEDGetColor();
  for(int i=0;i<18;++i) {
    int x=10+(i%6)*50,y=48+(i/6)*23;
    fillRect(x,y,46,20,ledRGB565(ledPalette[i]));
    drawBorder(x,y,46,20,selected==ledPalette[i]?TFT_WHITE:TFT_GREY);
  }
  const uint8_t values[]={LEDGetRed(),LEDGetGreen(),LEDGetBlue()};
  const char* labels[]={"R","G","B"};
  for(int c=0;c<3;++c) {
    int y=120+c*25;
    drawText(5,y+6,labels[c],1);
    for(int v=0;v<256;++v) {
      uint32_t rgb=selected;
      int shift=16-c*8;
      rgb=(rgb & ~(0xFFUL<<shift)) | ((uint32_t)v<<shift);
      fillRect(20+v,y,1,19,ledRGB565(rgb));
    }
    drawBorder(20,y,256,19,TFT_GREY);
    int marker=20+values[c];
    drawBorder(constrain(marker-2,20,271),y,5,19,TFT_WHITE);
    char value[5]; snprintf(value,sizeof(value),"%u",(unsigned)values[c]);
    drawText(282,y+6,value,1);
  }
  fillRect(100,201,215,34,ledRGB565(selected));
  drawBorder(100,201,215,34,TFT_WHITE);
}

// ==========================================
// SCREEN SWITCHING
// ==========================================

static void drawTimerValue() {
  uint32_t sec = (timerLeft() + 999UL) / 1000UL;
  char value[8]; snprintf(value,sizeof(value),"%02u:%02u",(unsigned)(sec/60),(unsigned)(sec%60));
  fillRect(0,48,320,54,TFT_BLACK);
  drawCenteredText(53,value,4);
  if(timerFinished) drawCenteredText(85,"TIME UP",2);
}
static void drawTimerScreen() {
  fillScreen(TFT_BLACK); drawCenteredText(15,"TIMER",3);
  fillRect(10,43,300,1,TFT_GREY); drawTimerValue();
  const char* labels[]={"3M","5M","10M","CUSTOM"};
  for(int i=0;i<4;i++) drawButton(5+i*79,106,76,32,labels[i]);
  if(timerCustom) {
    drawButton(45,145,40,30,"-"); drawButton(235,145,40,30,"+");
    char v[12]; snprintf(v,sizeof(v),"%u MIN",(unsigned)timerMinutes); drawCenteredText(153,v,2);
  }
  drawButton(5,201,84,34,"BACK");
  drawButton(95,201,120,34,timerRunning?"PAUSE":(timerRemaining && timerRemaining < timerMinutes*60000UL?"RESUME":"START"));
  drawButton(221,201,94,34,"RESET");
}
static inline void showScreen(Screen screen) {

  currentScreen = screen;

  SPI.beginTransaction(displaySPI);

  switch (screen) {

    case HOME_SCREEN:
      drawHomeScreen();
      break;

    case APPS_SCREEN:
      drawAppsScreen();
      break;

    case SETTINGS_SCREEN:
      drawSettingsScreen();
      break;

    case LED_SCREEN:
      drawLEDControlScreen();
      break;
    case LED_COLOUR_SCREEN: drawLEDColourScreen(); break;
    case DISPLAY_SCREEN: drawDisplayControlScreen(); break;
    case CONNECTION_SCREEN: drawConnectionScreen(); break;
    case ABOUT_SCREEN: drawAboutScreen(); break;
    case RESET_SCREEN: drawResetScreen(); break;
    case TIMER_SCREEN: drawTimerScreen(); break;
  }

  SPI.endTransaction();
}

// ==========================================
// TOUCH BUTTON DETECTION
// ==========================================

static inline bool insideButton(
  int tx, int ty,
  int x, int y, int w, int h
) {
  return tx >= x &&
         tx < x + w &&
         ty >= y &&
         ty < y + h;
}

// ==========================================
// TOUCH NAVIGATION
// ==========================================

static inline void updateTouch() {

  static unsigned long lastTouch = 0;
  static bool pressed = false, ignoreTouch = false;
  static int startX=0,startY=0,endX=0,endY=0;
  static Screen startScreen=HOME_SCREEN;
  unsigned long now=millis();
  if(now-lastTouch<TOUCH_INTERVAL) return;
  lastTouch=now;
  digitalWrite(TFT_CS,HIGH);
  if(touch.touched()) {
    bool asleep=displayAsleep; displayActivity();
    TS_Point p=touch.getPoint();
    int x=constrain(map(p.y,RAW_Y_MIN,RAW_Y_MAX,0,TFT_WIDTH-1),0,TFT_WIDTH-1);
    int y=constrain(map(p.x,RAW_X_MIN,RAW_X_MAX,0,TFT_HEIGHT-1),0,TFT_HEIGHT-1);
    if(!pressed) { pressed=true; ignoreTouch=asleep; startX=x; startY=y; startScreen=currentScreen; }
    endX=x; endY=y; return;
  }
  if(!pressed) return;
  pressed=false;
  if(ignoreTouch || startScreen!=currentScreen) return;
  int dx=endX-startX, dy=endY-startY;
  if(abs(dx)>=65 && abs(dx)>2*abs(dy)) {
    if(currentScreen==HOME_SCREEN && dx<0) showScreen(TIMER_SCREEN);
    else if(currentScreen==TIMER_SCREEN && dx>0) showScreen(HOME_SCREEN);
    return;
  }
  if(abs(dx)>25 || abs(dy)>25) return;
  int x=startX,y=startY;
  if(currentScreen==TIMER_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) { showScreen(HOME_SCREEN); return; }
    for(int i=0;i<4;i++) if(insideButton(x,y,5+i*79,106,76,32)) {
      if(i==3) { timerCustom=true; } else { const uint8_t presets[]={3,5,10}; timerCustom=false; timerSelect(presets[i]); }
      showScreen(TIMER_SCREEN); return;
    }
    if(timerCustom && (insideButton(x,y,45,145,40,30)||insideButton(x,y,235,145,40,30))) {
      timerSelect(constrain((int)timerMinutes+(x<100?-1:1),1,99));
    } else if(insideButton(x,y,95,201,120,34)) {
      if(timerRunning) { timerRemaining=timerLeft(); timerRunning=false; }
      else { if(!timerRemaining) timerSelect(timerMinutes); timerStarted=millis(); timerRunning=true; timerFinished=false; }
    } else if(insideButton(x,y,221,201,94,34)) timerSelect(timerMinutes);
    else return;
    showScreen(TIMER_SCREEN); return;
  }

  // ======================================
  // HOME SCREEN
  // ======================================

  if (currentScreen == HOME_SCREEN) {

    if (insideButton(
      x, y, 5, 201, 84, 34
    )) {

      showScreen(APPS_SCREEN);

    } else if (insideButton(
      x, y, 203, 201, 112, 34
    )) {

      showScreen(SETTINGS_SCREEN);
    }
  }

  // ======================================
  // APPS SCREEN
  // ======================================

  else if (currentScreen == APPS_SCREEN) {
    if (insideButton(x, y, 5, 201, 84, 34)) {
      selectedApp = -1;
      showScreen(HOME_SCREEN);
      return;
    }
    for (uint8_t i = 0; i < APP_COUNT; ++i) {
      const AppTile& a = appTiles[i];
      if (insideButton(x, y, a.centerX - 36, a.topY - 2, 72, 65)) {
        int8_t previous = selectedApp;
        selectedApp = i;
        SPI.beginTransaction(displaySPI);
        if (previous >= 0 && previous != selectedApp) drawAppTile(previous);
        drawAppTile(i);
        SPI.endTransaction();
        launchKiraApp(i);
        return;
      }
    }
  }

  // ======================================
  // SETTINGS SCREEN
  // ======================================

  else if (currentScreen == SETTINGS_SCREEN) {
    const Screen pages[] = {LED_SCREEN, DISPLAY_SCREEN, CONNECTION_SCREEN, ABOUT_SCREEN, RESET_SCREEN};
    for(int i=0;i<5;i++) if(insideButton(x,y,10,48+i*30,300,27)) { showScreen(pages[i]); return; }
    if(insideButton(x,y,5,201,84,34)) showScreen(HOME_SCREEN);
  }
  else if (currentScreen == DISPLAY_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) { showScreen(SETTINGS_SCREEN); return; }
    for(int i=0;i<3;i++) {
      int y0=53+i*48;
      int delta=insideButton(x,y,175,y0,35,32) ? -1 : insideButton(x,y,275,y0,35,32) ? 1 : 0;
      if(!delta) continue;
      if(i==0) { displayBrightness=constrain((int)displayBrightness+delta*10,10,250); ledcWrite(TFT_LED,displayBrightness); }
      else if(i==1) displayTimeoutIndex=constrain((int)displayTimeoutIndex+delta,0,4);
      else sleepTimeoutIndex=constrain((int)sleepTimeoutIndex+delta,0,4);
      KiraSave("tft",displayBrightness);
      KiraSave("dispTime",displayTimeoutIndex);
      KiraSave("sleepTime",sleepTimeoutIndex);
      showScreen(DISPLAY_SCREEN); return;
    }
  }
  else if(currentScreen==RESET_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) { showScreen(SETTINGS_SCREEN); return; }
    if(insideButton(x,y,205,201,110,34)) {
      if(kiraProgrammingSession) stopKiraProgrammingSession();
      if(currentMode==ESPNOW_MODE) { esp_now_deinit(); WiFi.mode(WIFI_OFF); }
      if(bleRunning) { bleKeyboard.end(); bleRunning=false; }
      if(!NimBLEDevice::isInitialized()) NimBLEDevice::init("KIRA");
      bool ok=NimBLEDevice::isInitialized();
      if(ok) { bleKeyboard.clearBonds(); ok=NimBLEDevice::getNumBonds()==0; }
      if(ok) ok=KiraClear("KIRA_BT") && KiraClear("KIRA_CFG") && KiraClear("KIRA_SET");
      if(ok) ESP.restart();
      SPI.beginTransaction(displaySPI);
      fillRect(5,110,310,75,TFT_BLACK);
      drawCenteredText(135,"RESET FAILED RESTART",2);
      SPI.endTransaction();
      return;
    }
  }
  else if(currentScreen==CONNECTION_SCREEN || currentScreen==ABOUT_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) showScreen(SETTINGS_SCREEN);
  }

  // ======================================
  // LED CONTROL SCREEN
  // ======================================

  else if (currentScreen == LED_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) { showScreen(SETTINGS_SCREEN); return; }
    if(insideButton(x,y,130,201,185,34)) { showScreen(LED_COLOUR_SCREEN); return; }
    if(insideButton(x,y,130,48,180,27)) LEDToggle();
    else {
      bool changed=false;
      for(int i=0;i<4;++i) {
        int y0=78+i*30;
        int delta=insideButton(x,y,130,y0,30,27)?-1:insideButton(x,y,280,y0,30,27)?1:0;
        if(!delta) continue;
        if(i==0) { if(delta>0) LEDBrightnessUp(); else LEDBrightnessDown(); }
        else if(i==1) { if(delta>0) LEDNextEffect(); else LEDPreviousEffect(); }
        else if(LEDGetEffect()!=LED_STATIC) {
          if(i==2) { if(delta>0) LEDNextVariant(); else LEDPreviousVariant(); }
          else { if(delta>0) LEDSpeedUp(); else LEDSpeedDown(); }
        } else return;
        changed=true; break;
      }
      if(!changed) return;
    }
    SPI.beginTransaction(displaySPI); drawLEDValues(); SPI.endTransaction();
  }
  else if(currentScreen==LED_COLOUR_SCREEN) {
    if(insideButton(x,y,5,201,84,34)) { showScreen(LED_SCREEN); return; }
    for(int i=0;i<18;++i) {
      if(insideButton(x,y,10+(i%6)*50,48+(i/6)*23,46,20)) {
        uint32_t rgb=ledPalette[i];
        LEDColor((uint8_t)(rgb>>16),(uint8_t)(rgb>>8),(uint8_t)rgb);
        showScreen(LED_COLOUR_SCREEN); return;
      }
    }
    for(int c=0;c<3;++c) {
      if(insideButton(x,y,20,120+c*25,256,19)) {
        uint8_t rgb[]={LEDGetRed(),LEDGetGreen(),LEDGetBlue()};
        rgb[c]=(uint8_t)(x-20);
        LEDColor(rgb[0],rgb[1],rgb[2]);
        showScreen(LED_COLOUR_SCREEN); return;
      }
    }
  }
}

} // namespace KiraDisplay

// ==========================================
// DISPLAY INITIALIZATION
// ==========================================

inline void DisplayInit() {

  using namespace KiraDisplay;

  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TOUCH_CS, OUTPUT);

  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TOUCH_CS, HIGH);

  SPI.begin(
    TFT_SCK,
    TFT_MISO,
    TFT_MOSI,
    TFT_CS
  );

  displayBrightness=constrain(KiraGet("tft",TFT_BRIGHTNESS),10UL,250UL);
  displayTimeoutIndex=constrain(KiraGet("dispTime",1),0UL,4UL);
  sleepTimeoutIndex=constrain(KiraGet("sleepTime",2),0UL,4UL);
  // TFT backlight
  ledcAttach(TFT_LED, 5000, 8);

  ledcWrite(
    TFT_LED,
    displayBrightness
  );

  // Battery ADC
  analogReadResolution(12);

  analogSetPinAttenuation(
    BATTERY_ADC1, ADC_11db
  );

  analogSetPinAttenuation(
    BATTERY_ADC2, ADC_11db
  );

  // TFT hardware reset
  digitalWrite(TFT_RST, HIGH);
  delay(100);

  digitalWrite(TFT_RST, LOW);
  delay(100);

  digitalWrite(TFT_RST, HIGH);
  delay(100);

  // TFT initialization
  SPI.beginTransaction(displaySPI);

  writeCommand(0x01);
  delay(150);

  writeCommand(0x11);
  delay(120);

  writeCommand(0x3A);
  writeData(0x55);

  writeCommand(0x36);
  writeData(0x20);

  writeCommand(0x29);
  delay(100);

  SPI.endTransaction();

  // Touchscreen initialization
  touch.begin(SPI);

  touch.setRotation(2);
}

// ==========================================
// DISPLAY HOME SCREEN
// ==========================================

inline void DisplayLogo() {

  KiraDisplay::measureBattery();

  KiraDisplay::showScreen(
    KiraDisplay::HOME_SCREEN
  );
}

// ==========================================
// BATTERY UPDATE
// ==========================================

inline void BatteryDisplayUpdate() {

  using namespace KiraDisplay;

  static unsigned long last = 0;

  if (millis() - last <
      BATTERY_UPDATE_INTERVAL) return;

  last = millis();

  measureBattery();

  // Display battery only on home screen
  if (currentScreen != HOME_SCREEN)
    return;

  SPI.beginTransaction(displaySPI);

  drawBatteryPercentage();

  SPI.endTransaction();
}

// ==========================================
// TOUCH UPDATE
// ==========================================

inline void DisplayTouchUpdate() {

  using namespace KiraDisplay;
  // Observe physical inputs without consuming existing HID events.
  static const uint8_t pins[] = {VolCLK,VolDT,BrightCLK,BrightDT,VERT_CLK,VERT_DT,HORZ_CLK,HORZ_DT};
  static uint32_t previous = 0;
  static bool initialized = false;
  uint32_t levels=0;
  bool held=false;
  for(int i=0;i<NUM_BUTTONS;i++) { bool high=digitalRead(buttons[i].pin); if(high) levels|=1UL<<i; else held=true; }
  for(unsigned i=0;i<sizeof(pins);i++) if(digitalRead(pins[i])) levels|=1UL<<(NUM_BUTTONS+i);
  if(!initialized || levels!=previous || held || kiraProgrammingSession) displayActivity();
  initialized=true; previous=levels;
  updateTouch();
  if(timerRunning && timerLeft()==0) {
    timerRunning=false; timerRemaining=0; timerFinished=true;
    displayActivity(); LEDTimerAlert(); showScreen(TIMER_SCREEN);
  }
  static uint32_t lastTimerSecond=UINT32_MAX;
  uint32_t timerSecond=(timerLeft()+999UL)/1000UL;
  if(!displayAsleep && currentScreen==TIMER_SCREEN && timerSecond!=lastTimerSecond) {
    SPI.beginTransaction(displaySPI); drawTimerValue(); SPI.endTransaction();
    lastTimerSecond=timerSecond;
  }
  unsigned long now=millis();
  uint16_t timeout=displayTimeoutSeconds[displayTimeoutIndex];
  if(!displayAsleep && timeout && now-lastDisplayActivity >= timeout*1000UL) { displayAsleep=true; ledcWrite(TFT_LED,0); }
  static unsigned long lastRefresh=0;
  if(!displayAsleep && currentScreen==CONNECTION_SCREEN && now-lastRefresh>=2000) {
    lastRefresh=now;
    SPI.beginTransaction(displaySPI); drawConnectionScreen(); SPI.endTransaction();
  }
}
