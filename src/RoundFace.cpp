#include "RoundFace.h"

// defined in gc_fonts.cpp
extern const GFXfont* gcMono9;
extern const GFXfont* gcBold9;
extern const GFXfont* gcBold12;

static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8)<<8) | ((g & 0xFC)<<3) | (b>>3);
}

static const uint16_t BLACK =0x0000;
static const uint16_t WHITE =0xFFFF;
static const uint16_t GREY  =rgb(150,160,170);
static const uint16_t DIM   =rgb(70,80,90);
static const uint16_t GREEN =rgb(60,230,90);
static const uint16_t CYAN  =rgb(60,220,255);
static const uint16_t YELLOW=rgb(255,220,40);
static const uint16_t ORANGE=rgb(255,150,40);
static const uint16_t RED   =rgb(255,50,40);

static const int16_t CX=120, CY=120;    // center of the display
static const int16_t BASELINE=14;       // text baseline within the strip

//-----------------------------------------------------
//  Compass angle (0 = up, clockwise) and radius to a screen position
static int16_t polarX(float deg, float r) { return lroundf(CX + r*sinf(deg*DEG_TO_RAD)); }
static int16_t polarY(float deg, float r) { return lroundf(CY - r*cosf(deg*DEG_TO_RAD)); }

//-----------------------------------------------------
//  Print text centered on x. y is the baseline for a font, the top for the small built-in one
static void centered(GFXcanvas16& c, const char* s, int16_t x, int16_t y, const GFXfont* font, uint16_t color)
{
    int16_t bx,by;
    uint16_t bw,bh;
    c.setFont(font);
    c.setTextColor(color);
    c.getTextBounds(s,0,y,&bx,&by,&bw,&bh);
    c.setCursor(x-bx-(int16_t)bw/2,y);
    c.print(s);
}
//-----------------------------------------------------
static void compassRing(GFXcanvas16& c, uint16_t color)
{
    c.drawCircle(CX,CY,118,color);
    for(int a=0;a<360;a+=10)
    {
        int r=(a%30==0)?109:114;
        c.drawLine(polarX(a,r),polarY(a,r),polarX(a,118),polarY(a,118),color);
    }

    static const char* names[]={"N","E","S","W"};
    for(int i=0;i<4;i++)
        centered(c,names[i],polarX(i*90,102),polarY(i*90,102)-3,nullptr,i==0?RED:WHITE);
}
//-----------------------------------------------------
int16_t stripTextWidth(GFXcanvas16& strip, const char* text)
{
    int16_t bx,by;
    uint16_t bw,bh;
    strip.setFont(gcMono9);
    strip.setTextWrap(false);
    strip.getTextBounds(text,0,BASELINE,&bx,&by,&bw,&bh);
    return bx+bw;
}
//-----------------------------------------------------
void drawStrip(GFXcanvas16& strip, const char* text, int16_t textW, int16_t offset)
{
    bool scrolling=textW>STRIP_W;

    strip.fillScreen(BLACK);
    strip.setFont(gcMono9);
    strip.setTextWrap(false);
    strip.setTextColor(WHITE);
    strip.setCursor(scrolling ? -offset : (STRIP_W-textW)/2, BASELINE);
    strip.print(text);
    if(scrolling)                       // second copy follows the first around
    {
        strip.setCursor(textW+SCROLL_GAP-offset,BASELINE);
        strip.print(text);
    }
}
//-----------------------------------------------------
void drawFace(GFXcanvas16& c, const RoundInfo& p, bool blink, bool lost)
{
    char s[32];

    c.fillScreen(BLACK);
    c.setTextWrap(false);
    c.setTextSize(1);

    uint16_t ring=DIM;
    if(!lost)
        ring=p.emergency ? (blink?RED:DIM) : GREEN;
    compassRing(c,ring);

    // Yellow dot: which way to look. Cyan arrow: which way it is flying.
    if(p.dst>=0)
        c.fillCircle(polarX(p.dir,112),polarY(p.dir,112),5,YELLOW);
    if(p.track>=0)
        c.fillTriangle(polarX(p.track,119),polarY(p.track,119),
                       polarX(p.track-5,101),polarY(p.track-5,101),
                       polarX(p.track+5,101),polarY(p.track+5,101),CYAN);

    if(p.image)
        c.drawRGBBitmap(40,64,p.image,160,70);

    // Who it is
    const char* title=p.call[0] ? p.call : (p.reg[0] ? p.reg : p.hex);
    bool route=p.route==ROUND_ROUTE_OK;
    centered(c,title,CX,route?45:48,gcBold12,YELLOW);
    if(p.reg[0] && strcmp(p.reg,title)!=0)
        snprintf(s,sizeof(s),"%s  %s",p.reg,p.type);
    else
        strlcpy(s,p.type,sizeof(s));
    centered(c,s,CX,route?66:54,nullptr,GREY);      // pictures are empty along the top

    // Where it's going: FROM ---plane--- TO, the plane showing how far along it is
    if(route)
    {
        const int16_t x1=97, x2=143, y=56;
        centered(c,p.from,71,62,gcBold9,WHITE);
        centered(c,p.to,169,62,gcBold9,WHITE);

        int16_t x=x1+lroundf(constrain(p.progress,0.0f,1.0f)*(x2-x1));
        c.drawFastHLine(x1,y,x2-x1+1,DIM);
        c.drawFastHLine(x1,y,x-x1+1,CYAN);
        c.fillTriangle(x+5,y,x-4,y-5,x-4,y+5,CYAN);
    }
    else if(p.route==ROUND_ROUTE_WAIT)
        centered(c,"finding route...",CX,65,nullptr,GREY);
    else if(p.route==ROUND_ROUTE_UNKNOWN)
        centered(c,"route unknown",CX,65,nullptr,GREY);

    // Altitude: orange down low, green in the middle, cyan up high
    int alt=lroundf(p.alt/25)*25;
    if(abs(alt)>=1000)
        snprintf(s,sizeof(s),"%d,%03d",alt/1000,abs(alt)%1000);
    else
        snprintf(s,sizeof(s),"%d",alt);
    centered(c,s,74,174,gcBold9,alt<5000?ORANGE:(alt<18000?GREEN:CYAN));
    centered(c,"ALT FT",74,178,nullptr,GREY);

    // Ground speed
    snprintf(s,sizeof(s),"%d",(int)lroundf(p.gs));
    centered(c,s,166,174,gcBold9,WHITE);
    centered(c,"KNOTS",166,178,nullptr,GREY);

    // Climbing, descending or level
    if(p.hasRate)
    {
        int rate=lroundf(p.rate/10)*10;
        if(rate>150)
            c.fillTriangle(123,161,116,173,130,173,GREEN);
        else if(rate<-150)
            c.fillTriangle(123,173,116,161,130,161,ORANGE);
        else
            c.fillRect(116,166,15,3,GREY);
        snprintf(s,sizeof(s),"%+d",rate);
        centered(c,s,123,178,nullptr,GREY);
    }

    // Where it is
    if(p.dst>=0)
    {
        static const char* points[]={"N","NNE","NE","ENE","E","ESE","SE","SSE",
                                     "S","SSW","SW","WSW","W","WNW","NW","NNW"};
        snprintf(s,sizeof(s),"%.1f NM %s",p.dst,points[(int)lroundf(p.dir/22.5f)&15]);
        centered(c,s,CX,191,nullptr,YELLOW);
    }

    // Status line
    if(lost)
        centered(c,"NO SIGNAL",CX,204,nullptr,RED);
    else if(p.emergency)
    {
        snprintf(s,sizeof(s),"EMERG %s",p.squawk);
        centered(c,s,CX,204,nullptr,blink?RED:WHITE);
    }
    else if(p.squawk[0])
    {
        snprintf(s,sizeof(s),"SQK %s",p.squawk);
        centered(c,s,CX,204,nullptr,GREY);
    }
}
//-----------------------------------------------------
void drawIdle(GFXcanvas16& c, float sweepDeg)
{
    c.fillScreen(BLACK);
    c.setTextWrap(false);
    c.setTextSize(1);

    // Sweep with a fading tail, oldest part first
    for(int i=45;i>=0;i--)
    {
        uint8_t g=i==0 ? 255 : 130-i*130/46;
        float a=sweepDeg-i;
        c.fillTriangle(CX,CY,polarX(a,96),polarY(a,96),polarX(a-1.5f,96),polarY(a-1.5f,96),rgb(0,g,g/4));
    }

    for(int r=32;r<=96;r+=32)
        c.drawCircle(CX,CY,r,rgb(0,90,30));
    c.drawFastHLine(CX-96,CY,193,rgb(0,90,30));
    c.drawFastVLine(CX,CY-96,193,rgb(0,90,30));

    // Make-believe blips that light up as the sweep passes, then fade
    static const int16_t blips[][2]={{40,70},{115,45},{205,80},{290,55},{335,85}};
    for(auto& b:blips)
    {
        float age=fmodf(sweepDeg-b[0]+720,360);
        uint8_t g=255-(int)(age*225/360);
        c.fillCircle(polarX(b[0],b[1]),polarY(b[0],b[1]),3,rgb(g/3,g,g/3));
    }

    compassRing(c,GREEN);
    c.fillRect(CX-44,152,88,14,BLACK);
    centered(c,"TAP AN AIRCRAFT",CX,155,nullptr,WHITE);
}
