#pragma once

#include <Arduino.h>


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
};