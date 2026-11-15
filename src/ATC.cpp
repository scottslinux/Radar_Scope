#include "ATC.h"
#include <Arduino.h>
#include "phx_class_B_map.h"
//#include <Fonts/FreeMono9pt7b.h>




//-----------------------------------------------------
ATC::ATC(Network_manager& net, TFT_eSPI& tft):netmanage(net), big_screen(tft), canvas(&tft)   //rcv ref to netmanager fobject from main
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

void ATC::getTargets()  //plot all targets in the vector
{
    int16_t GA_Color=canvas.color565(119,203,37);
    int16_t Jet_Color=canvas.color565(212,106,249);
    int16_t targetColor;

    const int16_t labeltolX=70; //pixel spacing for labeling
    const int16_t labeltolY=25; //pixel spacing for labeling

    //create a list to track which positions are labeled
    struct Vec2
    {
        int16_t x;
        int16_t y;
    };
    std::vector<Vec2> labeledPositions;
    bool good2label=true;   //flag for approving or rejecting labeling




    if(millis()-lastSweep > sweepInterval)  //samplke on the interval
    {
        netmanage.getAircraftData(targets);
        canvas.pushImage(0, 0, 480, 320, phx_class_B_map);  // redraws map-clears everything
        
        for(auto t:targets)
        {
            good2label=true;    //set default to draw-prove it should be false

            t.ypos=lat2pix(t.lat);
            t.xpos=lon2pix(t.lon);
            
            //Serial.printf("%s\t %s \tX:%d  Y:%d  \n",t.type.c_str(),t.flight,t.xpos,t.ypos);

            if(t.category =="A1" || t.category=="A2")
                targetColor= GA_Color;
                    else    
                        targetColor= Jet_Color;

            canvas.drawCircle(t.xpos,t.ypos,4,targetColor);

            //⁡⁣⁢⁣𝘀𝗰𝗮𝗻 𝘁𝗵𝗲 𝗹𝗶𝘀𝘁 𝗳𝗼𝗿 𝗻𝗲𝗮𝗿𝗯𝘆 𝗹𝗮𝗯𝗲𝗹𝘀 𝘁𝗼 𝗮𝘃𝗼𝗶𝗱 𝗰𝗹𝘂𝘁𝘁𝗲𝗿⁡
            for(auto a:labeledPositions)
            {   
                if((abs(t.xpos-a.x)<labeltolX)&&(abs(t.ypos-a.y)<labeltolY))
                {
                    good2label=false;
                    break;
                }
                

            }

            if(good2label)
            {
                canvas.drawLine(t.xpos+5,t.ypos-5,t.xpos+10,t.ypos-10,targetColor);

                canvas.setTextFont(1);
                canvas.setTextColor(GA_Color);
                canvas.setCursor(t.xpos+10,t.ypos-15);
                canvas.println(t.flight);
                canvas.setCursor(t.xpos+10,t.ypos-5);
                canvas.printf("%d %.0f",t.alt,t.gs);
                canvas.setCursor(t.xpos+10,t.ypos+5);
                canvas.print(t.type);
                
                //put new labeled position in the list to check against
                labeledPositions.push_back({t.xpos,t.ypos});
            }

        }

        canvas.pushSprite(0,0); //send it to the screen
    
        lastSweep=millis();
    }

}
//-----------------------------------------------------
int ATC::lat2pix(float lat)
{
    float dy=(lat- centerLatitude);
    int YPOS=centerY - (dy*720);

    return(YPOS);

}
//-----------------------------------------------------
int ATC::lon2pix(float lon)
{   //600 pixels/degree of long

    float dx=(lon- centerLongitude);
    int XPOS= centerX + (dx*600);

    return (XPOS);




}
//-----------------------------------------------------
//      set up the canvas
void ATC::begin()
{
    canvas.setColorDepth(16);
    canvas.setSwapBytes(true);
    if (canvas.createSprite(480, 320) == nullptr)
        Serial.println("Canvas allocation failed");
}
