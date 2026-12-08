#pragma once

// Where a flight is going: the airports on its route, and working out which
// leg it is flying now. Plain math only, no display or network code.

#include <stdint.h>

struct RouteAirport
{
    char  code[5];          // IATA code, or ICAO if it has none
    char  city[24];
    float lat, lon;
};

enum RouteStatus { ROUTE_FOUND, ROUTE_UNKNOWN, ROUTE_ERROR };

struct Route
{
    static const int MAX_STOPS=6;

    char         call[10];
    uint8_t      status;            // RouteStatus
    uint8_t      count;             // airports in stops[]
    RouteAirport stops[MAX_STOPS];  // flown in this order
    uint32_t     when;              // millis() when it was looked up
    int8_t       leg;               // last leg chosen, -1 = none yet
};

// Airline-style callsign (three letters then a digit, like SWA433).
// Tail numbers such as N577DG have no published route, so we don't ask.
bool hasRouteCallsign(const char* call);

float distanceNM(float lat1, float lon1, float lat2, float lon2);

// Which leg fits what the plane is doing? Returns the index of the departure
// airport in stops[], or -1 if none does. Airlines reuse flight numbers and
// route lists go out of date, so a route that makes no sense is better hidden.
// track -1 = unknown
int chooseLeg(const Route& r, float lat, float lon, float alt, float rate, float track);
