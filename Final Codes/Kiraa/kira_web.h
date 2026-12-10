#pragma once

#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <DNSServer.h>        // ADDED FOR CAPTIVE PORTAL
#include "web_ui.h"

// =====================================================
// KIRA WEB SERVER
// =====================================================

WebServer server(80);
DNSServer dnsServer;          // ADDED FOR CAPTIVE PORTAL
const byte DNS_PORT = 53;     // ADDED FOR CAPTIVE PORTAL
Preferences prefs;

//////NEW/////////
// =====================================================
// TEMPORARY PROGRAMMING AP
// =====================================================

bool kiraAPActive = false;
bool kiraProgrammingStopRequested = false;

unsigned long kiraAPStartTime = 0;
const unsigned long KIRA_AP_TIMEOUT = 5UL * 60UL * 1000UL;

bool kiraWebRoutesRegistered = false;
///////////NEW-END/////////

static const char* KIRA_PREF_NAMESPACE = "KIRA_CFG";

// =====================================================
// BUTTON CONFIGURATION STRUCTURES
// =====================================================

struct ButtonDefinition {
  const char* id;
  const char* label;
  bool programmable;
  bool singlePressSupported;
  bool doublePressSupported;
  bool longPressSupported;
};

static const ButtonDefinition kButtonList[] = {
  { "PLAY", "Play / Pause", false, true, false, false },
  { "NEXT", "Next",         false, true, false, false },
  { "PREV", "Previous",     false, true, false, false },
  { "BTN1", "Button 1",     true,  true, true, true  },
  { "BTN2", "Button 2",     true,  true, true, true  },
  { "BTN3", "Button 3",     true,  true, true, true  },
  { "BTN4", "Button 4",     true,  true, true, true  },
  { "BTN5", "Button 5",     true,  true, true, true  }
};

static const size_t BUTTON_COUNT =
  sizeof(kButtonList) / sizeof(kButtonList[0]);

// =====================================================
// EVENT DEFINITIONS
// =====================================================

struct ButtonEvent {
  const char* name;
  const char* storageSuffix;
};

static const ButtonEvent kButtonEvents[] = {
  { "singlePress", "s" },
  { "doublePress", "d" },
  { "longPress",   "l" }
};

static const size_t EVENT_COUNT =
  sizeof(kButtonEvents) / sizeof(kButtonEvents[0]);

// =====================================================
// JSON RESPONSE HELPERS
// =====================================================

void sendJsonError(int statusCode, const char* message) {
  DynamicJsonDocument doc(256);
  doc["ok"] = false;
  doc["error"] = message;
  String response;
  serializeJson(doc, response);
  server.send(statusCode, "application/json", response);
}

void sendJsonDocument(DynamicJsonDocument& doc) {
  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

// =====================================================
// BUTTON VALIDATION
// =====================================================

int getButtonIndex(const String& buttonId) {
  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    if (buttonId == kButtonList[i].id) {
      return (int)i;
    }
  }
  return -1;
}

bool isKnownButton(const String& buttonId) {
  return getButtonIndex(buttonId) >= 0;
}

bool isEventSupported(const ButtonDefinition& button, const String& eventName) {
  if (eventName == "singlePress") return button.singlePressSupported;
  if (eventName == "doublePress") return button.doublePressSupported;
  if (eventName == "longPress")   return button.longPressSupported;
  return false;
}

// =====================================================
// ACTION VALIDATION
// =====================================================

bool isKnownAction(const String& type, const String& action) {
  if (type == "none") {
    return action == "none";
  }
  if (type == "media") {
    return (
      action == "play_pause"  ||
      action == "next"        ||
      action == "previous"    ||
      action == "volume_up"   ||
      action == "volume_down" ||
      action == "mute"
    );
  }
  if (type == "system") {
    return action == "show_desktop";
  }
  if (type == "shortcut") {
    return action == "custom";
  }
  return false;
}

// =====================================================
// COMPACT PREFERENCES STORAGE KEYS
// =====================================================

String getButtonStoragePrefix(const String& buttonId) {
  if (buttonId == "PREV") return "p";
  if (buttonId.startsWith("BTN")) {
    return buttonId.substring(3);
  }
  return "";
}

String getStorageKey(const String& buttonId, const String& eventName) {
  String prefix = getButtonStoragePrefix(buttonId);
  String suffix;

  if (eventName == "singlePress")      suffix = "s";
  else if (eventName == "doublePress") suffix = "d";
  else if (eventName == "longPress")   suffix = "l";
  else return "";

  if (prefix.length() == 0) return "";
  return prefix + "_" + suffix;
}

