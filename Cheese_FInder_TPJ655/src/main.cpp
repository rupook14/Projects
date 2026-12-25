//the main setup and loop functions

#include <Arduino.h>
#include "sharedfunctions.h"
#include "GameAudio.h"

void setup() {
  Serial.begin(115200);
  
  if (!setupGameAudio()) {
  Serial.println("Game audio setup failed");
}

  SetupHardware();
  SetupDashboard();
  SetupCheesefinder();

}

void loop() {

  AccelRead();
  // //TestDRV();
   TestFSR();  // Enable when calibrating the pressure sensor.
  HandleCheesefinder();
  HandleDashboard();
  HandlePowerButton();  // Check for a press and release.
}
