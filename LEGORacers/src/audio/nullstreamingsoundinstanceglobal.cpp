// The silent sound instance handed out when a racer has no sound source. The original builds it in its own
// object, linked after staticnullsoundinstance.cpp; NullStreamingSoundInstance's methods are in an earlier object.
#include "audio/spatialsoundinstance.h"

// GLOBAL: LEGORACERS 0x004c6bc0
SpatialSoundInstance g_nullStreamingSoundInstance;
