#pragma once

// Runs the round GC9A01 display: animates the numbers, scrolls the text, and
// shows a radar sweep until a plane is picked. The layout is in RoundFace.cpp.
//
// Drawing happens in its own FreeRTOS task, so it keeps moving while loop() is
// waiting on the network. After begin(), ONLY that task may draw on the round
// display; everyone else calls show().
//
// Don't include TFT_eSPI.h here (see the font note in gc_fonts.cpp).

#include <Arduino.h>
#include <atomic>
#include <Adafruit_GC9A01A.h>
#include "RoundFace.h"

class RoundDisplay
{
private:

    Adafruit_GC9A01A& gc;
    QueueHandle_t queue=nullptr;    // holds only the newest plane data

    std::atomic<bool> sleepWanted{false};
    std::atomic<bool> asleep{false};

    static void taskEntry(void* self);
    void run();

public:

    RoundDisplay(Adafruit_GC9A01A& display);

    void begin();                   // call after gc.begin() and any setup drawing
    void show(const RoundInfo& info);
    void sleep();                   // turn the display off for good (until a restart)
};
