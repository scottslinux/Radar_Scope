#pragma once

// What the round display looks like. Everything here draws into an off-screen
// canvas; RoundDisplay decides when to draw and sends the result to the screen.
//
// Don't include TFT_eSPI.h here (see the font note in gc_fonts.cpp).

#include <Arduino.h>
#include <Adafruit_GFX.h>

enum RoundRoute { ROUND_ROUTE_NONE, ROUND_ROUTE_WAIT, ROUND_ROUTE_UNKNOWN, ROUND_ROUTE_OK };

// Everything the round display needs to know about the selected plane
struct RoundInfo
{
    const uint16_t* image;      // 160x70 RGB565 picture in flash
    char  hex[8];               // ICAO address: tells us when the selection changes
    char  call[10];             // callsign
    char  reg[10];              // registration
    char  type[8];              // ICAO type, e.g. SR22
    char  detail[240];          // scrolling line: cities, model, year, owner
    char  squawk[6];
    float alt;                  // feet
    float gs;                   // knots
    float rate;                 // feet per minute
    bool  hasRate;
    float track;                // degrees, -1 = unknown
    float dst;                  // NM from the search center, -1 = unknown
    float dir;                  // bearing from the search center, degrees
    bool  emergency;

    uint8_t route;              // RoundRoute: NONE for private flights
    char  from[5], to[5];       // airport codes
    float progress;             // 0 = at the origin, 1 = at the destination
};

// The scrolling text strip
static const int16_t STRIP_W=180, STRIP_H=20;
static const int16_t STRIP_X=(240-STRIP_W)/2, STRIP_Y=136;
static const int16_t SCROLL_GAP=40;     // blank pixels between the end and the repeat

int16_t stripTextWidth(GFXcanvas16& strip, const char* text);
void drawStrip(GFXcanvas16& strip, const char* text, int16_t textW, int16_t offset);

// blink flips a few times a second; lost = no update for a while
void drawFace(GFXcanvas16& c, const RoundInfo& p, bool blink, bool lost);

// Radar sweep shown until the first plane is picked
void drawIdle(GFXcanvas16& c, float sweepDeg);
