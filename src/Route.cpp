#include "Route.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

static const float RAD=0.01745329252f;

//-----------------------------------------------------
bool hasRouteCallsign(const char* call)
{
    size_t n=strlen(call);
    if(n<4 || n>8)
        return false;
    for(size_t i=0;i<n;i++)
        if(!isalnum((unsigned char)call[i]))
            return false;
    return isalpha((unsigned char)call[0]) && isalpha((unsigned char)call[1]) &&
           isalpha((unsigned char)call[2]) && isdigit((unsigned char)call[3]);
}
//-----------------------------------------------------
float distanceNM(float lat1, float lon1, float lat2, float lon2)
{
    float a=sinf((lat2-lat1)*RAD/2);
    float b=sinf((lon2-lon1)*RAD/2);
    float h=a*a + cosf(lat1*RAD)*cosf(lat2*RAD)*b*b;
    return 2*3440.1f*asinf(sqrtf(fminf(h,1)));
}
//-----------------------------------------------------
static float bearing(float lat1, float lon1, float lat2, float lon2)
{
    float d=(lon2-lon1)*RAD;
    float y=sinf(d)*cosf(lat2*RAD);
    float x=cosf(lat1*RAD)*sinf(lat2*RAD) - sinf(lat1*RAD)*cosf(lat2*RAD)*cosf(d);
    return atan2f(y,x)/RAD;
}
//-----------------------------------------------------
int chooseLeg(const Route& r, float lat, float lon, float alt, float rate, float track)
{
    const float NEAR_NM=60;         // this close counts as arriving or departing

    int   best=-1;
    float bestScore=0;

    for(int i=0;i+1<r.count;i++)
    {
        const RouteAirport& from=r.stops[i];
        const RouteAirport& to=r.stops[i+1];

        float leg  =distanceNM(from.lat,from.lon,to.lat,to.lon);
        float flown=distanceNM(from.lat,from.lon,lat,lon);
        float left =distanceNM(lat,lon,to.lat,to.lon);
        float closest=fminf(flown,left);

        if(leg<10)
            continue;
        if(flown+left-leg > 50+leg*0.1f)        // nowhere near the line between them
            continue;
        if(alt<12000 && closest>NEAR_NM)        // low, but neither airport is close
            continue;
        if(alt>25000 && closest<30)             // cruising right over one of its airports
            continue;

        // angle between where it's pointing and where it should be going, 0-180
        float off=0;
        if(track>=0)
            off=fabsf(remainderf(track-bearing(lat,lon,to.lat,to.lon),360));
        if(closest>NEAR_NM && off>100)          // en route but flying the other way
            continue;

        // Climbing out near the destination, or descending near the origin:
        // this is some other flight using the same number
        if(left<NEAR_NM && flown>NEAR_NM && rate>500)
            continue;
        if(flown<NEAR_NM && left>NEAR_NM && rate<-500)
            continue;

        // Of the legs that are possible, the lowest score fits best
        float score=off/90;
        if(left<NEAR_NM)                        // arriving: should be descending
            score+=rate<-200 ? -2 : (rate>200 ? 2 : 0);
        if(flown<NEAR_NM)                       // departing: should be climbing
            score+=rate>200 ? -2 : (rate<-200 ? 2 : 0);
        if(i==r.leg)                            // don't flip back and forth
            score-=1;

        if(best<0 || score<bestScore)
        {
            best=i;
            bestScore=score;
        }
    }
    return best;
}
