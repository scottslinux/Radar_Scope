#pragma once

#include <Arduino.h>
#include "aircraft_images_structured.h"


// This is the structure that holds a Radar Target

struct TARGET
{
    String hex;
    String flight;
    String squawk;
    String type;
    String descr;
    String reg;
    String category;
    float  lat, lon, track, gs;
    int    alt;
    int16_t xpos,ypos;

    // extra details for the round display
    String owner;
    String year;
    String emergency;       // "none" or the kind of emergency
    float  rate;            // climb/descent, feet per minute
    bool   hasRate;
    float  dst, dir;        // NM and bearing from the search center, dst -1 = unknown
    
    const AircraftImage* airimage_data;
};