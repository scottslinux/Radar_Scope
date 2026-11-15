#pragma once

#include <Arduino.h>
#include <vector>
#include <TFT_eSPI.h>

#include "Network_manager.h"
#include "Target.h"
#include <math.h>


// the list of available aircraft is listed in the targets vector



class ATC
{

private:
    const float centerLatitude=33.55;   //center of the displays map
    const float centerLongitude=-112.056;
    const int centerX=480/2.0;
    const int centerY=320/2.0;

    
    int16_t sweepInterval=2000;
    int16_t lastSweep;


    Network_manager& netmanage;     //get references to both the network manager and the screen
    TFT_eSPI& big_screen;
    TFT_eSprite      canvas;        // after big_screen

    


    std::vector<TARGET> targets;    //create an empty vector to hold all of the tagets



public:

    ATC(Network_manager&, TFT_eSPI& ); //needs to use networkmanager resources
    ~ATC();

    void listTargets();
    void getTargets();   //send the vector out to be refilled with planes
    int lat2pix(float lat);
    int lon2pix(float lon);
    void begin();








};


