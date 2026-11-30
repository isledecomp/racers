#ifndef DIRECTSOUNDCONVERSIONS_H
#define DIRECTSOUNDCONVERSIONS_H

#include "types.h"

extern const LegoFloat g_minAudibleSoundVolume;

LegoS32 ConvertVolumeToDirectSound(LegoFloat p_volume);
LegoS32 ConvertPanToDirectSound(LegoFloat p_pan);

#endif // DIRECTSOUNDCONVERSIONS_H
