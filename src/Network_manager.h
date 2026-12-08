#pragma once

#include <Arduino.h>
#include "Secrets.h"
#include "Target.h"
#include "Route.h"


class Network_manager
{
private:
    



public:

    Network_manager(/* args */);
    ~Network_manager();
    void connectWifi();
    bool getAircraftData(std::vector<TARGET>& targetList);
    void getRoute(const char* call, Route& route);  //look up the airports for a callsign

    
};

