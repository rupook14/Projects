//this file contains all the code for the IOT dashboard
//corresponding HTML files are located in the data folder

#include "sharedfunctions.h"
#include "GameAudio.h"
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);

extern const char index_html_start[] asm("_binary_data_index_html_start");

static bool rotationLocked = false;
static uint8_t manualRotation = 0;
static uint8_t sensorRotationAtFlip = 1;

uint8_t DashboardRotation(uint8_t automaticRotation) {
  // A manual flip in auto mode lasts until the sensor detects a turn.
  if (!rotationLocked && automaticRotation != sensorRotationAtFlip) {
    manualRotation = 0;
  }
  return manualRotation == 0 ? automaticRotation : manualRotation;
}

static void SendDashboardState() {
  char state[96];
  snprintf(state, sizeof(state),
           "{\"volume\":%d,\"brightness\":%d,\"locked\":%s}",
           GetDashboardVolume(), GetRGBBrightness(), rotationLocked ? "true" : "false");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", state);
}

static void HandleRotation() {
  const String mode = server.arg("mode");
  if (mode == "flip") {
    const uint8_t current = manualRotation == 0 ? tft.getRotation() : manualRotation;
    manualRotation = current == 3 ? 1 : 3;
    sensorRotationAtFlip = GetDisplayRotation();
  } else if (mode == "lock") {
    if (!rotationLocked && manualRotation == 0) manualRotation = tft.getRotation();
    rotationLocked = true;
  } else if (mode == "auto") {
    rotationLocked = false;
    manualRotation = 0;
  } else {
    server.send(400, "text/plain", "Invalid rotation mode");
    return;
  }
  SendDashboardState();
}

static void HandleLevel(void (*setLevel)(int)) {
  const String value = server.arg("value");
  if (value.length() == 0 || value.length() > 3) {
    server.send(400, "text/plain", "Expected a level from 0 to 100");
    return;
  }
  for (unsigned int i = 0; i < value.length(); ++i) {
    if (value[i] < '0' || value[i] > '9') {
      server.send(400, "text/plain", "Expected a level from 0 to 100");
      return;
    }
  }
  const int percent = value.toInt();
  if (percent > 100) {
    server.send(400, "text/plain", "Expected a level from 0 to 100");
    return;
  }
  setLevel(percent);
  SendDashboardState();
}

static void HandleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", index_html_start);
}

void HandleRefreshScreen(){

  NewGame();
  server.send(200, "text/plain", "/");


}

void SetupDashboard(){

  WiFi.softAP("ESP32-DASH", "t3stpw55");
  Serial.println(WiFi.softAPIP());
  server.on("/", HandleRoot);
  server.on("/state", HTTP_GET, SendDashboardState);
  server.on("/rotation", HTTP_POST, HandleRotation);
  server.on("/volume", HTTP_POST, []() { HandleLevel(SetDashboardVolume); });
  server.on("/brightness", HTTP_POST, []() { HandleLevel(SetRGBBrightness); });
  server.on("/refreshscreen", HandleRefreshScreen);
  server.begin();


}

void HandleDashboard(){

  server.handleClient();

}