#include "Network_manager.h"

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "Target.h"
#include <aircraft_images_structured.h>

// Responsible for communicating with the ADSB Server and loading the array
// with targets.


//----------------------------------------------------
//  Collects a download into a String, but gives up after a time limit.
//  HTTPClient::getString() keeps waiting for as long as a stalled connection
//  stays open. It also calls write() with 0 bytes each time a read times out,
//  which is our chance to stop it.
class LimitedDownload : public Stream
{
    String& text;
    unsigned long start=millis();
    static const unsigned long LIMIT_MS=10000;

public:
    LimitedDownload(String& s):text(s) {}

    size_t write(const uint8_t* data, size_t n) override
    {
        if(millis()-start>LIMIT_MS)
            setWriteError();        // makes HTTPClient stop with an error
        if(n>0 && !text.concat((const char*)data,n))
            return 0;               // out of memory
        return n;
    }
    size_t write(uint8_t b) override { return write(&b,1); }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
};

static bool download(HTTPClient& client, String& text)
{
    if(client.getSize()>0)
        text.reserve(client.getSize());
    LimitedDownload body(text);
    int result=client.writeToStream(&body);
    if(result<0)
        Serial.printf("Download stopped: %s\n",client.errorToString(result).c_str());
    return result>=0;
}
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


bool Network_manager::getAircraftData(std::vector<TARGET>& targetlist)  
{
    WiFiClientSecure secureclient;
    secureclient.setInsecure();
    HTTPClient client;

    const String API_URL = "https://opendata.adsb.fi/api/v3/lat/33.4942/lon/-111.9261/dist/20";

    client.setTimeout(5000);        // longest wait for the next piece of data
    client.begin(secureclient, API_URL);
    String payload;
    bool complete=false;

    int code= client.GET();
    if (code== HTTP_CODE_OK)
    {
        complete=download(client,payload);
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

    if (!complete)
        return false;       // leave the old list alone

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
    filter["ac"][0]["geom_rate"]=true;
    filter["ac"][0]["dst"]=true;
    filter["ac"][0]["dir"]=true;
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
            return false;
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
            temp.flight=ac["flight"] | "";   // | "" : blank instead of the word "null"
            temp.flight.trim();              // the feed pads callsigns with spaces
            temp.squawk=ac["squawk"] | "";
            temp.type=ac["t"] | "";
            temp.reg=ac["r"] | "";
            temp.descr=ac["desc"] | "";
            temp.lat=ac["lat"].as<float>();
            temp.lon=ac["lon"].as<float>();
            temp.alt=ac["alt_baro"].as<float>();
            temp.track=ac["track"] | -1.0f;      // -1 = unknown
            temp.gs=ac["gs"].as<float>();
            temp.category=ac["category"].as<String>();

            temp.owner=ac["ownOp"] | "";
            temp.year=ac["year"] | "";
            temp.emergency=ac["emergency"] | "none";
            temp.dst=ac["dst"] | -1.0f;
            temp.dir=ac["dir"] | 0.0f;

            // prefer the barometric climb rate, fall back to the GPS one
            JsonVariant rate=ac["baro_rate"];
            if(rate.isNull())
                rate=ac["geom_rate"];
            temp.hasRate=!rate.isNull();
            temp.rate=rate | 0.0f;

            temp.airimage_data=findAircraftImage(temp.type.c_str()); //submit type as c_str()



            

            


            targetlist.push_back(temp);
        }

        

    }

    return true;
}
//----------------------------------------------------
//  The display fonts only have plain ASCII: turn accented letters into
//  their base letter (Sao Paulo) and drop anything else
static void copyPlain(char* out, size_t size, const char* in)
{
    static const char base[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    size_t n=0;
    for(const uint8_t* p=(const uint8_t*)in; *p && n+1<size; p++)
    {
        if(*p>=32 && *p<127)
            out[n++]=*p;
        else if(*p==0xC3 && p[1]>=0x80 && p[1]<=0xBF)
            out[n++]=base[*++p - 0x80];
    }
    out[n]=0;
}
//----------------------------------------------------
//  Look up a flight's airports by callsign. Virtual Radar Server's route list,
//  hosted by adsb.lol: one small file per callsign, 404 if it isn't listed.
void Network_manager::getRoute(const char* call, Route& route)
{
    route={};
    strlcpy(route.call,call,sizeof(route.call));
    route.leg=-1;
    route.status=ROUTE_ERROR;

    WiFiClientSecure secureclient;
    secureclient.setInsecure();
    HTTPClient client;
    client.setTimeout(5000);

    String url="https://vrs-standing-data.adsb.lol/routes/";
    url+=String(call).substring(0,2)+"/"+call+".json";

    client.begin(secureclient,url);
    int code=client.GET();
    String payload;
    bool complete=code==HTTP_CODE_OK && download(client,payload);
    client.end();

    if(code==HTTP_CODE_NOT_FOUND)
        route.status=ROUTE_UNKNOWN;
    else if(complete)
    {
        JsonDocument doc;
        JsonDocument filter;
        filter["_airports"][0]["iata"]=true;
        filter["_airports"][0]["icao"]=true;
        filter["_airports"][0]["location"]=true;
        filter["_airports"][0]["lat"]=true;
        filter["_airports"][0]["lon"]=true;

        if(!deserializeJson(doc,payload,DeserializationOption::Filter(filter)))
        {
            for(JsonObject ap: doc["_airports"].as<JsonArray>())
            {
                if(route.count>=Route::MAX_STOPS)
                    break;
                RouteAirport& stop=route.stops[route.count++];
                const char* iata=ap["iata"] | "";
                copyPlain(stop.code,sizeof(stop.code),iata[0] ? iata : (ap["icao"] | "?"));
                copyPlain(stop.city,sizeof(stop.city),ap["location"] | "");
                stop.lat=ap["lat"] | 0.0f;
                stop.lon=ap["lon"] | 0.0f;
            }
            route.status=route.count>=2 ? ROUTE_FOUND : ROUTE_UNKNOWN;
        }
    }

    Serial.printf("route %s: http %d, %d airports\n",call,code,route.count);
}
