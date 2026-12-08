#include "SplashArt.h"

#include <math.h>
#include "PHX_TAC_480x350.h"
#include "splash_title.h"

static const int CHART_TOP=15;          // the chart is 350 tall, the screen 320: trim both ends
static const int TITLE_X=(480-SPLASH_TITLE_W)/2;
static const int TITLE_Y=86;

//-----------------------------------------------------
//  Title opacity at a screen position, 0-15
static int titleAt(int x, int y)
{
    x-=TITLE_X;
    y-=TITLE_Y;
    if(x<0 || x>=SPLASH_TITLE_W || y<0 || y>=SPLASH_TITLE_H)
        return 0;
    uint8_t two=splashTitle[(y*SPLASH_TITLE_W+x)/2];
    return (x & 1) ? (two & 0x0F) : (two>>4);
}
//-----------------------------------------------------
static int mix(int from, int to, float amount)
{
    return from+(int)((to-from)*amount);
}
//-----------------------------------------------------
void splashRow(int y, uint16_t* out)
{
    const uint16_t* chart=&PHX_TAC_480x350[(y+CHART_TOP)*480];

    // How dark: strongest across the title, easing off above and below,
    // then dark again at the bottom for the status line
    float d=(y-154)/78.0f;
    float dark=0.28f+0.56f*expf(-d*d*d*d);
    if(y>270)
        dark=fmaxf(dark,0.28f+0.5f*fminf((y-270)/20.0f,1));

    bool lower=y-TITLE_Y>=SPLASH_TITLE_SPLIT;

    for(int x=0;x<480;x++)
    {
        uint16_t p=chart[x];
        int r=(p>>11)<<3;
        int g=((p>>5) & 63)<<2;
        int b=(p & 31)<<3;

        // toward night-sky navy
        r=mix(r,6,dark);
        g=mix(g,16,dark);
        b=mix(b,40,dark);

        // soft shadow down and to the right, then the lettering
        float shadow=titleAt(x-3,y-3)/15.0f*0.7f;
        r=mix(r,0,shadow);
        g=mix(g,0,shadow);
        b=mix(b,0,shadow);

        float ink=titleAt(x,y)/15.0f;
        r=mix(r,lower ?  90 : 255,ink);
        g=mix(g,lower ? 215 : 255,ink);
        b=mix(b,255,ink);

        out[x]=((r & 0xF8)<<8) | ((g & 0xFC)<<3) | (b>>3);
    }
}
