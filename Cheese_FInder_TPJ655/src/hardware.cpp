//this file contains the direct hardware IO functions

#include <Wire.h>
#include "LIS3DHTR.h"
#include <Adafruit_DRV2605.h>
#include "sharedfunctions.h"
#include <driver/rtc_io.h>
#include <esp_sleep.h>

//global variables
TFT_eSPI tft=TFT_eSPI();

static Adafruit_DRV2605 drv;
static LIS3DHTR<TwoWire> lis;
static bool accelOK=false;
static bool drvOK=false;
static const int fsrThreshold=30;

// Power button pin and debounce state.
static constexpr gpio_num_t POWER_BUTTON_PIN = GPIO_NUM_4;
static constexpr unsigned long POWER_DEBOUNCE_MS = 30;

static int lastPowerReading;
static int stablePowerReading = LOW;
static unsigned long powerReadingChangedAt;
static bool powerButtonReady = false;

//prototypes
static void SetupDisplay();
static void SetupJoystick();
static void SetupLEDs();
static void SetupAccelAndMotor();
void ReadJSAxis(int &x, int &y);
bool ReadJSButton();
void SetColour(uint8_t red, uint8_t blue, uint8_t green);
int ReadPot();
void TestFSR();
void AccelRead(); 
void TestDRV();
void SetupHardware(); 

/*function definitions*/

//initialize display and set rotation
static void SetupDisplay(){
    tft.init();
    tft.setRotation(1);
}

//set the JS pin mode
static void SetupJoystick(){
    pinMode(JS_SW_PIN, INPUT_PULLUP);

}

//sets up the LEDs and starts off (edit this to start off, not on)
static void SetupLEDs(){

    ledcSetup(0,5000,8);
    ledcAttachPin(LED_PIN_R,0);
    ledcSetup(1,5000,8);
    ledcAttachPin(LED_PIN_B,1);
    ledcSetup(2,5000,8);
    ledcAttachPin(LED_PIN_G, 2);
    SetColour(0, 0, 0);
}

//set up the i2c devices (accelerometer and motor)
static void SetupAccelAndMotor(){
    Wire.begin(21,22);
    Wire.setClock(100000);
    Wire.setTimeOut(1000);
    Wire.beginTransmission(0x19);

    //some checks
    
    //if accel doesnt start
    if (Wire.endTransmission() != 0) {

        Serial.println("Accelerometer not found (expect 0x19)");

    } else {
        lis.begin(Wire, 0x19);
        delay(100);
        lis.setOutputDataRate(LIS3DHTR_DATARATE_50HZ);
        lis.setFullScaleRange(LIS3DHTR_RANGE_2G);
        accelOK = true;
        Serial.println("Accelerometer ready");
  }
  
  //if driver doesnt tstart
  if (!drv.begin()) {
    Serial.println("DRV2605 not found (expect 0x5A)");
  } else {

    drvOK = true;
    drv.useERM();
    drv.selectLibrary(2);
    drv.setMode(DRV2605_MODE_INTTRIG);
    Serial.println("Motor driver ready");
  }

}

//read the joystick x and y values
void ReadJSAxis(int &x, int &y){

    x=analogRead(JS_X_PIN);
    y=analogRead(JS_Y_PIN);

}

//read and return a bool value indicating whether or not the button has been pressed
bool ReadJSButton(){

    return digitalRead(JS_SW_PIN);

}

// Preserve the selected color when the dashboard changes brightness.
static int rgbBrightness = 100;
static uint8_t currentRed, currentBlue, currentGreen;

// The existing game and dashboard calls use red, blue, green order.
void SetColour(uint8_t red, uint8_t blue, uint8_t green) {
  ledcWrite(0, 255 - red);    // Channel 0 lights red.
  ledcWrite(1, 255 - green);  // Channel 1 lights green on this build.
  ledcWrite(2, 255 - blue);   // Channel 2 lights blue on this build.
}

void SetRGBBrightness(int percent) {
  rgbBrightness = percent;
  SetColour(currentRed, currentBlue, currentGreen);
}

int GetRGBBrightness() {
  return rgbBrightness;
}

//read the value of the potentiometer
int ReadPot(){
    return analogRead(POT_PIN);
}

