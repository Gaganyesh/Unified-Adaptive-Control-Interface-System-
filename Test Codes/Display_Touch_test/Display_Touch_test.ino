#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <string.h>

// =====================================
// KIRA ESP32-S3 PIN CONFIGURATION
// =====================================
#define TFT_CS       10
#define TFT_DC        9
#define TFT_RST       8
#define TFT_LED       7
#define TFT_SCK      12
#define TFT_MOSI     11
#define TFT_MISO     48
#define TOUCH_CS     47

#define TFT_WIDTH    240
#define TFT_HEIGHT   320

#define BLACK        0x0000
#define WHITE        0xFFFF

// =====================================
// TOUCH CONFIGURATION
// =====================================
XPT2046_Touchscreen touch(TOUCH_CS);

// Raw calibration — verify against your panel
#define RAW_X_MIN       200
#define RAW_X_MAX      3900
#define RAW_Y_MIN       200
#define RAW_Y_MAX      3900

#define BRUSH_SIZE       4     // half-size of brush square (9x9 total)
#define PIXEL_LIFE    1000     // trail lifetime in ms
#define TOUCH_INTERVAL  12     // min ms between touch samples

// =====================================
// TRAIL STAMP RING BUFFER
// Replaces the 300 KB per-pixel timestamp array.
// ~128 stamps * 12 bytes = ~1.5 KB.
// =====================================
#define MAX_STAMPS  128        // must be power of 2, <= 256

struct Stamp {
  uint32_t t;    // millis() when drawn
  int16_t  x;    // top-left of brush box
  int16_t  y;
  uint16_t w;    // width  (edge-clipped)
  uint16_t h;    // height
};

static Stamp   stamps[MAX_STAMPS];
static uint8_t stampHead  = 0;   // next write slot
static uint8_t stampCount = 0;   // number of live stamps

static unsigned long lastTouchRead = 0;

// Cached SPI settings
static SPISettings tftSPI(20000000, MSBFIRST, SPI_MODE0);

// =====================================
// TFT LOW LEVEL
// =====================================
static inline void tftBegin() {
  SPI.beginTransaction(tftSPI);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
}