// =====================================================
// DEFAULT CONFIGURATION
// =====================================================

String getDefaultActionValue(const String& eventName, const String& buttonId) {
  return "{\"type\":\"none\",\"action\":\"none\"}";
}

// =====================================================
// READ CONFIGURATION
// =====================================================

String readButtonConfig(const String& buttonId, const String& eventName) {
  String key = getStorageKey(buttonId, eventName);
  if (key.length() == 0) {
    return getDefaultActionValue(eventName, buttonId);
  }
  String value = prefs.getString(key.c_str(), "");
  if (value.length() == 0) {
    return getDefaultActionValue(eventName, buttonId);
  }
  return value;
}

// =====================================================
// VALIDATE STORED ACTION
// =====================================================

bool isValidStoredAction(const String& jsonValue) {
  DynamicJsonDocument doc(256);
  DeserializationError error = deserializeJson(doc, jsonValue);
  if (error) return false;
  if (!doc.is<JsonObject>()) return false;
  if (!doc["type"].is<const char*>() || !doc["action"].is<const char*>()) {
    return false;
  }
  String type   = doc["type"].as<String>();
  String action = doc["action"].as<String>();
  return isKnownAction(type, action);
}

// =====================================================
// GET STATUS API
// =====================================================

void handleGetStatus() {
  DynamicJsonDocument doc(512);
  doc["ok"]              = true;
  doc["device"]          = "KIRA";
  doc["firmwareVersion"] = "1.0.0";
  doc["status"]          = "ready";
  doc["wifiMode"]        = "ap+sta";
  doc["apSSID"]          = "KIRA";
  doc["apIP"]            = WiFi.softAPIP().toString();
  doc["staIP"]           = WiFi.localIP().toString();
  sendJsonDocument(doc);
}

// =====================================================
// GET BUTTON CONFIGURATION API
// =====================================================

void handleGetButtons() {
  DynamicJsonDocument doc(4096);
  doc["ok"] = true;
  JsonArray buttons = doc.createNestedArray("buttons");

  if (!prefs.begin(KIRA_PREF_NAMESPACE, true)) {
    sendJsonError(500, "Unable to open configuration storage");
    return;
  }

  for (size_t i = 0; i < BUTTON_COUNT; i++) {
    const ButtonDefinition& button = kButtonList[i];
    JsonObject buttonObj = buttons.createNestedObject();

    buttonObj["id"]           = button.id;
    buttonObj["label"]        = button.label;
    buttonObj["programmable"] = button.programmable;

    JsonArray  events = buttonObj.createNestedArray("events");
    JsonObject config = buttonObj.createNestedObject("config");

    if (button.programmable) {
      for (size_t j = 0; j < EVENT_COUNT; j++) {
        const ButtonEvent& event = kButtonEvents[j];
        if (!isEventSupported(button, event.name)) continue;
        events.add(event.name);

        String storedValue = readButtonConfig(button.id, event.name);
        if (!isValidStoredAction(storedValue)) {
          storedValue = getDefaultActionValue(event.name, button.id);
        }

        DynamicJsonDocument actionDoc(256);
        deserializeJson(actionDoc, storedValue);
        JsonObject actionObj = config.createNestedObject(event.name);
        actionObj["type"]   = actionDoc["type"].as<String>();
        actionObj["action"] = actionDoc["action"].as<String>();
      }

      JsonArray actions = buttonObj.createNestedArray("actions");
      const char* actionTypes[]  = { "media", "media", "media", "media", "media", "media", "system", "shortcut", "none" };
      const char* actionValues[] = { "play_pause", "next", "previous", "volume_up", "volume_down", "mute", "show_desktop", "custom", "none" };
      const char* actionLabels[] = { "Play / Pause", "Next track", "Previous track", "Volume up", "Volume down", "Mute", "Show desktop", "Custom shortcut", "No Action" };

      for (size_t a = 0; a < 9; a++) {
        JsonObject action = actions.createNestedObject();
        action["type"]   = actionTypes[a];
        action["action"] = actionValues[a];
        action["label"]  = actionLabels[a];
      }
    } else {
      buttonObj["actions"] = nullptr;
    }
  }

  prefs.end();
  sendJsonDocument(doc);
}

// =====================================================
// POST BUTTON CONFIGURATION API
// =====================================================

