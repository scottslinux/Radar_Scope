#include "Splash.h"
#include "SplashArt.h"

//-----------------------------------------------------
static void drawRows(TFT_eSPI& tft, int from, int to)
{
    static uint16_t row[480];
    for(int y=from;y<to;y++)
    {
        splashRow(y,row);
        tft.pushImage(0,y,480,1,row);       // needs setSwapBytes(true)
    }
}
//-----------------------------------------------------
void showSplash(TFT_eSPI& tft)
{
    analogWrite(TFT_BL,0);                  // draw in the dark
    drawRows(tft,0,320);
    for(int level=0;level<=255;level+=5)    // about 3/4 second
    {
        analogWrite(TFT_BL,level);
        delay(15);
    }
}
//-----------------------------------------------------
void splashStatus(TFT_eSPI& tft, const char* text)
{
    drawRows(tft,288,320);                  // erase the old text
    tft.setFreeFont(&FreeSans9pt7b);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(tft.color565(200,215,235));
    tft.drawString(text,240,302);
    tft.setTextFont(1);
}
