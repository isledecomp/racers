#ifndef RACECONSTANTS_H
#define RACECONSTANTS_H

#include "types.h"

// Constants shared by the race, powerup, hazard and race-resource code. In the original,
// every object that includes this header starts its .rdata with these: the 5.0f where the
// object uses it, then the 3.0f in every one of them.

// Height above a racer's or a point's origin that projectiles, missiles, dynamite, dropped
// bricks and the grappling hook aim at. Each object that uses it keeps its own copy.
const LegoFloat g_targetHeightOffset = 5.0f;

// Only used by the inline below, which nothing calls. VC6 still emits a const that an inline
// function uses, so every including object keeps one unreferenced copy, as in the original.
const LegoFloat g_unusedRaceScale = 3.0f;

inline LegoFloat ScaleByUnusedRaceScale(LegoFloat p_value)
{
	return p_value * g_unusedRaceScale;
}

#endif // RACECONSTANTS_H
