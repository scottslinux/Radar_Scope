#pragma once
#include <TFT_eSPI.h>
#include "RoundDisplay.h"

// On/off with the touch button on A3. Off is deep sleep: both displays and WiFi
// are shut down, and touching the button starts the program from the beginning.
// The red LED on A4 is lit while it's on.
// The USB port also disappears while it's off, so turn it on before uploading.

void powerBegin();                                      // call before tft.init()
void powerCheck(TFT_eSPI& tft, RoundDisplay& round);    // call from loop()
void powerOff(TFT_eSPI& tft, RoundDisplay& round);
