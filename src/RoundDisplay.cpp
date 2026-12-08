#include "RoundDisplay.h"

static const uint32_t SCROLL_STEP_MS=20;    // 1 pixel per step: smaller = faster
static const uint32_t SCROLL_PAUSE_MS=1500; // hold at the start so it can be read
static const uint32_t FRAME_MS=60;          // full redraw rate while something is moving
static const uint32_t BLINK_MS=400;         // emergency flash
static const uint32_t LOST_MS=20000;        // no update for this long = NO SIGNAL

//-----------------------------------------------------
RoundDisplay::RoundDisplay(Adafruit_GC9A01A& display):gc(display)
{
}
//-----------------------------------------------------
void RoundDisplay::begin()
{
    queue=xQueueCreate(1,sizeof(RoundInfo));
    if(queue==nullptr ||
       xTaskCreatePinnedToCore(taskEntry,"roundDisplay",8192,this,1,nullptr,0)!=pdPASS)
        Serial.println("Round display task failed to start");
}
//-----------------------------------------------------
//  Called from loop(). Returns immediately; the task does the drawing.
void RoundDisplay::show(const RoundInfo& info)
{
    if(queue!=nullptr)
        xQueueOverwrite(queue,&info);
}
//-----------------------------------------------------
//  The task does the work, since only it may use the display
void RoundDisplay::sleep()
{
    sleepWanted=true;
    unsigned long start=millis();
    while(!asleep && millis()-start<500)
        delay(5);
}
//-----------------------------------------------------
void RoundDisplay::taskEntry(void* self)
{
    static_cast<RoundDisplay*>(self)->run();
}
//-----------------------------------------------------
//  Move value part of the way to target. Returns true while still moving.
static bool glide(float& value, float target, float closeEnough)
{
    if(fabsf(target-value)<=closeEnough)
    {
        bool moved=value!=target;
        value=target;
        return moved;
    }
    value+=(target-value)*0.2f;
    return true;
}
//-----------------------------------------------------
//  The same for a compass angle, going the short way around. -1 = unknown.
static bool glideAngle(float& value, float target)
{
    if(value<0 || target<0)
    {
        bool changed=value!=target;
        value=target;
        return changed;
    }
    float diff=fmodf(target-value+540,360)-180;
    if(fabsf(diff)<=0.5f)
    {
        bool moved=value!=target;
        value=target;
        return moved;
    }
    value=fmodf(value+diff*0.2f+360,360);
    return true;
}
//-----------------------------------------------------
void RoundDisplay::run()
{
    // Draw off-screen, then copy to the display in one go: no flicker, no leftovers
    GFXcanvas16 face(240,240);
    GFXcanvas16 strip(STRIP_W,STRIP_H);
    if(face.getBuffer()==nullptr || strip.getBuffer()==nullptr)
    {
        Serial.println("Round display canvas allocation failed");
        vTaskSuspend(nullptr);
    }

    RoundInfo latest={};            // newest data
    RoundInfo shown={};             // what is on screen, gliding toward latest

    bool     selected=false;        // false until the first plane is picked
    bool     redraw=false;
    bool     lastBlink=false, lastLost=false;
    uint32_t lastUpdate=0, lastFrame=0, scrollStart=0;
    int16_t  textW=0, lastOffset=-1;

    for(;;)
    {
        if(sleepWanted)
        {
            gc.fillScreen(0x0000);
            gc.sendCommand(0x28);       // display off
            gc.sendCommand(0x10);       // sleep
            asleep=true;
            vTaskSuspend(nullptr);
        }

        // Short sleep between steps, cut short when new data arrives
        if(xQueueReceive(queue,&latest,pdMS_TO_TICKS(10))==pdTRUE)
        {
            lastUpdate=millis();
            bool newPlane=!selected || strcmp(latest.hex,shown.hex)!=0;
            bool newText=newPlane || strcmp(latest.detail,shown.detail)!=0;

            // Text changes at once. Numbers keep their old value and glide,
            // or wind up from zero for a new plane.
            RoundInfo old=shown;
            shown=latest;
            shown.alt  =newPlane ? 0 : old.alt;
            shown.gs   =newPlane ? 0 : old.gs;
            shown.track=(newPlane && latest.track>=0) ? 0 : old.track;

            if(newText)
            {
                textW=stripTextWidth(strip,shown.detail);
                scrollStart=millis();
                lastOffset=-1;
            }
            selected=true;
            redraw=true;
        }

        uint32_t now=millis();

        if(!selected)
        {
            if(now-lastFrame>=FRAME_MS)
            {
                lastFrame=now;
                drawIdle(face,(now%4000)*360.0f/4000);      // one turn every 4 s
                gc.drawRGBBitmap(0,0,face.getBuffer(),240,240);
            }
            continue;
        }

        // Scroll position comes from the clock, so a slow frame doesn't slow the text
        int16_t offset=0;
        if(textW>STRIP_W)
        {
            uint32_t length=textW+SCROLL_GAP;
            uint32_t t=(now-scrollStart)%(SCROLL_PAUSE_MS+length*SCROLL_STEP_MS);
            if(t>SCROLL_PAUSE_MS)
                offset=(t-SCROLL_PAUSE_MS)/SCROLL_STEP_MS;
        }
        bool stripMoved=offset!=lastOffset;
        if(stripMoved)
        {
            drawStrip(strip,shown.detail,textW,offset);
            lastOffset=offset;
        }

        bool lost=now-lastUpdate>LOST_MS;
        bool blink=shown.emergency && !lost && (now/BLINK_MS)%2;
        if(lost!=lastLost || blink!=lastBlink)
            redraw=true;

        if(now-lastFrame>=FRAME_MS)
        {
            if(glide(shown.alt,latest.alt,12))       redraw=true;
            if(glide(shown.gs,latest.gs,0.5f))       redraw=true;
            if(glideAngle(shown.track,latest.track)) redraw=true;

            if(redraw)
            {
                lastFrame=now;
                redraw=false;
                lastLost=lost;
                lastBlink=blink;
                drawFace(face,shown,blink,lost);
                face.drawRGBBitmap(STRIP_X,STRIP_Y,strip.getBuffer(),STRIP_W,STRIP_H);
                gc.drawRGBBitmap(0,0,face.getBuffer(),240,240);
                continue;
            }
        }

        if(stripMoved)                  // only the text moved: send just the strip
            gc.drawRGBBitmap(STRIP_X,STRIP_Y,strip.getBuffer(),STRIP_W,STRIP_H);
    }
}