//read/test the value of the FSR
void TestFSR() {
  static unsigned long lastPrint = 0;
  static bool pressed = false;

  if (millis() - lastPrint < 200) return;
  lastPrint = millis();

  int value = analogRead(TOUCH_PIN);

  if (value >= 650) pressed = true;   // Finger presses the pad.
  if (value <= 400) pressed = false;  // Finger lifts off.

  Serial.printf("FSR: %d  %s\n", value, pressed ? "TOUCHED" : "RELEASED");
}

int ReadFSR(){

  return analogRead(TOUCH_PIN);
  
}

// PAUSE/PLAY FSR
bool ReadFSRTap() {
  static bool waitingForRelease = false;
  static bool timing = false;
  static unsigned long startedAt = 0;

  const int value = ReadFSR();
  const unsigned long now = millis();

  // A press must stay high for 30 ms.
  // A release must stay low for 150 ms before another tap counts.
  const bool thresholdReached = waitingForRelease ? value <= 400 : value >= 650;
  const unsigned long requiredTime = waitingForRelease ? 150 : 30;

  if (!thresholdReached) {
    timing = false;
    return false;
  }

  if (!timing) {
    timing = true;
    startedAt = now;
  }

  if (now - startedAt < requiredTime) return false;

  timing = false;
  waitingForRelease = !waitingForRelease;
  return waitingForRelease;  // True once per press.
}



static uint8_t automaticRotation = 1;

uint8_t GetDisplayRotation() {
  static uint8_t rotation = 1;
  if (!accelOK) return rotation;

  const float z = lis.getAccelerationZ();

  if (z <= -0.60f) {
    rotation = 3;  // Joystick on the right.
  } else if (z >= 0.60f) {
    rotation = 1;  // Joystick on the left.
  }

  return rotation;  // Keep the last orientation while turning.
}

void AccelRead() {
  if (!accelOK) return;

  static unsigned long lastPrint = 0;
  unsigned long now = millis();
  if (now - lastPrint < 500) return;
  lastPrint = now;

  float x = lis.getAccelerationX();
  float y = lis.getAccelerationY();
  float z = lis.getAccelerationZ();

}

// void TestDRV() {
//   if (!drvOK) return;
//   static unsigned long last = 0;
//   static bool alt = false;
//   if (millis() - last < 2500) return;
  
//   last = millis();

//   drv.setWaveform(0, alt ? 14 : 1);   // buzz / click
//   drv.setWaveform(1, 0);              // end
//   drv.go();
//   alt = !alt;
// }

void Vibrate(uint8_t effect){

  if (!drvOK) return;

  drv.setWaveform(0, effect);
  drv.setWaveform(1, 0);
  drv.go();

}

// Power button sleep/wake
static void SetupPowerButton() {
  // Restore GPIO4 as a regular input after waking.
  rtc_gpio_deinit(POWER_BUTTON_PIN);
  pinMode(POWER_BUTTON_PIN, INPUT_PULLUP);
  lastPowerReading = digitalRead(POWER_BUTTON_PIN);
  powerReadingChangedAt = millis();
}

void HandlePowerButton() {
  const unsigned long now = millis();
  const int reading = digitalRead(POWER_BUTTON_PIN);

  if (reading != lastPowerReading) {
    lastPowerReading = reading;
    powerReadingChangedAt = now;
  }

  // Wait for the button reading to settle.
  if (reading == stablePowerReading ||
      now - powerReadingChangedAt < POWER_DEBOUNCE_MS) {
    return;
  }

  stablePowerReading = reading;
  if (stablePowerReading == LOW) return;

  // Ignore the first release after startup or wake.
  if (!powerButtonReady) {
    powerButtonReady = true;
    return;
  }

  // Sleep on release and wake on the next press.
  if (esp_sleep_enable_ext0_wakeup(POWER_BUTTON_PIN, LOW) != ESP_OK) {
    Serial.println("Power button wake setup failed");
    return;
  }

  rtc_gpio_pullup_en(POWER_BUTTON_PIN);
  rtc_gpio_pulldown_dis(POWER_BUTTON_PIN);

  tft.fillScreen(TFT_BLACK);
  SetColour(0, 0, 0);
  esp_deep_sleep_start();
}

void SetupHardware() {
  SetupAccelAndMotor();
  SetupLEDs();
  SetupJoystick();
  SetupDisplay();
  SetupPowerButton();
}