static inline void tftEnd() {
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

void writeCommand(uint8_t cmd) {
  SPI.beginTransaction(tftSPI);
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

void writeData(uint8_t data) {
  SPI.beginTransaction(tftSPI);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data);
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

void writeData16(uint16_t data) {
  SPI.beginTransaction(tftSPI);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data >> 8);
  SPI.transfer(data & 0xFF);
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

// =====================================
// INIT
// =====================================
void initDisplay() {
  digitalWrite(TFT_LED, HIGH);

  digitalWrite(TFT_RST, HIGH); delay(100);
  digitalWrite(TFT_RST, LOW);  delay(100);
  digitalWrite(TFT_RST, HIGH); delay(100);

  writeCommand(0x01); delay(150);       // SWRESET
  writeCommand(0x11); delay(120);       // SLPOUT
  writeCommand(0x3A); writeData(0x55);  // COLMOD = 16-bit
  writeCommand(0x36); writeData(0x00);  // MADCTL
  writeCommand(0x29); delay(100);       // DISPON
}

// =====================================
// DRAWING
// =====================================
void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  writeCommand(0x2A);
  writeData16(x0); writeData16(x1);
  writeCommand(0x2B);
  writeData16(y0); writeData16(y1);
  writeCommand(0x2C);
}

void drawRectFast(int x0, int y0, int x1, int y1, uint16_t color) {
  x0 = constrain(x0, 0, TFT_WIDTH - 1);
  x1 = constrain(x1, 0, TFT_WIDTH - 1);
  y0 = constrain(y0, 0, TFT_HEIGHT - 1);
  y1 = constrain(y1, 0, TFT_HEIGHT - 1);
  if (x0 > x1 || y0 > y1) return;

  setWindow(x0, y0, x1, y1);

  uint32_t count = (uint32_t)(x1 - x0 + 1) * (y1 - y0 + 1);
  uint8_t hi = color >> 8;
  uint8_t lo = color & 0xFF;

  tftBegin();
  while (count--) {
    SPI.transfer(hi);
    SPI.transfer(lo);
    if ((count & 0x0FFF) == 0) yield();   // feed WDT on large fills
  }
  tftEnd();
}

void fillScreen(uint16_t color) {
  drawRectFast(0, 0, TFT_WIDTH - 1, TFT_HEIGHT - 1, color);
}

// =====================================
// TRAIL MANAGEMENT
// =====================================
static inline uint8_t stampIndex(uint8_t k) {
  // k = 0 -> oldest, k = stampCount-1 -> newest
  return (stampHead - stampCount + k) & (MAX_STAMPS - 1);
}

static inline bool rectOverlap(const Stamp& a, const Stamp& b) {
  return !(a.x + a.w <= b.x || b.x + b.w <= a.x ||
           a.y + a.h <= b.y || b.y + b.h <= a.y);
}

void eraseOldest() {
  if (stampCount == 0) return;

  uint8_t oldestIdx = stampIndex(0);
  Stamp& s = stamps[oldestIdx];

  // Black out the oldest brush
  drawRectFast(s.x, s.y, s.x + s.w - 1, s.y + s.h - 1, BLACK);

  // Repaint any still-live brush that overlapped it
  for (uint8_t k = 1; k < stampCount; k++) {
    Stamp& o = stamps[stampIndex(k)];
    if (rectOverlap(s, o)) {
      drawRectFast(o.x, o.y, o.x + o.w - 1, o.y + o.h - 1, WHITE);
    }
  }

  stampCount--;
}

void drawTouch(int cx, int cy) {
  int x0 = max(0, cx - BRUSH_SIZE);
  int x1 = min(TFT_WIDTH - 1, cx + BRUSH_SIZE);
  int y0 = max(0, cy - BRUSH_SIZE);
  int y1 = min(TFT_HEIGHT - 1, cy + BRUSH_SIZE);

  // If the ring is full, retire the oldest stamp before adding a new one.
  if (stampCount == MAX_STAMPS) eraseOldest();

  Stamp& s = stamps[stampHead];
  s.t = millis();
  s.x = x0;
  s.y = y0;
  s.w = x1 - x0 + 1;
  s.h = y1 - y0 + 1;

  stampHead = (stampHead + 1) & (MAX_STAMPS - 1);
  stampCount++;

  drawRectFast(x0, y0, x1, y1, WHITE);
}

void updateTrail() {
  uint32_t now = millis();

  while (stampCount > 0) {
    Stamp& s = stamps[stampIndex(0)];
    if ((uint32_t)(now - s.t) < PIXEL_LIFE) break;
    eraseOldest();
  }
}

// =====================================
// TOUCH READING
// =====================================
// void readTouch() {
//   unsigned long now = millis();
//   if (now - lastTouchRead < TOUCH_INTERVAL) return;
//   lastTouchRead = now;

//   // Ensure the TFT is deselected before the shared SPI bus is used by touch.
//   digitalWrite(TFT_CS, HIGH);

//   if (!touch.touched()) return;

//   TS_Point p = touch.getPoint();

//   // NOTE: with setRotation(1), some panels need X/Y swapped.
//   // If the crosshair moves on the wrong axis, swap these two lines.
//   int rawX = p.x;
//   int rawY = p.y;

//   int x = map(rawX, RAW_X_MIN, RAW_X_MAX, 0, TFT_WIDTH - 1);
//   int y = map(rawY, RAW_Y_MIN, RAW_Y_MAX, 0, TFT_HEIGHT - 1);

//   x = constrain(x, 0, TFT_WIDTH - 1);
//   y = constrain(y, 0, TFT_HEIGHT - 1);

//   drawTouch(x, y);
// }


void readTouch() {

  unsigned long now = millis();

  if (now - lastTouchRead < TOUCH_INTERVAL) return;

  lastTouchRead = now;

  digitalWrite(TFT_CS, HIGH);

  if (!touch.touched()) return;

  TS_Point p = touch.getPoint();

  // Reverse horizontal axis only.
  int x = map(p.x, RAW_X_MIN, RAW_X_MAX,
              0, TFT_WIDTH - 1);

  // Keep vertical axis unchanged.
  int y = map(p.y, RAW_Y_MIN, RAW_Y_MAX,
              TFT_HEIGHT - 1, 0);

  x = constrain(x, 0, TFT_WIDTH - 1);
  y = constrain(y, 0, TFT_HEIGHT - 1);

  drawTouch(x, y);
}


// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_LED, OUTPUT);
  pinMode(TOUCH_CS, OUTPUT);

  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TOUCH_CS, HIGH);
  digitalWrite(TFT_LED, HIGH);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);

  initDisplay();
  fillScreen(BLACK);

  touch.begin();
  touch.setRotation(2);

  Serial.printf("Free heap after init: %u bytes\n", ESP.getFreeHeap());
}

// =====================================
// LOOP
// =====================================
void loop() {
  readTouch();
  updateTrail();
}