void handlePostButtons() {
  if (!server.hasArg("plain")) {
    sendJsonError(400, "Missing JSON body");
    return;
  }

  String body = server.arg("plain");
  DynamicJsonDocument doc(2048);
  DeserializationError error = deserializeJson(doc, body);

  if (error) {
    sendJsonError(400, "Invalid JSON");
    return;
  }

  if (!doc.is<JsonObject>()) {
    sendJsonError(400, "JSON body must be an object");
    return;
  }

  if (!doc["button"].is<const char*>()) {
    sendJsonError(400, "Missing or invalid button id");
    return;
  }

  String buttonId = doc["button"].as<String>();
  int buttonIndex = getButtonIndex(buttonId);

  if (buttonIndex < 0) {
    sendJsonError(400, "Unsupported button");
    return;
  }

  const ButtonDefinition& button = kButtonList[buttonIndex];
  if (!button.programmable) {
    sendJsonError(403, "This button is fixed and cannot be configured");
    return;
  }

  for (JsonPair field : doc.as<JsonObject>()) {
    String fieldName = field.key().c_str();
    if (fieldName != "button"       &&
        fieldName != "singlePress"  &&
        fieldName != "doublePress"  &&
        fieldName != "longPress") {
      sendJsonError(400, "Unknown configuration field");
      return;
    }
  }

  bool hasConfiguration = false;
  String validatedValues[EVENT_COUNT];
  bool   shouldSave[EVENT_COUNT] = { false, false, false };

  for (size_t i = 0; i < EVENT_COUNT; i++) {
    const ButtonEvent& event = kButtonEvents[i];
    if (!doc.containsKey(event.name)) continue;

    hasConfiguration = true;

    if (!isEventSupported(button, event.name)) {
      sendJsonError(400, "Unsupported event for this button");
      return;
    }

    JsonVariant eventValue = doc[event.name];
    if (!eventValue.is<JsonObject>()) {
      sendJsonError(400, "Event configuration must be an object");
      return;
    }

    JsonObject eventObj = eventValue.as<JsonObject>();
    if (!eventObj["type"].is<const char*>() || !eventObj["action"].is<const char*>()) {
      sendJsonError(400, "Missing or invalid action fields");
      return;
    }

    String type   = eventObj["type"].as<String>();
    String action = eventObj["action"].as<String>();

    if (!isKnownAction(type, action)) {
      sendJsonError(400, "Unsupported action");
      return;
    }

    DynamicJsonDocument actionDoc(256);
    actionDoc["type"]   = type;
    actionDoc["action"] = action;
    serializeJson(actionDoc, validatedValues[i]);
    shouldSave[i] = true;
  }

  if (!hasConfiguration) {
    sendJsonError(400, "No button events supplied");
    return;
  }

  if (!prefs.begin(KIRA_PREF_NAMESPACE, false)) {
    sendJsonError(500, "Unable to open configuration storage");
    return;
  }

  bool saveSuccess = true;
  for (size_t i = 0; i < EVENT_COUNT; i++) {
    if (!shouldSave[i]) continue;
    String key = getStorageKey(buttonId, kButtonEvents[i].name);
    size_t written = prefs.putString(key.c_str(), validatedValues[i]);
    if (written != validatedValues[i].length()) {
      saveSuccess = false;
      break;
    }
  }
  prefs.end();

  if (!saveSuccess) {
    sendJsonError(500, "Failed to save button configuration");
    return;
  }

  DynamicJsonDocument response(256);
  response["ok"]      = true;
  response["message"] = "Button configuration saved";
  response["button"]  = buttonId;
  sendJsonDocument(response);
  ////new////
  kiraProgrammingStopRequested = true;
}

// =====================================================
// STATIC FILE HANDLERS & INITIALIZATION
// =====================================================

void serveIndexHtml() {
  server.send_P(200, "text/html", KIRA_INDEX_HTML);
}

// ADDED: Handle unknown URLs by redirecting them to the main page (Captive Portal Magic)
void handleNotFound() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString(), true);
  server.send(302, "text/plain", "");
}

// void setupKiraWebServer() {
//   // Bring up SoftAP
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("KIRA", "kirakira");
//   delay(200);

//   Serial.print("[WEB] SoftAP IP: ");
//   Serial.println(WiFi.softAPIP());

//   prefs.begin("KIRA_CFG", false);
//   prefs.end();

//   // --- START DNS SERVER (REQUIRED FOR CAPTIVE PORTAL) ---
//   dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
//   // ------------------------------------------------------

