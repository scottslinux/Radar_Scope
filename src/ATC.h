#pragma once

#include <Arduino.h>
#include <vector>
#include <atomic>
#include <TFT_eSPI.h>

#include "Network_manager.h"
#include "Target.h"
#include "Route.h"
#include <math.h>
#include <FT6336U.h>  //touch controller
#include "RoundDisplay.h"




// the list of available aircraft is listed in the targets vector



class ATC
{

private:
     float centerLatitude=33.55;   //center of the displays map
     float centerLongitude=-112.056;
     int centerX=480/2.0;
     int centerY=320/2.0;
     float pxPerNM =18.0; //starting zoom level

     int lastX1,lastY1, lastX2, lastY2;
     bool validTouchCheck=false;

     uint8_t touchIntPin=6;

     FT6336U& touchPanel;

    
    unsigned long sweepInterval=3000;
    unsigned long lastSweep;

    bool isTouching=false;
    unsigned long lastTouch=0;      // millis() of the most recent touch, for the post-touch hold-off
    unsigned long liftedAt=0;       // when the finger was first seen to be off, 0 = it's down
    unsigned long lastPinchRead=0;  // millis() of the previous 2-finger position
    float cosLatitude=0, cosLatitudeFor=1000;   // saved cos(centerLatitude), see lon2pix()
    unsigned long lastTwoFinger=0;  // millis() of the most recent 2-finger reading, to ride out 1-finger dropouts

    int16_t midpoint1x,midpoint1y,midpointx2,midpointy2;
    float Dist1,Dist2;  //zoom ratio
    bool validMidpointSet=false;

    String targetICAO="";
    int targetICAOindex=999;


    Network_manager& netmanage;     //get references to both the network manager and the screen
    TFT_eSPI& big_screen;
    TFT_eSprite      canvas;        // after big_screen
    RoundDisplay&    round_screen; //the round display

    


    std::vector<TARGET> targets;    //create an empty vector to hold all of the tagets

    // Downloads run in their own task so the touch screen never has to wait.
    // fetchState says who may use "incoming": the task while FETCH_BUSY, loop() otherwise.
    enum FetchState { FETCH_IDLE, FETCH_BUSY, FETCH_READY, FETCH_FAILED };
    std::atomic<int>    fetchState{FETCH_IDLE};
    std::vector<TARGET> incoming;
    TaskHandle_t        fetchTask=nullptr;
    unsigned long       lastGoodFetch=0;
    bool                mapShown=false;     // false while the splash screen is up
    static void fetchTaskEntry(void* self);

    // Routes are looked up by the same task, one request at a time, so two secure
    // connections never compete for memory. Only loop() touches the cache.
    std::vector<Route> routeCache;
    QueueHandle_t routeRequests=nullptr;    // callsign wanted: loop() -> task
    QueueHandle_t routeResults=nullptr;     // finished lookup: task -> loop()
    String        routePending="";          // callsign being looked up
    unsigned long routePendingSince=0;
    void   serveRouteRequest();             // runs in the task
    void   receiveRoute();                  // runs in loop()
    Route* findRoute(const String& call);   // from the cache, or asks for it and returns nullptr

    // Tap tracking: one finger, from touch to release
    int  tapSamples=0;              // readings so far in this touch
    long tapSumX=0, tapSumY=0;      // for the average position
    int  tapFirstX=0, tapFirstY=0;
    unsigned long tapStart=0;
    bool tapDone=false;             // already handled, or it turned into a drag or pinch

    int  lastTapX=-1000, lastTapY=-1000;    // for stepping through planes that are close together
    unsigned long lastTapTime=0;

    // Auto cycling: steps through the planes on screen when nobody is touching it
    bool autoCycle=true;                // on from startup; a touch turns it off for a while
    unsigned long lastCycle=0;          // when it last moved to another plane
    std::vector<String> cycleShown;     // planes already shown this time around
    void cycleTargets();

    int  pickTarget(int x, int y, bool next);   //index of the plane at a screen position, or -1
    void handleTap();
    void drawTarget(TARGET& t, bool selected);
    void drawScreen();              //map and planes, using the data we already have



public:

    ATC(Network_manager&, TFT_eSPI&, FT6336U& touchpanel, RoundDisplay& round ); //needs to use networkmanager resources
    ~ATC();

    void listTargets();
    void getTargets();   //check touch, and refill the vector with planes on the interval
    int lat2pix(float lat);
    int lon2pix(float lon);
    void begin();
    void SVGdraw(); //draw the vector based airspace boundaries
    void drawPlaneIcon(const TARGET& t, uint16_t color);    //aircraft symbol pointing along its track
    void drawHome();            //little house at HOME_LAT, HOME_LON (Secrets.h)
    void drawAirportLabels();   //airport names, on the edge of their Class D
    void getTouch();    //check the capacitive touch screen
    void showTarget(const TARGET& t);   //send a plane's details to the round display








};


