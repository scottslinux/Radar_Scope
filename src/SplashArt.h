#pragma once
#include <stdint.h>

// Works out one 480-pixel row of the splash screen: the Phoenix sectional chart,
// darkened so the title stands out, with the title on top.
void splashRow(int y, uint16_t* out);