//   // Routes
//   server.on("/",             HTTP_GET,  serveIndexHtml);
//   server.on("/api/status",   HTTP_GET,  handleGetStatus);
//   server.on("/api/buttons",  HTTP_GET,  handleGetButtons);
//   server.on("/api/buttons",  HTTP_POST, handlePostButtons);

//   // --- CAPTIVE PORTAL ROUTES ---
//   server.on("/generate_204", HTTP_GET, serveIndexHtml);           // Android
//   server.on("/hotspot-detect.html", HTTP_GET, serveIndexHtml);    // Apple (iOS/macOS)
//   server.on("/connecttest.txt", HTTP_GET, serveIndexHtml);        // Windows 10/11
//   server.on("/redirect", HTTP_GET, serveIndexHtml);               // Windows
//   // -----------------------------

//   // Use the redirect handler instead of a 404 page
//   server.onNotFound(handleNotFound);

//   server.begin();
//   Serial.println("[WEB] KIRA web server started");
//   Serial.println("[WEB] Open http://192.168.4.1");
// }

/////NEW/////
// =====================================================
// REGISTER WEB SERVER ROUTES (ONLY ONCE)
// =====================================================

void setupKiraWebServer() {

  prefs.begin("KIRA_CFG", false);
  prefs.end();

  if (kiraWebRoutesRegistered) return;

  // Normal API routes
  server.on("/",             HTTP_GET,  serveIndexHtml);
  server.on("/api/status",   HTTP_GET,  handleGetStatus);
  server.on("/api/buttons",  HTTP_GET,  handleGetButtons);
  server.on("/api/buttons", HTTP_POST, handlePostButtons);

  // Captive portal routes
  server.on("/generate_204", HTTP_GET, serveIndexHtml);
  server.on("/hotspot-detect.html", HTTP_GET, serveIndexHtml);
  server.on("/connecttest.txt", HTTP_GET, serveIndexHtml);
  server.on("/redirect", HTTP_GET, serveIndexHtml);

  server.onNotFound(handleNotFound);

  kiraWebRoutesRegistered = true;

  ///Serial.println("[WEB] Routes registered");
}


// =====================================================
// START TEMPORARY PROGRAMMING AP
// =====================================================

void startKiraProgrammingAP() {

  if (kiraAPActive) return;

  WiFi.mode(WIFI_AP);

  if (!WiFi.softAP("KIRA", "kirakira")) {
    //Serial.println("[WEB] Failed to start KIRA AP");
    return;
  }

  delay(200);

  // Serial.print("[WEB] SoftAP IP: ");
  // Serial.println(WiFi.softAPIP());

  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

  server.begin();

  kiraAPActive = true;
  kiraProgrammingStopRequested = false;
  kiraAPStartTime = millis();

  // Serial.println("[WEB] Programming AP started");
  // Serial.println("[WEB] Connect to KIRA");
  // Serial.println("[WEB] Password: kirakira");
  //Serial.println("[WEB] Open http://192.168.4.1");
}


// =====================================================
// STOP TEMPORARY PROGRAMMING AP
// =====================================================

void stopKiraProgrammingAP() {

  if (!kiraAPActive) return;

  server.stop();
  dnsServer.stop();

  WiFi.softAPdisconnect(true);

  kiraAPActive = false;
  kiraProgrammingStopRequested = false;

  //Serial.println("[WEB] Programming AP stopped");
}


// =====================================================
// WEB SERVER LOOP
// =====================================================

void handleKiraWebClient() {

  if (!kiraAPActive) return;

  dnsServer.processNextRequest();
  server.handleClient();

  // Stop after a successful configuration save
  if (kiraProgrammingStopRequested) {
    delay(300);  // Allow the HTTP response to reach the client
    stopKiraProgrammingAP();
  }

  // Five-minute programming session timeout
  else if (millis() - kiraAPStartTime >= KIRA_AP_TIMEOUT) {
    //Serial.println("[WEB] Programming session timed out");
    stopKiraProgrammingAP();
  }

  // Restore the previous operating mode's radio state
  if (!kiraAPActive && kiraProgrammingSession) {
    stopKiraProgrammingSession();
  }
}
//////NEW-END////////

// =====================================================
// WEB SERVER LOOP
// =====================================================

// void handleKiraWebClient() {
//   dnsServer.processNextRequest();  // ADDED: Keep DNS running in the background
//   server.handleClient();
// }