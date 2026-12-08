#include "ATC.h"
#include "PlaneIcon.h"
#include <Arduino.h>
#include <Wire.h>     // direct I2C reads of the touch controller in getTouch()
#include "phx_class_B_map.h"
#include "phx_airspace_data.h"
#include "aircraft_images_structured.h"





//-----------------------------------------------------
ATC::ATC(Network_manager& net, TFT_eSPI& tft, FT6336U& touchpanel, RoundDisplay& round):netmanage(net),
     big_screen(tft), canvas(&tft), touchPanel(touchpanel), round_screen(round)   //rcv ref to netmanager fobject from main
{

    targets.reserve(100);   //make room for some planes
    lastSweep=millis(); //initialize;
}
//-----------------------------------------------------
ATC::~ATC()
{
}


//-----------------------------------------------------
void ATC::listTargets()
{
    


}



//-----------------------------------------------------

void ATC::getTargets()  //called from loop(): touch, downloads and redrawing
{
    getTouch(); //check the touch display
    receiveRoute();

    // start a download on the interval; it runs in the background
    if(fetchTask!=nullptr && fetchState==FETCH_IDLE && millis()-lastSweep>sweepInterval)
    {
        fetchState=FETCH_BUSY;
        xTaskNotifyGive(fetchTask);
    }

    // use the result once the finger is off, so planes don't move under a tap
    if(millis()-lastTouch<100)
        return;

    if(fetchState==FETCH_READY)
    {
        targets.swap(incoming);
        lastGoodFetch=lastSweep=millis();
        fetchState=FETCH_IDLE;

        drawScreen();

        for(auto& t:targets)        // fresh numbers for the round display
            if(t.hex==targetICAO)
                showTarget(t);
    }
    else if(fetchState==FETCH_FAILED)
    {
        lastSweep=millis();
        fetchState=FETCH_IDLE;

        if(!mapShown)
            drawScreen();           // no planes yet, but don't sit on the splash screen

        // ride out a missed download, but don't show old positions for long
        if(millis()-lastGoodFetch>30000 && !targets.empty())
        {
            targets.clear();
            drawScreen();
        }
    }

    cycleTargets();
}
//-----------------------------------------------------
//      Step through the planes on screen when the display is left alone
void ATC::cycleTargets()
{
    const unsigned long resumeAfter=30000;  // wait this long after the last touch
    const unsigned long showFor=12000;      // time on each plane

    if(!autoCycle)
    {
        if(millis()-lastTouch<resumeAfter)
            return;
        autoCycle=true;
        lastCycle=millis()-showFor;         // move on right away
    }

    auto onScreen=[](const TARGET& t)
        { return t.xpos>=0 && t.xpos<480 && t.ypos>=0 && t.ypos<320; };

    // stay on the current plane until its time is up, or it leaves the screen
    const TARGET* current=nullptr;
    for(const TARGET& t:targets)
        if(t.hex==targetICAO && onScreen(t))
            current=&t;
    if(current!=nullptr && millis()-lastCycle<showFor)
        return;

    int fromX=current!=nullptr ? current->xpos : centerX;
    int fromY=current!=nullptr ? current->ypos : centerY;

    // Closest plane that hasn't had a turn. If they all have, start over.
    int best=-1;
    for(int pass=0;pass<2 && best<0;pass++)
    {
        if(pass==1)
            cycleShown.clear();

        float bestDist=0;
        for(int i=0;i<(int)targets.size();i++)
        {
            const TARGET& t=targets[i];
            if(!onScreen(t) || t.hex==targetICAO)
                continue;

            bool shown=false;
            for(const String& hex:cycleShown)
                if(hex==t.hex)
                    shown=true;
            if(shown)
                continue;

            float dist=hypotf(t.xpos-fromX,t.ypos-fromY);
            if(best<0 || dist<bestDist)
            {
                best=i;
                bestDist=dist;
            }
        }
    }
    if(best<0)
        return;                             // nothing else to show

    const TARGET& t=targets[best];
    lastCycle=millis();
    cycleShown.push_back(t.hex);
    targetICAO=t.hex;
    targetICAOindex=best;
    Serial.printf("auto: %s %s\n",t.hex.c_str(),t.flight.c_str());

    showTarget(t);                          // round display
    drawScreen();                           // move the highlight
}
//-----------------------------------------------------
//      Waits for loop() to ask for a download, then does it
void ATC::fetchTaskEntry(void* self)
{
    ATC* atc=static_cast<ATC*>(self);
    for(;;)
    {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);

        atc->serveRouteRequest();       // first: someone just tapped a plane
        if(atc->fetchState==FETCH_BUSY)
        {
            bool ok=atc->netmanage.getAircraftData(atc->incoming);
            atc->fetchState=ok ? FETCH_READY : FETCH_FAILED;
        }
    }
}
//-----------------------------------------------------
//      In the download task: look up the requested callsign, if there is one
void ATC::serveRouteRequest()
{
    char call[10];
    if(xQueueReceive(routeRequests,call,0)==pdTRUE)
    {
        Route route;
        netmanage.getRoute(call,route);
        xQueueSend(routeResults,&route,portMAX_DELAY);
    }
}
//-----------------------------------------------------
//      In loop(): file a finished lookup in the cache and show it
void ATC::receiveRoute()
{
    Route route;
    if(routeResults==nullptr || xQueueReceive(routeResults,&route,0)!=pdTRUE)
        return;

    route.when=millis();
    if(routePending==route.call)
        routePending="";

    // replace this callsign's old entry, or the oldest one if the cache is full
    const size_t cacheSize=100;
    Route* slot=nullptr;
    for(Route& r:routeCache)
        if(strcmp(r.call,route.call)==0)
            slot=&r;
    if(slot==nullptr && routeCache.size()>=cacheSize)
    {
        slot=&routeCache[0];
        for(Route& r:routeCache)
            if(millis()-r.when > millis()-slot->when)
                slot=&r;
    }
    if(slot!=nullptr)
        *slot=route;
    else
        routeCache.push_back(route);

    for(auto& t:targets)
        if(t.hex==targetICAO && t.flight==route.call)
            showTarget(t);
}
//-----------------------------------------------------
Route* ATC::findRoute(const String& call)
{
    const unsigned long keep=6UL*60*60*1000;    // good for 6 hours, including "not listed"
    const unsigned long retry=60UL*1000;        // try again a minute after a network error

    Route* old=nullptr;
    for(Route& r:routeCache)
        if(call==r.call)
        {
            if(millis()-r.when < (r.status==ROUTE_ERROR ? retry : keep))
                return &r;
            old=&r;
        }

    // ask, unless we're already waiting for this one
    if(routeRequests!=nullptr && fetchTask!=nullptr &&
       (routePending!=call || millis()-routePendingSince>30000))
    {
        char request[10];
        strlcpy(request,call.c_str(),sizeof(request));
        routePending=call;
        routePendingSince=millis();
        xQueueOverwrite(routeRequests,request);     // a newer tap replaces an unserved one
        xTaskNotifyGive(fetchTask);
    }
    return old;         // out of date, but better than nothing while we wait
}
//-----------------------------------------------------
//      Redraw the map and all planes at the current pan and zoom
void ATC::drawScreen()
{
    mapShown=true;
    canvas.fillSprite(TFT_BLACK);   //clear the canvas
    SVGdraw();
    drawHome();                     // under the planes

    TARGET* selected=nullptr;
    for(auto& t:targets)
    {
        t.ypos=constrain(lat2pix(t.lat),-30000,30000);
        t.xpos=constrain(lon2pix(t.lon),-30000,30000);

        if(t.hex==targetICAO)
            selected=&t;
        else
            drawTarget(t,false);
    }
    if(selected!=nullptr)           // last, so it ends up on top
        drawTarget(*selected,true);

    canvas.pushSprite(0,0); //send it to the screen
}
//-----------------------------------------------------
//      A little house where we live. Same size at every zoom level.
void ATC::drawHome()
{
#if defined(HOME_LAT) && defined(HOME_LON)      // set in Secrets.h, which stays off GitHub
    const int x=lon2pix(HOME_LON);
    const int y=lat2pix(HOME_LAT);
    if(x<-10 || x>490 || y<-10 || y>330)
        return;                     // off the screen

    const uint16_t color=TFT_WHITE;

    // black edge first, so it stands out from the airspace lines
    canvas.fillTriangle(x,y-9,x-9,y,x+9,y,TFT_BLACK);
    canvas.fillRect(x-6,y,13,8,TFT_BLACK);

    canvas.fillTriangle(x,y-7,x-7,y,x+7,y,color);           // roof
    canvas.fillRect(x-4,y+1,9,6,color);                     // walls
    canvas.fillRect(x-1,y+3,3,4,TFT_BLACK);                 // door
#endif
}
//-----------------------------------------------------
//      One plane: icon and label
void ATC::drawTarget(TARGET& t, bool selected)
{
    if(t.xpos<-80 || t.xpos>500 || t.ypos<-30 || t.ypos>350)
        return;                     // icon and label are both off the screen

    uint16_t GA_Color=canvas.color565(119,203,37);
    uint16_t Jet_Color=canvas.color565(212,106,249);
    uint16_t targetColor=(t.category=="A1" || t.category=="A2") ? GA_Color : Jet_Color;
    uint16_t labelColor=GA_Color;

    if(selected)
    {
        targetColor=labelColor=TFT_YELLOW;
        canvas.drawCircle(t.xpos,t.ypos,12,TFT_YELLOW);
        canvas.drawCircle(t.xpos,t.ypos,13,TFT_YELLOW);
    }

    drawPlaneIcon(t,targetColor);
    if(!selected)
        canvas.drawLine(t.xpos+7,t.ypos-7,t.xpos+10,t.ypos-10,targetColor);

    int labelX=t.xpos+(selected ? 17 : 10);     // make room for the ring
    canvas.setTextFont(1);
    canvas.setTextColor(labelColor);
    canvas.setCursor(labelX,t.ypos-15);
    canvas.print(t.flight);
    canvas.setCursor(labelX,t.ypos-5);
    canvas.printf("%d %.0f",t.alt,t.gs);
    canvas.setCursor(labelX,t.ypos+5);
    canvas.print(t.type);
}
//-----------------------------------------------------
//      Icon opacity (0-9 per pixel) for a direction, in 5 degree steps.
//      Working one out is slow, so each is kept after its first use.
static const uint8_t* iconMask(PlaneIcon icon, float track)
{
    const int SIZE=2*ICON_RADIUS+1;
    static uint8_t* masks[3][72]={};

    int step=(int)lroundf(track/5)%72;
    uint8_t*& mask=masks[icon][step];
    if(mask==nullptr)
    {
        mask=(uint8_t*)ps_malloc(SIZE*SIZE);
        if(mask==nullptr)
            return nullptr;
        float sinT=sinf(radians(step*5));
        float cosT=cosf(radians(step*5));
        for(int dy=-ICON_RADIUS;dy<=ICON_RADIUS;dy++)
            for(int dx=-ICON_RADIUS;dx<=ICON_RADIUS;dx++)
                mask[(dy+ICON_RADIUS)*SIZE+dx+ICON_RADIUS]=iconCoverage(icon,dx,dy,sinT,cosT);
    }
    return mask;
}
//-----------------------------------------------------
//      Draw a small aircraft pointing the way it is flying
void ATC::drawPlaneIcon(const TARGET& t, uint16_t color)
{
    // completely off the screen
    if(t.xpos<-ICON_RADIUS || t.xpos>=480+ICON_RADIUS || t.ypos<-ICON_RADIUS || t.ypos>=320+ICON_RADIUS)
        return;

    if(t.track<0)       // direction unknown: plain circle
    {
        canvas.drawCircle(t.xpos,t.ypos,4,color);
        return;
    }

    PlaneIcon icon=ICON_JET;
    if(t.category=="A7")
        icon=ICON_HELI;
    else if(t.category=="A1" || t.category=="A2")
        icon=ICON_LIGHT;

    const uint8_t* mask=iconMask(icon,t.track);
    if(mask==nullptr)
        return;

    for(int dy=-ICON_RADIUS;dy<=ICON_RADIUS;dy++)
        for(int dx=-ICON_RADIUS;dx<=ICON_RADIUS;dx++)
        {
            int cover=*mask++;
            int x=t.xpos+dx;
            int y=t.ypos+dy;
            if(x<0 || x>=480 || y<0 || y>=320)
                continue;

            if(cover==9)
                canvas.drawPixel(x,y,color);
            else if(cover>0)        // edge pixel: blend with the map underneath
                canvas.drawPixel(x,y,canvas.alphaBlend(cover*255/9,color,canvas.readPixel(x,y)));
        }
}
//-----------------------------------------------------
int ATC::lat2pix(float lat)
{
    float dy=(lat- centerLatitude);
    int YPOS=centerY - dy * 60 * pxPerNM;

    return(YPOS);

}
//-----------------------------------------------------
int ATC::lon2pix(float lon)
{   //600 pixels/degree of long

    float dx=(lon- centerLongitude);
    // called thousands of times per redraw: only work out the cosine when the map moves
    if(cosLatitudeFor!=centerLatitude)
    {
        cosLatitude=cosf(centerLatitude*(float)DEG_TO_RAD);
        cosLatitudeFor=centerLatitude;
    }
    int XPOS= centerX + dx * 60.0f * cosLatitude * pxPerNM;

    return (XPOS);




}
//-----------------------------------------------------
//      set up the canvas
void ATC::begin()
{
    canvas.setColorDepth(16);
    canvas.setSwapBytes(true);
    canvas.setTextWrap(false);
    if (canvas.createSprite(480, 320) == nullptr)
        Serial.println("Canvas allocation failed");

    routeRequests=xQueueCreate(1,10);       // one callsign, same size as Route::call
    routeResults=xQueueCreate(2,sizeof(Route));
    if (routeRequests==nullptr || routeResults==nullptr)
    {
        Serial.println("Route queues failed to start");
        return;
    }

    // Priority 0, the same as the idle task, so they share the core. Any higher and
    // a stalled download starves the idle task, and the watchdog restarts the board.
    if (xTaskCreatePinnedToCore(fetchTaskEntry,"fetch",12288,this,0,&fetchTask,0) != pdPASS)
        Serial.println("Download task failed to start");
}
//-----------------------------------------------------
//      Draw the airspace from the airspace data
void ATC::SVGdraw()
{
uint16_t spacecol;

int index=0;
//  Draw the airspace outlines (delta and bravo)
for(const AirspacePoly& airspace:AIRSPACE)
{
    for(int points=airspace.start;points<airspace.start+airspace.count-1;points++)
    {
        //IRSPACE_PTS[points].lat

        int x1=lon2pix(AIRSPACE_PTS[points].lon);
        int y1=lat2pix(AIRSPACE_PTS[points].lat);
        int x2=lon2pix(AIRSPACE_PTS[points+1].lon);
        int y2=lat2pix(AIRSPACE_PTS[points+1].lat);

        if(max(x1,x2)<0 || min(x1,x2)>=480 || max(y1,y2)<0 || min(y1,y2)>=320)
            continue;       // off the screen

        spacecol=(airspace.kind==1)?canvas.color565(56,226,243):TFT_BLUE;

        canvas.drawLine(x1,y1,x2,y2,spacecol);

    }

}
// Draw the runways
for(const Runway& rw:RUNWAYS)
    canvas.drawLine(lon2pix(rw.lon1),lat2pix(rw.lat1),lon2pix(rw.lon2),lat2pix(rw.lat2),TFT_WHITE);

drawAirportLabels();

}
//----------------------------------------------------------
//      Airport names. Each sits on the edge of its airport's Class D airspace,
//      breaking the line like on a chart. If no part of that edge is on screen
//      (or there is no Class D, like PHX) the name goes beside the runways.
void ATC::drawAirportLabels()
{
    // Where on the Class D edge each name prefers to be: compass degrees from
    // the airport, chosen to face away from its neighbors
    struct Spot { const char* apt; int16_t deg; };
    static const Spot spots[]={ {"SDL",45}, {"DVT",0}, {"GEU",25}, {"LUF",315},
                                {"GYR",200}, {"FFZ",90}, {"CHD",200}, {"IWA",120} };

    const uint16_t labelColor=canvas.color565(185,205,235);     // softer than the white runways

    // Bigger lettering as you zoom in
    int textH;
    if(pxPerNM<12)      { canvas.setTextFont(2);                   textH=12; }
    else if(pxPerNM<50) { canvas.setFreeFont(&FreeSansBold9pt7b);  textH=13; }
    else                { canvas.setFreeFont(&FreeSansBold12pt7b); textH=17; }
    canvas.setTextDatum(MC_DATUM);      // position text by its center

    const int halfH=textH/2;

    // names already placed, so they don't land on each other
    struct Box { int x, y, halfW; };
    Box placed[AIRPORT_COUNT];
    int placedCount=0;

    for(const Airport& ap:AIRPORTS)
    {
        const int halfW=canvas.textWidth(ap.id)/2;
        const int cx=lon2pix(ap.lon);
        const int cy=lat2pix(ap.lat);
        int x=0, y=0;
        bool found=false;

        // ---- first choice: on the Class D edge ----
        const AirspacePoly* classD=nullptr;
        for(const AirspacePoly& a:AIRSPACE)
            if(a.kind==1 && strcmp(a.id,ap.id)==0)
                classD=&a;

        int prefer=0;
        for(const Spot& s:spots)
            if(strcmp(s.apt,ap.id)==0)
                prefer=s.deg;

        // Try the preferred spot, then slide around the edge in 15 degree steps,
        // alternating sides, until the name fits on screen and is clear of the others
        for(int step=0; classD!=nullptr && step<24 && !found; step++)
        {
            int turn=((step+1)/2)*15*((step%2)?1:-1);
            float dx=sinf(radians(prefer+turn));
            float dy=-cosf(radians(prefer+turn));

            // how far it is from the airport to the edge in that direction
            float reach=0;
            for(int p=classD->start;p<classD->start+classD->count-1;p++)
            {
                float ax=lon2pix(AIRSPACE_PTS[p].lon)-cx;
                float ay=lat2pix(AIRSPACE_PTS[p].lat)-cy;
                float ex=lon2pix(AIRSPACE_PTS[p+1].lon)-cx-ax;
                float ey=lat2pix(AIRSPACE_PTS[p+1].lat)-cy-ay;
                float det=dx*ey-dy*ex;
                if(fabsf(det)<0.001f)
                    continue;                           // parallel to this piece
                float dist=(ax*ey-ay*ex)/det;           // along our direction
                float along=(ax*dy-ay*dx)/det;          // 0-1 = within this piece
                if(along>=0 && along<=1 && dist>reach)
                    reach=dist;
            }
            if(reach<=0)
                continue;

            x=cx+lroundf(dx*reach);
            y=cy+lroundf(dy*reach);

            found=x>=halfW+3 && x<=476-halfW && y>=halfH+3 && y<=316-halfH;
            for(int i=0;i<placedCount && found;i++)
                if(abs(x-placed[i].x)<halfW+placed[i].halfW+4 && abs(y-placed[i].y)<textH+4)
                    found=false;
        }

        // ---- otherwise: below the runways, or above if there's no room ----
        if(!found)
        {
            int left=cx, right=cx, top=cy, bottom=cy;   // box around all its runways
            for(const Runway& rw:RUNWAYS)
            {
                if(strcmp(rw.apt,ap.id)!=0)
                    continue;
                int x1=lon2pix(rw.lon1), x2=lon2pix(rw.lon2);
                int y1=lat2pix(rw.lat1), y2=lat2pix(rw.lat2);
                left  =min(left,  min(x1,x2));
                right =max(right, max(x1,x2));
                top   =min(top,   min(y1,y2));
                bottom=max(bottom,max(y1,y2));
            }
            if(right<0 || left>=480 || bottom<0 || top>=320)
                continue;                               // airport is off the screen

            int gap=constrain((int)(pxPerNM*0.3f),6,16);
            x=(left+right)/2;
            y=bottom+gap+halfH;
            if(y>316-halfH)
                y=top-gap-halfH;
            x=constrain(x,halfW+3,476-halfW);
            y=constrain(y,halfH+3,316-halfH);
        }

        placed[placedCount++]={x,y,halfW};

        // clear a gap in the airspace line, then write the name in it
        canvas.fillRect(x-halfW-3,y-halfH-2,2*halfW+6,textH+4,TFT_BLACK);
        canvas.setTextColor(labelColor);
        canvas.drawString(ap.id,x,y);
    }

    canvas.setTextFont(1);              // back to the small font for the aircraft
}
//----------------------------------------------------------
//      Gather a plane's details for the round display
void ATC::showTarget(const TARGET& t)
{
    RoundInfo info={};

    info.image=t.airimage_data->image;
    strlcpy(info.hex,t.hex.c_str(),sizeof(info.hex));
    strlcpy(info.call,t.flight.c_str(),sizeof(info.call));
    strlcpy(info.reg,t.reg.c_str(),sizeof(info.reg));
    strlcpy(info.type,t.type.c_str(),sizeof(info.type));
    strlcpy(info.squawk,t.squawk.c_str(),sizeof(info.squawk));

    // where it's going, if it has an airline-style callsign
    String cities="";
    if(hasRouteCallsign(t.flight.c_str()))
    {
        Route* r=findRoute(t.flight);
        info.route=r==nullptr ? ROUND_ROUTE_WAIT : ROUND_ROUTE_UNKNOWN;
        if(r!=nullptr && r->status==ROUTE_FOUND)
        {
            r->leg=chooseLeg(*r,t.lat,t.lon,t.alt,t.hasRate ? t.rate : 0,t.track);
            if(r->leg>=0)
            {
                const RouteAirport& from=r->stops[r->leg];
                const RouteAirport& to=r->stops[r->leg+1];
                float flown=distanceNM(from.lat,from.lon,t.lat,t.lon);
                float left=distanceNM(t.lat,t.lon,to.lat,to.lon);

                info.route=ROUND_ROUTE_OK;
                strlcpy(info.from,from.code,sizeof(info.from));
                strlcpy(info.to,to.code,sizeof(info.to));
                info.progress=flown/max(flown+left,1.0f);
                if(from.city[0] && to.city[0])
                    cities=String(from.city)+" to "+to.city+" - ";
            }
        }
    }

    // scrolling line: cities, model, year, owner (whichever are known)
    String detail=cities;
    detail+=t.descr.length() ? t.descr : String(t.airimage_data->name);
    if(t.year.length())
        detail+=" - built "+t.year;
    if(t.owner.length())
        detail+=" - "+t.owner;
    strlcpy(info.detail,detail.c_str(),sizeof(info.detail));

    info.alt=t.alt;
    info.gs=t.gs;
    info.rate=t.rate;
    info.hasRate=t.hasRate;
    info.track=t.track;
    info.dst=t.dst;
    info.dir=t.dir;

    // 7500 hijack, 7600 radio failure, 7700 emergency
    info.emergency=t.squawk=="7500" || t.squawk=="7600" || t.squawk=="7700" || t.emergency!="none";

    round_screen.show(info);
}
//----------------------------------------------------------
//      Which plane is at this spot? Returns its index, or -1 for none.
//      next: step to the following plane when several are bunched together.
int ATC::pickTarget(int x, int y, bool next)
{
    const float maxReach=40;        // how far off a tap can be, in pixels
    const float bunched=15;         // planes this similar in distance count as a bunch

    // Distance from the tap to the icon or the label, whichever is better.
    // The label has a small handicap so it can't steal taps from another plane's icon.
    auto score=[&](const TARGET& t)
    {
        if(t.xpos<0 || t.xpos>=480 || t.ypos<0 || t.ypos>=320)
            return 9999.0f;         // can't see it, can't tap it

        float icon=hypotf(x-t.xpos,y-t.ypos);

        int chars=max(8,(int)t.flight.length());
        float dx=x-constrain(x,t.xpos+10,t.xpos+10+6*chars);
        float dy=y-constrain(y,t.ypos-15,t.ypos+13);
        float label=hypotf(dx,dy)+10;

        return min(icon,label);
    };

    int best=-1, current=-1;
    float bestScore=maxReach, currentScore=0;
    for(int i=0;i<(int)targets.size();i++)
    {
        float s=score(targets[i]);
        if(s<bestScore)
        {
            best=i;
            bestScore=s;
        }
        if(targets[i].hex==targetICAO)
        {
            current=i;
            currentScore=s;
        }
    }

    if(!next || best<0 || current<0 || currentScore>bestScore+bunched)
        return best;

    // next one out from the current plane; back to the closest after the last
    int following=-1;
    float followingScore=min(bestScore+bunched,maxReach);
    for(int i=0;i<(int)targets.size();i++)
    {
        float s=score(targets[i]);
        bool after=s>currentScore || (s==currentScore && i>current);
        if(after && s<followingScore)
        {
            following=i;
            followingScore=s;
        }
    }
    return following>=0 ? following : best;
}
//----------------------------------------------------------
//      A tap has finished: select the plane under it
void ATC::handleTap()
{
    tapDone=true;
    if(millis()-lastTwoFinger<300)
        return;                     // the tail end of a pinch

    int x=tapSumX/tapSamples;
    int y=tapSumY/tapSamples;

    // tapping the same spot again steps through planes that are close together
    bool again=millis()-lastTapTime<4000 && abs(x-lastTapX)<20 && abs(y-lastTapY)<20;
    lastTapX=x;
    lastTapY=y;
    lastTapTime=millis();

    // small cross where the tap registered; the next redraw erases it
    auto markTap=[&]()
    {
        big_screen.drawFastHLine(x-6,y,13,TFT_WHITE);
        big_screen.drawFastVLine(x,y-6,13,TFT_WHITE);
    };

    int i=pickTarget(x,y,again);
    if(i<0)
    {
        markTap();
        Serial.printf("tap %d,%d: no plane\n",x,y);
        return;
    }

    const TARGET& t=targets[i];
    Serial.printf("tap %d,%d: %s at %d,%d\n",x,y,t.hex.c_str(),t.xpos,t.ypos);

    targetICAO=t.hex;
    targetICAOindex=i;
    showTarget(t);                  // round display
    drawScreen();                   // highlight it right away
    markTap();
}
//----------------------------------------------------------
void ATC::getTouch()
{
    isTouching = (digitalRead(touchIntPin) == LOW);   // INT is LOW exactly while a finger is down
    if(isTouching) 
    {
        lastTouch = millis();
        liftedAt = 0;
        autoCycle = false;          // someone is using it: see cycleTargets()
    }

    if(isTouching) //checks to see if touch is happening
    {
      // Read the touch registers ourselves instead of touchPanel.scan():
      //  - scan() indexes tp[] with the chip's 4-bit finger ID (0-15) into a
      //    2-slot array, and ID 15 ("invalid") during finger changes corrupts memory -> reboot
      //  - the library waits 10 ms per byte; this reads 0x02-0x0C in ONE transaction,
      //    so all values come from the same moment
      //  Layout from 0x02: [0] count (low nibble), then per finger 6 bytes:
      //    XH (x bits 11-8), XL, YH (ID in bits 7-4, y bits 11-8), YL, weight, misc
      uint8_t buf[11];
      Wire.beginTransmission(0x38);           // FT6336U I2C address
      Wire.write(0x02);                       // start at the touch-count register
      if (Wire.endTransmission(false) != 0)
          return;
      if (Wire.requestFrom((uint8_t)0x38, (uint8_t)11) != 11)
          return;
      for (int i = 0; i < 11; i++)
          buf[i] = Wire.read();

      FT6336U_TouchPointType points;
      points.touch_count = buf[0] & 0x0F;
      points.tp[0].status = release;
      points.tp[1].status = release;
      if (points.touch_count > 2)
          return;                             // garbage reading

      for (int s = 0; s < points.touch_count; s++)
      {
          const uint8_t* f = &buf[1 + s * 6];
          uint8_t id = f[2] >> 4;
          if (id > 1)
              continue;                       // invalid finger ID: skip, never index with it
          points.tp[id].status = touch;
          points.tp[id].x = ((f[0] & 0x0F) << 8) | f[1];
          points.tp[id].y = ((f[2] & 0x0F) << 8) | f[3];
      }

      // use only what scan() returned (no second read of the chip), and reject
      // empty slots or out-of-range values like 0xFFF. Raw panel range: x 0-319, y 0-479
      auto valid = [](const TouchPointType& p)
          { return p.status != release && p.x < 320 && p.y < 480; };




      if (points.touch_count == 1) {

        // a 2-finger gesture often drops to 1 finger for a few readings
        // (fingers close together, light contact); ignore those brief dropouts
        if (millis() - lastTwoFinger < 100)
            return;

        // the single finger can be in tp[0] or tp[1]
        const TouchPointType& p = valid(points.tp[0]) ? points.tp[0] : points.tp[1];
        if (!valid(p))
            return;

        //intentionally switching X and Y to counter rotation
        //flip X with 479-
        int x1= 479- p.y;
        int y1= p.x;


        // Collect readings for a tap. It counts when the finger lifts, or after
        // 150 ms if held. That leaves time for a second finger to land, so
        // starting a pinch doesn't select a plane.
        if(!tapDone)
        {
            if(tapSamples==0)
            {
                tapStart=millis();
                tapFirstX=x1;
                tapFirstY=y1;
            }
            tapSumX+=x1;
            tapSumY+=y1;
            tapSamples++;

            if(abs(x1-tapFirstX)>25 || abs(y1-tapFirstY)>25)
                tapDone=true;       // a drag, not a tap
            else if(millis()-tapStart>150)
                handleTap();
        }

        validTouchCheck=false;  // clear 2 finger flag
        validMidpointSet=false; // a new second finger starts a new gesture

      }

      if (points.touch_count == 2) {

        lastTwoFinger = millis();   // a 2-finger gesture is in progress
        tapDone = true;             // so it can't also be a tap

        //intentionally switching X and Y to counter TFT setup rotation
        //flip X with 479-
        if (!valid(points.tp[0]) || !valid(points.tp[1]))
            return;

        // tp[0]/tp[1] follow the same finger from scan to scan
        int rawx=479- points.tp[0].y;
        int rawy=points.tp[0].x;
        int rawx2=479- points.tp[1].y;
        int rawy2=points.tp[1].x;

        // a jump too big for the time since the last scan is treated as a glitch
        int limit = 60 + min(millis()-lastPinchRead, 1000UL);
        lastPinchRead = millis();
        bool jumped = validTouchCheck &&
            ((abs(lastX1-rawx)>limit) || (abs(lastY1-rawy)>limit) || (abs(lastX2-rawx2)>limit) || (abs(lastY2-rawy2)>limit));

        // always remember this reading, even if rejected, so a fast but real
        // move is accepted on the next scan instead of locking up
        lastX1=rawx;
        lastY1=rawy;
        lastX2=rawx2;
        lastY2=rawy2;
        validTouchCheck=true;

        if (jumped)
            return;

        int x1= rawx;
        int y1= rawy;
        int x2= rawx2;
        int y2= rawy2;

        if(!validMidpointSet)
        {
            midpoint1x=(x1+x2)/2;
            midpoint1y=(y1+y2)/2;

            int32_t a=(x2-x1);
            int32_t b=(y2-y1);

            Dist1=sqrtf(a*a + b*b); //f -float

            validMidpointSet=true;
        }
        else
        {
            int newX=(x1+x2)/2;
            int newY=(y1+y2)/2;
            Dist2=hypotf(x2-x1,y2-y1);

            // The spot on the map that was between the fingers...
            float nmPerDegLon=60*cosf(centerLatitude*(float)DEG_TO_RAD);
            float spotLon=centerLongitude+(midpoint1x-centerX)/(nmPerDegLon*pxPerNM);
            float spotLat=centerLatitude -(midpoint1y-centerY)/(60*pxPerNM);

            // (fingers very close together give wild ratios)
            if(Dist1>20 && Dist2>20)
                pxPerNM=constrain(pxPerNM*Dist2/Dist1,3.0f,300.0f);

            // ...stays between them, which pans and zooms in one go
            centerLongitude=spotLon-(newX-centerX)/(nmPerDegLon*pxPerNM);
            centerLatitude =spotLat+(newY-centerY)/(60*pxPerNM);

            midpoint1x=newX;        //save for the next frame
            midpoint1y=newY;
            Dist1=Dist2;

            drawScreen();           // planes move along with the map

            // drawing takes a while: don't let that look like the fingers lifted
            lastTouch=lastTwoFinger=millis();
        }
      }
    }
    else if(liftedAt==0)
        liftedAt=max(millis(),1UL);     // might only be a brief dropout
    else if(millis()-liftedAt>40)       // really lifted
        {
            if(tapSamples>0 && !tapDone)
                handleTap();            // quick tap
            tapSamples=0;
            tapSumX=tapSumY=0;
            tapDone=false;

            validTouchCheck=false;
            validMidpointSet=false;
        }



}