#ifndef RACECONSTANTS_H
#define RACECONSTANTS_H

#include "types.h"

// Constants shared by the race, powerup, hazard and race-resource code.

// Height above a racer's or a point's origin that projectiles, missiles, dynamite, dropped
// bricks and the grappling hook aim at.
const LegoFloat g_targetHeightOffset = 5.0f;

const LegoFloat g_unusedRaceScale = 3.0f;

inline LegoFloat ScaleByUnusedRaceScale(LegoFloat p_value)
{
	return p_value * g_unusedRaceScale;
}

#endif // RACECONSTANTS_H
