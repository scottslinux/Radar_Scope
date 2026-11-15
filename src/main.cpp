#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <Adafruit_GC9A01A.h>

#include "Network_manager.h"
#include "ATC.h"

#include "PHX_TAC_480x350.h"
#include "phx_class_B_map.h"

// ---- Display 1: ST7796 (TFT_eSPI, HSPI/SPI3, pins set in platformio.ini) ----
TFT_eSPI tft = TFT_eSPI();
bool sampling = true;


//-------------------------------------------------------------
// ---- Display 2: Round Display GC9A01 (Adafruit, FSPI/SPI2, its own pins) ----
#define GC_SCK   5   // board label D5  (module pin SCL)
#define GC_MOSI  8   // board label A5  (module pin SDA)
#define GC_CS   17   // board label A1
#define GC_DC   16   // board label A2
#define GC_RST  18   // board label A0

SPIClass gcSPI(FSPI);  // second SPI peripheral, separate from TFT_eSPI's HSPI


// Note the argument order for this constructor: (spi, DC, CS, RST)
Adafruit_GC9A01A gc(&gcSPI, GC_DC, GC_CS, GC_RST);

Network_manager net;  //create a network manager object
ATC atc(net, tft); //send reference to current network manager

//-------------------------------------------------------------

void randomtargets(int num)
{



}
//-------------------------------------------------------------


void setup() {
  Serial.begin(115200);

  // Display 1
  tft.init();
  tft.setRotation(3); //landscape turned 270 degrees
  atc.begin();          // after init and rotation initialize the canvas

  tft.fillScreen(tft.color565(0,255,0));

  tft.fillCircle(10,10,5,TFT_RED);  //upper left
  tft.fillCircle(470,310,5,TFT_BLUE); //lower right
  tft.setSwapBytes(true);
  //tft.pushImage(0,0,480,350,PHX_TAC_480x350);
  tft.pushImage(0,0,480,320,phx_class_B_map);
  

  // Display 2: start the bus on our pins BEFORE gc.begin()
  // (gc.begin() calls gcSPI.begin() with no pins, which is a no-op once started)
  gcSPI.begin(GC_SCK, -1, GC_MOSI, GC_CS);   // no MISO on GC9A01 modules
  gc.begin(40000000);                         // 40 MHz; drop to 20000000 if flaky

  gc.setRotation(3);
  gc.fillScreen(GC9A01A_BLACK);
  gc.drawCircle(120, 120, 118, GC9A01A_GREEN);
  gc.fillCircle(120, 120, 4, GC9A01A_RED);


  gc.fillCircle(50,50,5,GC9A01A_RED);

 
  net.connectWifi();  //get on the network

  
  
  

}

void loop() {



  if (Serial.available()) {
        char c = Serial.read();
        if (c == 's') sampling = false;   // stop
        if (c == 'g') sampling = true;    // go
    }


    if(sampling)
      atc.getTargets(); //samples on the sweepInterval



}
