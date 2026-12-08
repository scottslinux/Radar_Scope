#pragma once
#include <TFT_eSPI.h>

void showSplash(TFT_eSPI& tft);                         // draw it and fade the backlight up
void splashStatus(TFT_eSPI& tft, const char* text);     // small line at the bottom
