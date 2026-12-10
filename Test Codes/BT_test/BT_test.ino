#include <HijelHID_BLEKeyboard.h>

HijelHID_BLEKeyboard keyboard("KIRA1", "KIRA1", 100);

void setup() {
  Serial.begin(115200);

  keyboard.setLogLevel(HIDLogLevel::Verbose);

  // Default is Just Works pairing.
  keyboard.begin();

  Serial.println("Started");
}

void loop() {

  if (keyboard.isPaired()) {
    keyboard.println("Hello from KIRA!");
    delay(3000);
  }

  delay(100);
}