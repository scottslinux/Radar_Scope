#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <Adafruit_GC9A01A.h>
#include <FT6336U.h>  //touch controller


#include "Network_manager.h"
#include "ATC.h"
#include "RoundDisplay.h"
#include "Splash.h"
#include "Power.h"
#include "aircraft_images_structured.h"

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

#define SDA_PIN SDA //default pins
#define SCL_PIN SCL
#define RST_PIN 9
#define INT_PIN 6

SPIClass gcSPI(FSPI);  // second SPI peripheral, separate from TFT_eSPI's HSPI


// Note the argument order for this constructor: (spi, DC, CS, RST)
Adafruit_GC9A01A gc(&gcSPI, GC_DC, GC_CS, GC_RST);

FT6336U cap_touch(SDA_PIN, SCL_PIN, RST_PIN, INT_PIN);

Network_manager net;  //create a network manager object
RoundDisplay roundScreen(gc);  //draws on the round display from its own task
ATC atc(net, tft, cap_touch, roundScreen); //send reference to current network manager

//-------------------------------------------------------------

void randomtargets(int num)
{



}
//-------------------------------------------------------------


void setup() {
  Serial.begin(115200);

  powerBegin();         // on/off button on A3

  // Display 1
  tft.init();
  tft.setRotation(3); //landscape turned 270 degrees

  cap_touch.begin();  //fire up the touch interface
  cap_touch.write_g_mode(pollingMode);   // INT stays LOW for as long as a finger is down

  atc.begin();          // after init and rotation initialize the canvas

  
  tft.setSwapBytes(true);
  showSplash(tft);      // stays up until the first aircraft arrive
  //tft.pushImage(0,0,480,350,PHX_TAC_480x350);
  //tft.pushImage(0,0,480,320,phx_class_B_map);
  

  // Display 2: start the bus on our pins BEFORE gc.begin()
  // (gc.begin() calls gcSPI.begin() with no pins, which is a no-op once started)
  gcSPI.begin(GC_SCK, -1, GC_MOSI, GC_CS);   // no MISO on GC9A01 modules
  gc.begin(40000000);                         // 40 MHz; drop to 20000000 if flaky

  gc.setRotation(3);
  gc.fillScreen(GC9A01A_BLACK);
  gc.drawCircle(120, 120, 118, GC9A01A_GREEN);
  roundScreen.begin();   // from here on, only roundScreen draws on gc
  
  
 
  splashStatus(tft, "Connecting to WiFi...");
  net.connectWifi();  //get on the network
  splashStatus(tft, WiFi.status()==WL_CONNECTED ? "Finding aircraft..." : "No WiFi connection");

  
  
  

}

void loop() {

  powerCheck(tft, roundScreen);   // on/off button


  
  atc.getTargets(); //samples on the sweepInterval

    
  
  


}
