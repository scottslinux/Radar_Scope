#include "Power.h"

#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <esp_wifi.h>

static const gpio_num_t BUTTON=(gpio_num_t)A3;      // HIGH while touched
static const gpio_num_t BACKLIGHT=(gpio_num_t)TFT_BL;
static const unsigned long HOLD_MS=100;             // ignore anything shorter

static bool released=false;         // the touch that turned us on doesn't count
static unsigned long touchedAt=0;   // 0 = not touched

//-----------------------------------------------------
void powerBegin()
{
    // take the pins back from sleep mode
    rtc_gpio_deinit(BUTTON);
    gpio_hold_dis(BACKLIGHT);
    pinMode(BUTTON,INPUT_PULLDOWN);
}
//-----------------------------------------------------
void powerCheck(TFT_eSPI& tft, RoundDisplay& round)
{
    if(digitalRead(BUTTON)==LOW)
    {
        released=true;
        touchedAt=0;
        return;
    }
    if(!released)
        return;
    if(touchedAt==0)
        touchedAt=millis();
    else if(millis()-touchedAt>=HOLD_MS)
        powerOff(tft,round);
}
//-----------------------------------------------------
void powerOff(TFT_eSPI& tft, RoundDisplay& round)
{
    Serial.println("Power off");

    analogWrite(BACKLIGHT,0);
    tft.fillScreen(TFT_BLACK);
    tft.writecommand(0x28);         // display off
    tft.writecommand(0x10);         // sleep
    round.sleep();
    esp_wifi_stop();

    // keep the backlight off while asleep
    ledcDetach(BACKLIGHT);
    pinMode(BACKLIGHT,OUTPUT);
    digitalWrite(BACKLIGHT,LOW);
    gpio_hold_en(BACKLIGHT);

    // wait for the finger to lift, or it would turn straight back on
    unsigned long low=millis();
    while(millis()-low<200)
    {
        if(digitalRead(BUTTON)==HIGH)
            low=millis();
        delay(10);
    }

    rtc_gpio_pullup_dis(BUTTON);
    rtc_gpio_pulldown_en(BUTTON);
    esp_sleep_enable_ext0_wakeup(BUTTON,1);
    esp_deep_sleep_start();         // never returns
}
