#include "USB.h"
#include "USBHIDMouse.h"

USBHIDMouse Mouse;

#define VERT_CLK 38  //18
#define VERT_DT  39  //21

#define HORZ_CLK 18  //38
#define HORZ_DT  21  //39

int lastVertCLK;
int lastHorzCLK;

void setup() {

  USB.begin();
  delay(500);   

  Mouse.begin();
  Serial.begin(115200);

  pinMode(VERT_CLK, INPUT_PULLUP);
  pinMode(VERT_DT, INPUT_PULLUP);

  pinMode(HORZ_CLK, INPUT_PULLUP);
  pinMode(HORZ_DT, INPUT_PULLUP);

  lastVertCLK = digitalRead(VERT_CLK);
  lastHorzCLK = digitalRead(HORZ_CLK);

  Serial.println("Encoder Test Ready");
}

void loop() {

  // ===== Encoder 3 =====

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