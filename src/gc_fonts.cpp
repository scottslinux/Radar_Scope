// Fonts for the round GC9A01 display (Adafruit_GFX).
//
// Never include TFT_eSPI.h in this file. TFT_eSPI and Adafruit_GFX both define
// GFXglyph behind the same include guard (_GFXFONT_H_) but with different layouts
// (12 vs 8 bytes per glyph). Whichever header is included first wins, so fonts
// built where TFT_eSPI.h is included render as garbage/nothing on the GC9A01.
// Keeping this file Adafruit-only guarantees the Adafruit layout.
//
// To add a font: include it from Adafruit GFX Library/Fonts and add a pointer,
// then declare it with extern where you use it.

#include <Adafruit_GFX.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

const GFXfont* gcMono9 = &FreeMono9pt7b;
const GFXfont* gcBold9 = &FreeSansBold9pt7b;
const GFXfont* gcBold12 = &FreeSansBold12pt7b;

