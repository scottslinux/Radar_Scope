#pragma once

#include <Arduino.h>
#include "Secrets.h"
#include "Target.h"


class Network_manager
{
private:
    



public:

    Network_manager(/* args */);
    ~Network_manager();
    void connectWifi();
    void getAircraftData(std::vector<TARGET>& targetList);

    
};

