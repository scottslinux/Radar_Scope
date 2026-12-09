#include "ATC.h"
#include <Arduino.h>
#include "phx_class_B_map.h"
#include "phx_airspace_data.h"




//-----------------------------------------------------
ATC::ATC(Network_manager& net, TFT_eSPI& tft, FT6336U& touchpanel):netmanage(net),
     big_screen(tft), canvas(&tft), touchPanel(touchpanel)   //rcv ref to netmanager fobject from main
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
    const int16_t labeltolY=50; //pixel spacing for labeling

    //create a list to track which positions are labeled
    struct Vec2
    {
        int16_t x;
        int16_t y;
    };
    std::vector<Vec2> labeledPositions;
    bool good2label=true;   //flag for approving or rejecting labeling


    getTouch(); //check the touch display

    if(millis()-lastSweep > sweepInterval)  //samplke on the interval
    {
        netmanage.getAircraftData(targets);
        //canvas.pushImage(0, 0, 480, 320, phx_class_B_map);  // redraws map-clears everything
        canvas.fillSprite(TFT_BLACK);   //clear the canvas
        SVGdraw();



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
                if((abs(t.xpos-a.x)<labeltolX)&&(abs(t.ypos-a.y)<labeltolY)&& (t.xpos>=10))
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
    int YPOS=centerY - dy * 60 * pxPerNM;

    return(YPOS);

}
//-----------------------------------------------------
int ATC::lon2pix(float lon)
{   //600 pixels/degree of long

    float dx=(lon- centerLongitude);
    int XPOS= centerX + dx * 60.0 * cos(radians(centerLatitude)) * pxPerNM;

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

        spacecol=(airspace.kind==1)?canvas.color565(56,226,243):TFT_BLUE;

        canvas.drawLine(x1,y1,x2,y2,spacecol);

    }

}
// Draw the runways and airport names
// apt  is char apt[4]


const char* lastapt="";


for(const Runway& rw:RUNWAYS)
{
    int x1=lon2pix(rw.lon1);
    int y1=lat2pix(rw.lat1);
    int x2=lon2pix(rw.lon2);
    int y2=lat2pix(rw.lat2);

    canvas.drawLine(x1,y1,x2,y2,TFT_WHITE);

    //strcmp returns 0 if equal
    if(strcmp(lastapt,rw.apt)!=0)//only display the name once..fixes mult runways
    {
        canvas.setTextColor(TFT_WHITE);
        canvas.setCursor(x2+10,y2);
        canvas.print(rw.apt);
        lastapt=rw.apt;
    }



}


}
//----------------------------------------------------------
void ATC::getTouch()
{
    if(digitalRead(touchIntPin) == LOW)
    {
      auto points = touchPanel.scan();

      if (points.touch_count == 1) {

        //intentionally switching X and Y to counter rotation 
        //flip X with 479-
        int x1= 479- touchPanel.read_touch1_y();
        int y1= touchPanel.read_touch1_x();
          
        Serial.printf("X= %d   Y= %d\n",x1,y1);

        big_screen.fillCircle(x1,y1,10,TFT_YELLOW);
        

      }

      if (points.touch_count == 2) {

        //intentionally switching X and Y to counter rotation 
        //flip X with 479-
        int x1= 479- touchPanel.read_touch1_y();
        int y1= touchPanel.read_touch1_x();
        int x2= 479- touchPanel.read_touch2_y();
        int y2= touchPanel.read_touch2_x();

        Serial.printf("X= %d   Y= %d || X2= %d  Y2= %d\n",x1,y1,x2,y2);

        big_screen.fillCircle(x1,y1,10,TFT_YELLOW);
        big_screen.fillCircle(x2,y2,10,TFT_ORANGE);
        big_screen.drawLine(x1,y1,x2,y2,TFT_RED);

        
      }



    }



}