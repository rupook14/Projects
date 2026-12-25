//header file with pin definitions and shared functions

#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

//joystick
const int JS_X_PIN=36;
const int JS_Y_PIN=39;
const int JS_SW_PIN=32;

//RGB LED
const int LED_PIN_R=14;
const int LED_PIN_B=26;
const int LED_PIN_G=27;

//pot and touch sensor
const int POT_PIN=33;
const int TOUCH_PIN=35;
//const int BTN1_PIN=5;

//display
extern TFT_eSPI tft;

//called in setup
void SetupHardware();
void HandlePowerButton();

//js 
void ReadJSAxis(int &x, int &y);
bool ReadJSButton();

//RGB LED (0-255)
void SetColour(uint8_t red, uint8_t blue, uint8_t green);

//pot
int ReadPot();
void AccelRead();
//void TestDRV();
void TestFSR();
int ReadFSR();
bool ReadFSRTap();

//cheesefinder
void SetupCheesefinder();
void HandleCheesefinder();
void Vibrate(uint8_t effect);
void NewGame();

//dashboard
void SetupDashboard();
void HandleDashboard();

void SetRGBBrightness(int percent);
int GetRGBBrightness();
uint8_t GetDisplayRotation();
uint8_t DashboardRotation(uint8_t automaticRotation);
