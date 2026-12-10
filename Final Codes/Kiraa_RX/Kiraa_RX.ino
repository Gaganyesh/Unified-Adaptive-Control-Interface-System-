ht#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "USB.h"
#include "USBHIDKeyboard.h"
#include "USBHIDConsumerControl.h"
#include "USBHIDMouse.h"

USBHIDKeyboard Keyboard;
USBHIDConsumerControl Consumer;
USBHIDMouse Mouse;

// ============================================================
// KIRA APP LAUNCH TIMING
// ============================================================

#define APP_USB_KEY_HOLD      20
#define APP_USB_RUN_DELAY     100
#define APP_USB_ENTER_DELAY   20

// ============================================================
// KIRA ESP-NOW COMMANDS
// ============================================================

enum KiraCommand : uint8_t
{
  CMD_NONE = 0,

  // Media
  CMD_PLAY_PAUSE,
  CMD_NEXT,
  CMD_PREVIOUS,

  // Volume
  CMD_VOLUME_UP,
  CMD_VOLUME_DOWN,
  CMD_MUTE,

  // Brightness
  CMD_BRIGHTNESS_UP,
  CMD_BRIGHTNESS_DOWN,

  // Mouse
  CMD_MOUSE_BACK,
  CMD_MOUSE_FORWARD,

  // Scroll
  CMD_SCROLL,
  CMD_SCROLL_H,

  // Keyboard shortcut
  CMD_WIN_D,
  CMD_LAUNCH_APP
};

// ============================================================
// ESP-NOW PACKET
// ============================================================

struct KiraPacket
{
  uint8_t command;
  int16_t value;
};

static QueueHandle_t commandQueue = nullptr;

// ============================================================
// UNIVERSAL WINDOWS APP LAUNCHER
// ============================================================

static void launchApp(int16_t id)
{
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

  if (id < 0 ||
      id >= (int)(sizeof(commands) / sizeof(commands[0])))
  {
    return;
  }

  const char* command = commands[id];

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
}

// ============================================================
// ESP-NOW RECEIVE CALLBACK
// ============================================================

void onDataRecv(
  const esp_now_recv_info_t *info,
  const uint8_t *data,
  int len
)
{
  if (len != sizeof(KiraPacket))
  {
    Serial.print("Invalid packet size: ");
    Serial.println(len);
    return;
  }

  KiraPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (commandQueue != nullptr)
  {
    xQueueSend(commandQueue, &packet, 0);
  }
}

// ============================================================
// PROCESS RECEIVED COMMAND
// ============================================================

static void processPacket(const KiraPacket& packet)
{
  Serial.print("Command: ");
  Serial.print(packet.command);

  Serial.print("  Value: ");
  Serial.println(packet.value);

  switch (packet.command)
  {
    // --------------------------------------------------------
    // MEDIA
    // --------------------------------------------------------

    case CMD_PLAY_PAUSE:

      Consumer.press(CONSUMER_CONTROL_PLAY_PAUSE);
      delay(10);
      Consumer.release();

      break;


    case CMD_NEXT:

      Consumer.press(CONSUMER_CONTROL_SCAN_NEXT);
      delay(10);
      Consumer.release();

      break;


    case CMD_PREVIOUS:

      Consumer.press(CONSUMER_CONTROL_SCAN_PREVIOUS);
      delay(10);
      Consumer.release();

      break;


    // --------------------------------------------------------
    // VOLUME
    // --------------------------------------------------------

    case CMD_VOLUME_UP:

      Consumer.press(CONSUMER_CONTROL_VOLUME_INCREMENT);
      delay(10);
      Consumer.release();

      break;


    case CMD_VOLUME_DOWN:

      Consumer.press(CONSUMER_CONTROL_VOLUME_DECREMENT);
      delay(10);
      Consumer.release();

      break;


    case CMD_MUTE:

      Consumer.press(CONSUMER_CONTROL_MUTE);
      delay(10);
      Consumer.release();

      break;


    // --------------------------------------------------------
    // BRIGHTNESS
    // --------------------------------------------------------

    case CMD_BRIGHTNESS_UP:

      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_INCREMENT);
      delay(10);
      Consumer.release();

      break;


    case CMD_BRIGHTNESS_DOWN:

      Consumer.press(CONSUMER_CONTROL_BRIGHTNESS_DECREMENT);
      delay(10);
      Consumer.release();

      break;


    // --------------------------------------------------------
    // MOUSE
    // --------------------------------------------------------

    case CMD_MOUSE_BACK:

      Mouse.click(MOUSE_BACKWARD);

      break;


    case CMD_MOUSE_FORWARD:

      Mouse.click(MOUSE_FORWARD);

      break;


    // --------------------------------------------------------
    // VERTICAL SCROLL
    // --------------------------------------------------------

    case CMD_SCROLL:

      Mouse.move(
        0,
        0,
        packet.value
      );

      break;


    // --------------------------------------------------------
    // HORIZONTAL SCROLL
    // --------------------------------------------------------

    case CMD_SCROLL_H:

      Mouse.move(
        0,
        0,
        0,
        packet.value
      );

      break;


    // --------------------------------------------------------
    // WIN + D
    // --------------------------------------------------------

    case CMD_WIN_D:

      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press('d');

      delay(10);

      Keyboard.release('d');
      Keyboard.release(KEY_LEFT_GUI);

      break;


    // --------------------------------------------------------
    // APPLICATION LAUNCHER
    // --------------------------------------------------------

    case CMD_LAUNCH_APP:

      launchApp(packet.value);

      break;


    default:

      Serial.println("Unknown command");

      break;
  }
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" KIRA ESP-NOW USB RECEIVER");
  Serial.println("==============================");

  // ----------------------------------------------------------
  // USB HID
  // ----------------------------------------------------------

  Keyboard.begin();
  Consumer.begin();
  Mouse.begin();

  USB.begin();

  delay(500);

  Serial.println("USB HID started.");

  // ----------------------------------------------------------
  // WIFI / ESP-NOW
  // ----------------------------------------------------------

  WiFi.mode(WIFI_STA);

  Serial.print("Receiver MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK)
  {
    Serial.println("ESP-NOW initialization FAILED!");
    return;
  }

  commandQueue = xQueueCreate(32, sizeof(KiraPacket));

  if (commandQueue == nullptr)
  {
    Serial.println("Command queue allocation failed");
    return;
  }

  esp_now_register_recv_cb(onDataRecv);

  Serial.println("ESP-NOW receiver ready.");
  Serial.println("Waiting for KIRA commands...");
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  KiraPacket packet;

  if (commandQueue != nullptr &&
      xQueueReceive(
        commandQueue,
        &packet,
        pdMS_TO_TICKS(10)
      ) == pdTRUE)
  {
    processPacket(packet);
  }
  else
  {
    delay(1);
  }
}
