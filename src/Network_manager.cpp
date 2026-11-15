#include "Network_manager.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "Target.h"




//----------------------------------------------------
Network_manager::Network_manager(/* args */)
{


}
//----------------------------------------------------

Network_manager::~Network_manager()
{


}
//----------------------------------------------------

void Network_manager::connectWifi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_SSID,PASSWORD);

    int attempts=0;

    Serial.print("Connecting to WiFi.");

    while (WiFi.status() !=WL_CONNECTED)
    {
        Serial.print(".");
        delay(500);
        if(attempts++ >40)
            {
                Serial.println("\nUnable to Connect to Network");
                break;
            }
    }
    Serial.println();

    if (WiFi.status()==WL_CONNECTED)
    {
        Serial.println("Connected to Wifi");
        Serial.print("local IP: ");
        Serial.println(WiFi.localIP());

    }


}
//----------------------------------------------------
//  Populate the target list from the network and send it back to ATC


void Network_manager::getAircraftData(std::vector<TARGET>& targetlist)  
{
    WiFiClientSecure secureclient;
    secureclient.setInsecure();
    HTTPClient client;

    const String API_URL = "https://opendata.adsb.fi/api/v3/lat/33.4942/lon/-111.9261/dist/30";

    client.begin(secureclient, API_URL);
    String payload;

    int code= client.GET();
    if (code== HTTP_CODE_OK)
    {
        payload=client.getString();
        /*
        Serial.println("\n\n*******************************************\n");
        Serial.println(payload);
        Serial.println("\n\n*******************************************\n");
        */

    }
    else
    {
        Serial.print("Error Reading Payload: ");
        Serial.println( code);
    }

    client.end();

    JsonDocument doc;
    JsonDocument filter;

    filter["ac"][0]["hex"]=true;
    filter["ac"][0]["flight"]=true;
    filter["ac"][0]["r"]=true;
    filter["ac"][0]["t"]=true;
    filter["ac"][0]["desc"]=true;
    filter["ac"][0]["ownOp"]=true;
    filter["ac"][0]["year"]=true;
    filter["ac"][0]["alt_baro"]=true;
    filter["ac"][0]["gs"]=true;
    filter["ac"][0]["track"]=true;
    filter["ac"][0]["baro_rate"]=true;
    filter["ac"][0]["squawk"]=true;
    filter["ac"][0]["emergency"]=true;
    filter["ac"][0]["category"]=true;
    filter["ac"][0]["lat"]=true;
    filter["ac"][0]["lon"]=true;
    filter["ac"][0]["seen_pos"]=true;




    DeserializationError error=deserializeJson(doc, payload, DeserializationOption::Filter(filter));

    if (error)
        {
            Serial.print("JSON error: ");
            Serial.println(error.c_str());
        }
        else
        {
            int total=doc["ac"].size();
            
        }

   //serializeJsonPretty(doc, Serial);

    


   // for(JsonObject ac : doc["ac"].as<JsonArray>())
    //{
     //   Serial.println(ac["r"].as<String>());
   // }

    //   ⁡⁣⁢⁣𝗖𝗹𝗲𝗮𝗿 𝘁𝗵𝗲 𝗩𝗲𝗰𝘁𝗼𝗿 𝗼𝗳 𝗮𝗹𝗹 𝘁𝗮𝗿𝗴𝗲𝘁𝘀 𝗯𝗲𝗳𝗼𝗿𝗲 𝗿𝗲𝗽𝗼𝗽𝘂𝗹𝗮𝘁𝗶𝗻𝗴 𝗶𝘁⁡

    targetlist.clear();

    TARGET temp;

    for(JsonObject ac: doc["ac"].as<JsonArray>())
    {
        //extract all of the good stuff to  temp then push back in array
       
        if(ac["alt_baro"].as<int>() !=0) //don't track planes on the ground
        {
            temp.hex=ac["hex"].as<String>();
            temp.flight=ac["flight"].as<String>();
            temp.squawk=ac["squawk"].as<String>();
            temp.type=ac["t"].as<String>();
            temp.reg=ac["r"].as<String>();
            temp.descr=ac["desc"] | "";
            temp.lat=ac["lat"].as<float>();
            temp.lon=ac["lon"].as<float>();
            temp.alt=ac["alt_baro"].as<float>();
            temp.track=ac["track"].as<float>();
            temp.gs=ac["gs"].as<float>();
            temp.category=ac["category"].as<String>();

            


            targetlist.push_back(temp);
        }

        

    }



}
