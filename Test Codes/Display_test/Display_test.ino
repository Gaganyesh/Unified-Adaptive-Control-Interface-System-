#include <SPI.h>

// ✅ UPDATED PINS (ESP32-S3 FSPI)
#define TFT_CS     10
#define TFT_DC     9
#define TFT_RST    8
#define TFT_LED    7

#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// Colors
#define BLACK    0x0000
#define RED      0xF800
#define GREEN    0x07E0
#define BLUE     0x001F
#define WHITE    0xFFFF
#define YELLOW   0xFFE0
#define CYAN     0x07FF
#define MAGENTA  0xF81F

//--------------------------------

void writeCommand(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
}

void writeData(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data);
  digitalWrite(TFT_CS, HIGH);
}

void writeData16(uint16_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(data >> 8);
  SPI.transfer(data & 0xFF);
  digitalWrite(TFT_CS, HIGH);
}

//--------------------------------

void initDisplay() {
  digitalWrite(TFT_LED, HIGH);

  digitalWrite(TFT_RST, HIGH);
  delay(100);
  digitalWrite(TFT_RST, LOW);
  delay(100);
  digitalWrite(TFT_RST, HIGH);
  delay(100);

  writeCommand(0x01);
  delay(150);

  writeCommand(0x11);
  delay(120);

  writeCommand(0x3A);
  writeData(0x55); // RGB565

  writeCommand(0x36);
  writeData(0x00); // orientation (change if needed)

  writeCommand(0x29);
  delay(100);
}

//--------------------------------

void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  writeCommand(0x2A);
  writeData16(x0);
  writeData16(x1);

  writeCommand(0x2B);
  writeData16(y0);
  writeData16(y1);

  writeCommand(0x2C);
}

//--------------------------------

void fillScreen(uint16_t color) {
  setWindow(0, 0, TFT_WIDTH - 1, TFT_HEIGHT - 1);

  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);

  for (uint32_t i = 0; i < TFT_WIDTH * TFT_HEIGHT; i++) {
    SPI.transfer(color >> 8);
    SPI.transfer(color & 0xFF);
  }

  digitalWrite(TFT_CS, HIGH);
}

//--------------------------------

void showSolidColors() {
  uint16_t colors[] = {BLACK, WHITE, RED, GREEN, BLUE, YELLOW, CYAN, MAGENTA};

  for (int i = 0; i < 8; i++) {
    fillScreen(colors[i]);
    delay(800);
  }
}

//--------------------------------

void colorBars() {
  uint16_t colors[] = {RED, GREEN, BLUE, YELLOW, CYAN, MAGENTA};
  int barWidth = TFT_WIDTH / 6;

  for (int i = 0; i < 6; i++) {
    setWindow(i * barWidth, 0, (i + 1) * barWidth - 1, TFT_HEIGHT);

    digitalWrite(TFT_DC, HIGH);
    digitalWrite(TFT_CS, LOW);

    for (uint32_t p = 0; p < barWidth * TFT_HEIGHT; p++) {
      SPI.transfer(colors[i] >> 8);
      SPI.transfer(colors[i] & 0xFF);
    }

    digitalWrite(TFT_CS, HIGH);
  }

  delay(1500);
}

//--------------------------------

void gradientTest() {
  for (int y = 0; y < TFT_HEIGHT; y++) {
    uint16_t color = ((y & 0x1F) << 11) | (((255 - y) & 0x3F) << 5) | (y & 0x1F);

    setWindow(0, y, TFT_WIDTH - 1, y);

    digitalWrite(TFT_DC, HIGH);
    digitalWrite(TFT_CS, LOW);

    for (int x = 0; x < TFT_WIDTH; x++) {
      SPI.transfer(color >> 8);
      SPI.transfer(color & 0xFF);
    }

    digitalWrite(TFT_CS, HIGH);
  }

  delay(1500);
}

//--------------------------------

void setup() {
  Serial.begin(115200);

  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_LED, OUTPUT);

  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_LED, HIGH);

  // ✅ Use FSPI pins explicitly
  SPI.begin(12, -1, 11, 10);
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));

  initDisplay();
}

//--------------------------------

void loop() {
  showSolidColors();
  gradientTest();
  colorBars();
}