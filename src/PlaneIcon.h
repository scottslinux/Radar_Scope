#pragma once

// Shapes of the little aircraft icons on the big display, seen from above.
// ATC::drawPlaneIcon() turns them to the aircraft's track and draws them.

#include <math.h>
#include <stdint.h>

enum PlaneIcon { ICON_JET, ICON_LIGHT, ICON_HELI };

static const int ICON_RADIUS=9;     // everything fits inside this many pixels

// Is a point inside the shape? Pixels from the center: right = toward the
// right wingtip, fwd = toward the nose. Both sides match, so only |right| matters.
inline bool insideIcon(PlaneIcon icon, float right, float fwd)
{
    float u=fabsf(right);

    switch(icon)
    {
        case ICON_LIGHT:            // straight wings, short nose
            return (u<=1.4f && fwd>=-6.5f && fwd<=6.0f)         // fuselage
                || (u<=8.0f && fwd>=0.6f  && fwd<=3.4f)         // wing
                || (u<=3.4f && fwd>=-7.0f && fwd<=-5.0f);       // tail

        case ICON_HELI:             // cabin, tail boom and crossed rotor blades
            return (right*right+fwd*fwd<=3.2f*3.2f)
                || (u<=0.8f && fwd>=-8.5f && fwd<=0)
                || (u<=2.2f && fwd>=-8.5f && fwd<=-7.0f)
                || (fabsf(u-fabsf(fwd))<=0.9f && u<=5.5f);

        default:                    // jet: swept wings and tail
            return (u<=1.5f && fwd>=-7.5f && fwd<=8.5f-u*1.5f)
                || (u<=8.0f && fwd<=3.5f-u*0.85f  && fwd>=-0.8f-u*0.5f)
                || (u<=3.8f && fwd<=-4.5f-u*0.7f && fwd>=-7.0f-u*0.4f);
    }
}

// How much of the pixel at (dx,dy) from the center the icon covers, 0-9.
// Testing 9 points per pixel gives smooth edges at any angle.
// sinT and cosT are of the track: 0 = north = up, clockwise.
inline int iconCoverage(PlaneIcon icon, int dx, int dy, float sinT, float cosT)
{
    int hits=0;
    for(int sy=-1;sy<=1;sy++)
        for(int sx=-1;sx<=1;sx++)
        {
            float x=dx+sx/3.0f;
            float y=dy+sy/3.0f;
            if(insideIcon(icon, x*cosT+y*sinT, x*sinT-y*cosT))
                hits++;
        }
    return hits;
}
