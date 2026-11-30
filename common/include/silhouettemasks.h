#ifndef SILHOUETTEMASKS_H
#define SILHOUETTEMASKS_H

#include "types.h"

// Flags for CarShadowRenderState::BeginCapture. They are static data, not constants, so every
// object that includes this header keeps its own copy at the start of its .data, referenced or not:
// the original LEGORacers has 44 such {1, 2} pairs (one per including object, e.g. 0x004be22c in
// carshadowrenderstate, 0x004bef68 in carvisuals), GolDP one (0x1005cd64).
static LegoU32 g_silhouetteClearMask = 1;
static LegoU32 g_silhouetteFlattenMask = 2;

#endif // SILHOUETTEMASKS_H
