#pragma once

#include <Arduino.h>
#include <vector>
#include <TFT_eSPI.h>

#include "Network_manager.h"
#include "Target.h"
#include <math.h>
#include <FT6336U.h>  //touch controller



// the list of available aircraft is listed in the targets vector



class ATC
{

private:
     float centerLatitude=33.55;   //center of the displays map
     float centerLongitude=-112.056;
     int centerX=480/2.0;
     int centerY=320/2.0;
     float pxPerNM =18.0; //starting zoom level

     uint8_t touchIntPin=6;

     FT6336U& touchPanel;

    
    unsigned long sweepInterval=2000;
    unsigned long lastSweep;


    Network_manager& netmanage;     //get references to both the network manager and the screen
    TFT_eSPI& big_screen;
    TFT_eSprite      canvas;        // after big_screen

    


    std::vector<TARGET> targets;    //create an empty vector to hold all of the tagets



public:

    ATC(Network_manager&, TFT_eSPI&, FT6336U& touchpanel); //needs to use networkmanager resources
    ~ATC();

    void listTargets();
    void getTargets();   //send the vector out to be refilled with planes
    int lat2pix(float lat);
    int lon2pix(float lon);
    void begin();
    void SVGdraw(); //draw the vector based airspace boundaries
    void getTouch();    //check the capacitive touch screen








};


