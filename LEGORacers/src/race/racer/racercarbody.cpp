#include "audio/spatialsoundinstance.h"
#include "audio/streamingsoundinstance.h"
#include "golcamerabase.h"
#include "golconstants.h"
#include "golmath.h"
#include "race/raceeventtable.h"
#include "race/raceforcefeedback.h"
#include "race/racer/racerouterecord.h"
#include "race/racer/racersoundsource.h"
#include "race/racestate.h"
#include "race/triggerworld.h"

#include <float.h>
#include <math.h>
#include <string.h>

extern LegoFloat g_arcCosineTable[1024];
extern const LegoFloat g_maxTurnRadius;
extern const LegoFloat g_minTurnRadius;
extern const LegoFloat g_physicsSoundMaxDistance;
extern const LegoFloat g_physicsSoundMinDistance;
extern const LegoFloat g_wallMaxRiseSpeed;
extern const LegoS32 g_wheelDiagonalIndices[];
extern const LegoS32 g_wheelLengthwiseIndices[];
extern const LegoS32 g_wheelSidewaysIndices[];

// GLOBAL: LEGORACERS 0x004befec
LegoU16 g_randomTable[1024] = {
	0x256, 0x200, 0x331, 0x81,  0x197, 0x3A,  0x3D1, 0x2FD, 0x252, 0x1B6, 0x396, 0x141, 0xC,   0x333, 0x253, 0x1A5,
	0x24B, 0x277, 0x1CB, 0x1B3, 0x3,   0x3EF, 0xC5,  0xE5,  0x351, 0x396, 0x5E,  0xAF,  0x16B, 0x117, 0x3A3, 0x1C0,
	0x2D8, 0x336, 0x15F, 0x286, 0x3DC, 0x26C, 0x32,  0x2F0, 0x137, 0x2D1, 0xE3,  0x177, 0x10F, 0x140, 0x2F7, 0x15F,
	0x2A,  0x3B5, 0x383, 0x23A, 0x360, 0xF9,  0x23E, 0xAF,  0x150, 0x382, 0xDA,  0x79,  0x53,  0x394, 0x95,  0x3B2,
	0xAE,  0xAD,  0x20B, 0x352, 0x30C, 0x220, 0x34E, 0xF3,  0x32B, 0x300, 0x38,  0x1D7, 0x2D5, 0x13F, 0x100, 0x32B,
	0x112, 0x17,  0x30C, 0x38D, 0x19C, 0x1A9, 0x6,   0x1CD, 0x93,  0x3E5, 0x332, 0xF0,  0x272, 0xA9,  0xFF,  0x17B,
	0x42,  0x12D, 0xDC,  0x3EE, 0xD,   0x9E,  0x14C, 0x8E,  0x196, 0x209, 0x23D, 0x67,  0x347, 0x17B, 0x196, 0x392,
	0x36B, 0x67,  0x20F, 0xB4,  0x19D, 0x147, 0x45,  0x1C7, 0x80,  0x286, 0x20E, 0x21D, 0x3B1, 0x9E,  0x9,   0x1A1,
	0x1FA, 0x37E, 0x17A, 0x161, 0x3C9, 0x32E, 0x255, 0x149, 0x1E0, 0x3B5, 0x399, 0x331, 0x4D,  0x3B,  0x1DF, 0x31B,
	0x19D, 0x16B, 0x233, 0xB5,  0x24D, 0x31B, 0x122, 0x226, 0x81,  0x12F, 0x14,  0x6,   0x3F8, 0x3BA, 0xDD,  0x2AE,
	0x240, 0x267, 0x38E, 0xB3,  0x326, 0x318, 0x291, 0x2AD, 0x171, 0x3CC, 0xF5,  0x3D,  0x3D0, 0x3C6, 0x306, 0x24E,
	0x210, 0x3EC, 0x121, 0x29A, 0x292, 0x26D, 0xC6,  0x70,  0x3FD, 0x1A6, 0x3EF, 0x2B5, 0x330, 0x247, 0x2A0, 0x32A,
	0x17B, 0xB1,  0x2C0, 0x2EC, 0x30E, 0x1A3, 0x227, 0x41,  0x1B1, 0x216, 0x2F8, 0x191, 0x3B6, 0x265, 0x231, 0x1B3,
	0x32C, 0xB1,  0x80,  0x16B, 0x156, 0x284, 0x159, 0x230, 0x25C, 0x1B4, 0x45,  0x232, 0x13F, 0x8B,  0x7D,  0x19B,
	0x12,  0x124, 0x2B7, 0x115, 0x68,  0x18,  0x140, 0x18D, 0x9,   0x25B, 0x24B, 0x137, 0x1E9, 0x260, 0x89,  0x1D3,
	0x35A, 0x84,  0x1F9, 0x2E,  0x180, 0x2A9, 0x102, 0xEB,  0x305, 0x321, 0x3BF, 0x283, 0x20F, 0x2CF, 0x19A, 0x8B,
	0x26F, 0x288, 0x31C, 0x36,  0x1C,  0x3BF, 0x3,   0x21A, 0x1DF, 0x62,  0x395, 0x137, 0x4F,  0x1FF, 0x335, 0x335,
	0x100, 0x2B,  0x334, 0x1ED, 0x1F8, 0x224, 0x1E9, 0x22B, 0x162, 0x3B5, 0x104, 0x3B2, 0x187, 0x15A, 0x11F, 0x281,
	0xF9,  0x3A5, 0x396, 0x155, 0x311, 0x1E0, 0x299, 0x16F, 0x9C,  0x3F4, 0x37F, 0x397, 0xD2,  0x38A, 0x35D, 0x261,
	0x288, 0x6F,  0x1D8, 0x1AF, 0x1A6, 0x3D,  0x237, 0x377, 0xDA,  0x138, 0x2BD, 0x1C7, 0x38E, 0x76,  0x235, 0x206,
	0x18,  0x343, 0x3CE, 0x17C, 0x231, 0x3C3, 0x129, 0x315, 0x1A9, 0xD9,  0x2B1, 0x261, 0x159, 0x148, 0x22B, 0x3E0,
	0x258, 0x218, 0x38D, 0x27D, 0x372, 0x3C,  0x14,  0x258, 0xD5,  0x171, 0x391, 0xC8,  0xE,   0x69,  0x4,   0x1A1,
	0x34,  0x29,  0x36B, 0x1B2, 0x263, 0x2B0, 0x3DC, 0x292, 0x26C, 0x2D9, 0x1D2, 0x39D, 0x3CB, 0x182, 0xC5,  0x39,
	0x2DA, 0x1EE, 0x1FD, 0x35E, 0x244, 0x168, 0x1A7, 0x55,  0xBB,  0x229, 0x229, 0xBF,  0x2EE, 0x17C, 0x1B3, 0x3DA,
	0x1B5, 0x120, 0x216, 0x300, 0x8F,  0x3EE, 0x2DA, 0x370, 0x4F,  0x1BB, 0x18A, 0x151, 0x212, 0x280, 0x53,  0x3F4,
	0x274, 0xB9,  0x2CE, 0x35A, 0x104, 0x30A, 0x119, 0x2F6, 0x3F5, 0x128, 0x12C, 0x1B3, 0x16,  0x3F7, 0x26A, 0x339,
	0x104, 0xF0,  0x377, 0x26C, 0x19D, 0xC6,  0x24A, 0x136, 0xB9,  0x149, 0x283, 0x187, 0x215, 0x28A, 0x1FE, 0x39A,
	0x390, 0x340, 0x3A8, 0x179, 0x29A, 0x6A,  0x91,  0x3C3, 0x1E9, 0x36,  0x343, 0x3AD, 0x36D, 0x22,  0x153, 0x247,
	0x287, 0x261, 0x335, 0x101, 0x276, 0x280, 0x254, 0x36D, 0x112, 0x149, 0x162, 0x246, 0x1BC, 0x3E8, 0x2ED, 0x3B2,
	0x95,  0x24C, 0x234, 0xC4,  0x1EE, 0xD0,  0x238, 0x45,  0x200, 0x11B, 0x316, 0x2B4, 0xDD,  0x244, 0x193, 0x38B,
	0x2A7, 0x3A,  0xF9,  0x3C4, 0x0,   0x264, 0x322, 0x19C, 0x2C1, 0x184, 0x2D2, 0x197, 0x2EF, 0xE1,  0x4A,  0xC4,
	0x3EB, 0x2A5, 0x19,  0x42,  0x1E8, 0x384, 0x36,  0x203, 0x3A2, 0x19E, 0x34C, 0x2D0, 0x4E,  0x2A7, 0x255, 0x18D,
	0x1CC, 0x145, 0x6A,  0x3BF, 0x324, 0x1B9, 0xD9,  0x34B, 0x330, 0x1C2, 0x379, 0x180, 0x396, 0x3BE, 0x33A, 0x358,
	0x3FA, 0x113, 0x300, 0x2FB, 0x171, 0x3CD, 0xB2,  0x285, 0x238, 0x389, 0x28D, 0x9,   0x1A6, 0x191, 0x2BF, 0x2D6,
	0x5F,  0x48,  0x131, 0x1F9, 0xCB,  0x1C9, 0x3A4, 0x3,   0x3C6, 0x1CB, 0x3FF, 0xC,   0x199, 0x2C8, 0xE7,  0x3F7,
	0x329, 0x25E, 0x91,  0x3F8, 0x36F, 0xF5,  0x1D4, 0x354, 0x128, 0xA2,  0x383, 0x268, 0xCE,  0x34B, 0x1F9, 0x1ED,
	0x2C6, 0xC,   0x2F5, 0x37A, 0x1DB, 0x3DA, 0x3A9, 0x34A, 0x1EB, 0x166, 0x10D, 0x340, 0x2E0, 0x44,  0x279, 0x328,
	0x3E2, 0x34D, 0x273, 0x240, 0x2CC, 0x242, 0x1C6, 0x1F7, 0x3DC, 0x2B2, 0xD4,  0x1F4, 0x1AE, 0x1D,  0x32C, 0x15A,
	0x16B, 0x359, 0x15F, 0x14B, 0x33E, 0x135, 0x110, 0xAB,  0x307, 0x5D,  0x34B, 0x126, 0x154, 0x27D, 0x118, 0x174,
	0x8D,  0xA9,  0x24F, 0xDB,  0x26E, 0x2FD, 0x2AD, 0x3F6, 0x1BA, 0x380, 0x128, 0x2B6, 0x2E,  0x4E,  0x180, 0x3A6,
	0xB4,  0xF7,  0x17,  0x73,  0x1DA, 0x322, 0x2,   0x3AB, 0x82,  0x276, 0x360, 0x3C5, 0x2DB, 0x3BA, 0x1EA, 0x362,
	0x390, 0x33A, 0x1CC, 0x2D2, 0x13F, 0x26D, 0x2B4, 0x2DA, 0x22C, 0xD6,  0x328, 0xB4,  0x37,  0x28,  0x1C,  0x358,
	0x10B, 0x3AD, 0x2C4, 0x1FA, 0x299, 0x2E8, 0xA7,  0x3D4, 0x3C5, 0x37A, 0x1F5, 0x125, 0x15E, 0x242, 0x21A, 0x17A,
	0x354, 0x3C8, 0x293, 0x32C, 0x225, 0x3DC, 0x0,   0x2A,  0x99,  0x7A,  0x17B, 0x3F8, 0x1AF, 0x3F1, 0x229, 0x2F8,
	0x2D7, 0x244, 0x10E, 0x2E9, 0x261, 0x1D1, 0x326, 0xAD,  0x236, 0x330, 0x3B1, 0x34F, 0x2C6, 0x5E,  0x2CE, 0x44,
	0x241, 0x31B, 0x24B, 0xF1,  0xA,   0x290, 0xBC,  0x16E, 0x69,  0x35,  0x2CA, 0x8A,  0x80,  0x3F2, 0x2CE, 0x10F,
	0x280, 0x385, 0x29F, 0x47,  0x21C, 0x123, 0x3A7, 0x1BE, 0x13E, 0x162, 0x13D, 0x4A,  0xF9,  0x56,  0x12F, 0x49,
	0x2C0, 0x1FA, 0x29D, 0x32A, 0x1D5, 0x1D2, 0x30E, 0x2F,  0x103, 0x1CF, 0x1BD, 0x270, 0x90,  0x73,  0x134, 0x24,
	0x6E,  0x235, 0x31C, 0x31C, 0x2B1, 0x227, 0x254, 0x290, 0x246, 0x1D6, 0x340, 0x21E, 0x1E1, 0x72,  0x264, 0x210,
	0x337, 0x12F, 0x131, 0xDE,  0x26E, 0xEA,  0x11E, 0x1F3, 0x1D1, 0x310, 0xFB,  0x1B4, 0x1C9, 0x1BC, 0x82,  0x2BF,
	0x108, 0x11F, 0x230, 0x70,  0x108, 0x225, 0x353, 0x2AA, 0x2B4, 0x55,  0x263, 0x2D4, 0x365, 0x2FA, 0x395, 0x221,
	0x20F, 0x180, 0x3AE, 0x115, 0xBD,  0x320, 0x115, 0x45,  0x23A, 0x1C0, 0x32D, 0x25E, 0x11,  0x14,  0x3E1, 0x368,
	0xB8,  0x30A, 0x381, 0x14C, 0x209, 0x265, 0x2CC, 0x194, 0x3F1, 0xA7,  0x34E, 0x73,  0x36C, 0x235, 0x1EC, 0x105,
	0x1B1, 0x3B6, 0x3BD, 0x2D7, 0x3A9, 0x3BC, 0x11B, 0xAA,  0x1A6, 0x3A6, 0x2FA, 0x74,  0x352, 0x3C5, 0x279, 0xA8,
	0x3E6, 0x2BD, 0x2B7, 0x2B7, 0x29C, 0x2E,  0xE8,  0x2D7, 0x366, 0x294, 0x2A8, 0x103, 0x3E0, 0x6C,  0x28E, 0x343,
	0x83,  0x99,  0x305, 0x12D, 0x21C, 0x205, 0x357, 0xAC,  0x37D, 0x28B, 0x30B, 0x0,   0x373, 0x115, 0x371, 0x106,
	0x2F8, 0x301, 0x37B, 0x1BA, 0x3A9, 0xCA,  0x1CE, 0x1FA, 0x27A, 0x1E4, 0x119, 0x28D, 0x2A8, 0x3E7, 0x2A6, 0x163,
	0xEF,  0xF0,  0x32F, 0x31E, 0x2FE, 0x144, 0x1F2, 0x1D2, 0x328, 0x37,  0x207, 0x109, 0x5C,  0x4D,  0x1F2, 0x30B,
	0x257, 0x29E, 0x175, 0x35C, 0x218, 0x17F, 0x1A8, 0x285, 0x294, 0x25E, 0x34B, 0x317, 0x1AC, 0x2EE, 0x35A, 0x3EE,
	0x15C, 0x185, 0x1E2, 0x3B3, 0x135, 0xC2,  0x314, 0x1A4, 0xD,   0x272, 0x297, 0x398, 0x1F5, 0x1B4, 0x123, 0x13D,
	0x26B, 0x5C,  0x4C,  0xA5,  0x2D1, 0x396, 0x9B,  0x1,   0x11E, 0x3CC, 0x1E3, 0xAC,  0x2D4, 0x3C9, 0x1D2, 0x36B,
	0x32,  0x31E, 0xC7,  0x1F3, 0x3AA, 0x3C4, 0xE3,  0x1AB, 0x195, 0x304, 0x363, 0x3B4, 0x26,  0x194, 0x2D,  0x227,
	0x39C, 0x303, 0x3A8, 0x29D, 0x2BC, 0x56,  0x2D1, 0x1F5, 0x37F, 0x1F4, 0x18C, 0x151, 0x8,   0xBF,  0x337, 0x62,
	0x3D8, 0x284, 0x185, 0xE6,  0x145, 0x195, 0x18A, 0x36E, 0x328, 0x3B4, 0x312, 0x165, 0x2D7, 0x33,  0x237, 0x4E
};

// GLOBAL: LEGORACERS 0x004c6bf8
RacerPhysics::SavedWheelState g_carBodySavedWheels[4];

// GLOBAL: LEGORACERS 0x004c6db8
GolBoundingVolume::HitTriangle g_carBodyHitTriangle = {0};

// GLOBAL: LEGORACERS 0x004c6df0
RacerPhysics::SavedBodyPoints g_carBodySavedPoints = {0};

// GLOBAL: LEGORACERS 0x004c6e30
GolVec3 g_carBodyRayEndsLocal[4] = {0};

// GLOBAL: LEGORACERS 0x004c6e60
GolVec3 g_carBodyRayStartsLocal[4] = {0};

// GLOBAL: LEGORACERS 0x004c6e90
GolVec3 g_carBodySavedAngularMomentum = {0};

// GLOBAL: LEGORACERS 0x004c6e9c
LegoFloat g_carBodySavedSlideLift = 0.0f;

// GLOBAL: LEGORACERS 0x004c6ea0
LegoFloat g_carBodySavedSlideBankAngle = 0.0f;

// GLOBAL: LEGORACERS 0x004c6ea8
GolVec3 g_carBodyContactForce = {0};

// A float array, not a GolMatrix3: the original's copy is only 4-aligned (0x4c6eb4).
// GLOBAL: LEGORACERS 0x004c6eb4
LegoFloat g_carBodySavedInverseInertia[3][3] = {0};

// GLOBAL: LEGORACERS 0x004c6ed8
GolVec3 g_carBodySavedAngularVelocity = {0};

// GLOBAL: LEGORACERS 0x004c6ee4
LegoU32 g_randomTableIndex = 0;

extern LegoFloat g_cosineTable[1024];

inline LegoFloat DotVectors(const GolVec3& p_left, const GolVec3& p_right)
{
	LegoFloat result = p_left.m_z;
	LegoFloat z = p_right.m_z;
	result *= z;
	LegoFloat y = p_left.m_y;
	LegoFloat rightY = p_right.m_y;
	y *= rightY;
	result += y;
	LegoFloat x = p_left.m_x;
	x *= p_right.m_x;
	result += x;

	return result;
}

inline static LegoFloat GetCosineTableValue(LegoS32 p_index)
{
	return g_cosineTable[p_index];
}

// GLOBAL: LEGORACERS 0x004b0cd0
extern const LegoFloat g_minTurnRadius = 40.0f;

// GLOBAL: LEGORACERS 0x004b0cd4
extern const LegoFloat g_maxTurnRadius = 4096.0f;

// GLOBAL: LEGORACERS 0x004b0cd8
extern const LegoFloat g_physicsSoundMinDistance = 30.0f;

// GLOBAL: LEGORACERS 0x004b0cdc
extern const LegoFloat g_physicsSoundMaxDistance = 300.0f;

// GLOBAL: LEGORACERS 0x004b0ce0
const LegoFloat g_wheelAverageScale = 0.25f;

// GLOBAL: LEGORACERS 0x004b0ce4
extern const LegoFloat g_carGravity = 39.0f;

// GLOBAL: LEGORACERS 0x004b0ce8
extern const LegoFloat g_uprightTiltMaxAngle = 0.78539819f;

// GLOBAL: LEGORACERS 0x004b0cec
extern const LegoFloat g_uprightTiltMinCosine = 0.70710677f;

// GLOBAL: LEGORACERS 0x004b0cf0
extern const LegoFloat g_defaultMaxSpeed = 110.0f;

// GLOBAL: LEGORACERS 0x004b0cf4
extern const LegoFloat g_wheelContactPadding = 0.4f;

// GLOBAL: LEGORACERS 0x004b0cf8
extern const LegoFloat g_defaultRideHeight = 0.2f;

// GLOBAL: LEGORACERS 0x004b0cfc
extern const LegoFloat g_wheelSupportSweepScale = 0.04f;

// GLOBAL: LEGORACERS 0x004b0d00
extern const LegoFloat g_slideSweepScale = 0.01f;

// GLOBAL: LEGORACERS 0x004b0d04
extern const LegoFloat g_airborneDropStep = 0.008f;

// GLOBAL: LEGORACERS 0x004b0d08
extern const LegoFloat g_wallHorizontalDamping = 0.30000001f;

// GLOBAL: LEGORACERS 0x004b0d0c
extern const LegoFloat g_wallVerticalDamping = 0.15000001f;

// GLOBAL: LEGORACERS 0x004b0d10
const LegoFloat g_gravityForceScale = 4.0f;

// GLOBAL: LEGORACERS 0x004b0d14
extern const LegoFloat g_wallResponseScale = 0.0040000002f;

// GLOBAL: LEGORACERS 0x004b0d18
const LegoFloat g_slowSpeedThreshold = 0.03f;

// GLOBAL: LEGORACERS 0x004b0d1c
const LegoFloat g_minMovingSpeed = 0.00050000002f;

// GLOBAL: LEGORACERS 0x004b0d20
extern const LegoFloat g_defaultSlideLiftTarget = 6.0f;

// GLOBAL: LEGORACERS 0x004b0d24
extern const LegoFloat g_defaultSlideLiftRate = 3.0f;

// GLOBAL: LEGORACERS 0x004b0d28
extern const LegoFloat g_slideBankRate = 0.005f;

// GLOBAL: LEGORACERS 0x004b0d2c
extern const LegoFloat g_landingBounceThreshold = 0.05f;

// GLOBAL: LEGORACERS 0x004b0d30
extern const LegoFloat g_landingBounceScale = 1.3f;

// GLOBAL: LEGORACERS 0x004b0d34
extern const LegoFloat g_landingBounceScaleFourWheel = 1.15f;

// GLOBAL: LEGORACERS 0x004b0d38
extern const LegoFloat g_skidSoundAlignmentMax = 0.89999998f;

// GLOBAL: LEGORACERS 0x004b0d3c
extern const LegoFloat g_slideBankMaxAngle = 0.78539819f;

// GLOBAL: LEGORACERS 0x004b0d40
extern const LegoS32 g_wheelDiagonalIndices[] = {3, 2, 1, 0};

// GLOBAL: LEGORACERS 0x004b0d50
extern const LegoS32 g_wheelLengthwiseIndices[] = {2, 3, 0, 1};

// GLOBAL: LEGORACERS 0x004b0d60
extern const LegoS32 g_wheelSidewaysIndices[] = {1, 0, 3, 2};

// GLOBAL: LEGORACERS 0x004b0d70
const LegoFloat g_facingAlignedDot = 0.98000002f;

// GLOBAL: LEGORACERS 0x004b0d74
const LegoFloat g_facingTurnRateScale = 0.0025f;

// GLOBAL: LEGORACERS 0x004b0d78
static const LegoFloat g_maxVisualBankAngle = 0.5f;

// GLOBAL: LEGORACERS 0x004b0d7c
const LegoFloat g_visualBankRate = 0.0020000001f;

// GLOBAL: LEGORACERS 0x004b0d80
const LegoFloat g_defaultPowerslideFactor = 0.2f;

// GLOBAL: LEGORACERS 0x004b0d84
extern const LegoFloat g_wallMaxRiseSpeed = 0.30000001f;

// GLOBAL: LEGORACERS 0x004b0d88
extern const LegoFloat g_fallbackTurnRadius = 100.0f;

// FUNCTION: LEGORACERS 0x00444b10
RacerCarBody::RacerCarBody()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x00444b40
void RacerCarBody::Reset()
{
	LegoU32 i;

	m_carEntity = NULL;
	for (i = 0; i < sizeOfArray(m_collisionWorlds); i++) {
		m_collisionWorlds[i] = NULL;
	}
	m_collisionWorldCount = 0;
	m_soundSource = NULL;
	m_gravityForce = 0;
	m_gravity = g_carGravity;
	m_facingDirection.m_x = 1.0f;
	m_facingDirection.m_y = 0.0f;
	m_facingDirection.m_z = 0.0f;
	m_supportNormal.m_x = 0.0f;
	m_supportNormal.m_y = 0.0f;
	m_supportNormal.m_z = 0.0f;
	m_supportForce.m_x = 0.0f;
	m_supportForce.m_y = 0.0f;
	m_supportForce.m_z = 0.0f;
	m_externalForce0.m_x = 0;
	m_externalForce0.m_y = 0;
	m_externalForce0.m_z = 0;
	m_externalForce1.m_x = 0;
	m_externalForce1.m_y = 0;
	m_externalForce1.m_z = 0;
	m_contactOffsetX = 0;
	m_contactOffsetY = 0;
	m_rideHeight = g_defaultRideHeight;
	m_forwardVelocity.m_x = 0.0f;
	m_forwardVelocity.m_y = 0.0f;
	m_forwardVelocity.m_z = 0.0f;
	m_velocityDirection.m_x = 1.0f;
	m_velocityDirection.m_y = 0.0f;
	m_velocityDirection.m_z = 0.0f;
	m_forwardSpeed = 0.0f;
	m_speed = 0;
	m_unk0x5f0 = 0;
	m_slipRatio = 0;
	m_thrust = 0;
	m_unk0x62c = 0;
	m_centripetalForce = 0;
	m_turnRadius = 0;
	m_yawRate = 0;
	m_unk0x654 = -10.95f;
	m_savedPosition.m_x = 0.0f;
	m_savedPosition.m_y = 0.0f;
	m_savedPosition.m_z = 0.0f;
	m_wallContact = 0;
	m_stepRemainderMs = 0;

	for (i = 0; i < sizeOfArray(m_bodyPointsLocal); i++) {
		m_bodyPointsLocal[i].m_x = 0.0f;
		m_bodyPointsLocal[i].m_y = 0.0f;
		m_bodyPointsLocal[i].m_z = 0.0f;
		m_bodyPointsWorld[i].m_x = 0.0f;
		m_bodyPointsWorld[i].m_y = 0.0f;
		m_bodyPointsWorld[i].m_z = 0.0f;
		m_bodyPointHit[i] = 0;
	}

	::memset(m_wheelProbes, 0, sizeof(m_wheelProbes));
	::memset(m_planeCache, 0, sizeof(m_planeCache));
	m_planeCacheCount = 0;
	m_contactCount = 0;
	m_rollImpulseMs = 0;
	m_pitchImpulseMs = 0;
	m_yawImpulseMs = 0;
	m_spinStopAtMs = 0;
	m_spinPeriodMs = 0;
	m_flags = 0;
	m_steeringGain = 1.0f;
	m_steeringAlignmentMin = -1.0f;
	m_facingLagMax = 3.1415927f;
	m_spinSound = NULL;
	m_skidSound = NULL;
	m_soundsEnabled = 1;
	m_airborneMs = 0;
	m_slideLift = 0;
	m_slideLiftTarget = g_defaultSlideLiftTarget;
	m_slideLiftRate = g_defaultSlideLiftRate;
	m_slideBankTarget = 0;
	m_slideBankAngle = 0;
	m_visualBankAngle = 0;
	m_powerslideFactor = g_defaultPowerslideFactor;
	m_spinOutMs = 0;
	SetMaxSpeed(g_defaultMaxSpeed);
	m_gripScale = 1.0f;
}

// FUNCTION: LEGORACERS 0x00444d90
void RacerCarBody::Initialize(
	GolAnimatedEntity* p_carEntity,
	GolBoundedEntity* p_trackWorld,
	GolBoundedEntity* p_triggerWorld,
	RacerSoundSource* p_soundSource,
	LegoFloat p_mass,
	LegoFloat p_sizeX,
	LegoFloat p_sizeY,
	LegoFloat p_sizeZ
)
{
	RacerCarBody* field = this;

	if (field->m_body != NULL) {
		field->Destroy();
	}

	field->m_collisionWorldCount = 1;
	field->m_collisionWorlds[0] = p_trackWorld;

	if (p_triggerWorld != NULL) {
		field->m_collisionWorlds[1] = p_triggerWorld;
		field->m_collisionWorldCount = 2;
	}

	field->m_soundSource = p_soundSource;
	field->m_carEntity = p_carEntity;

	GolOrientedEntity* entity = &field->m_physicsEntity;
	entity->CopyOrientationFrom(*p_carEntity);
	entity->CopyPositionFrom(*p_carEntity);
	field->RacerBoxBody::Initialize(entity, p_mass, p_sizeX, p_sizeY, p_sizeZ);

	LegoFloat scaledAngle = p_mass * 0.001f;
	const GolMatrix3& orientation = entity->GetOrientation();
	field->m_facingDirection.m_x = orientation.m_m[0][0];
	scaledAngle *= 0.001f;
	field->m_facingDirection.m_y = orientation.m_m[0][1];
	field->m_facingDirection.m_z = orientation.m_m[0][2];
	field->m_massScale = scaledAngle;
}

// FUNCTION: LEGORACERS 0x00444e90
void RacerCarBody::Destroy()
{
	Reset();
	RacerRigidBody::Destroy();

	if (m_spinSound) {
		m_soundSource->ReleaseSound(m_spinSound);
		m_spinSound = NULL;
	}

	if (m_skidSound) {
		m_soundSource->ReleaseSound(m_skidSound);
		m_skidSound = NULL;
	}
}

// FUNCTION: LEGORACERS 0x00444ef0
void RacerCarBody::Update(LegoS32 p_elapsedMs)
{
	LegoBool32 recoveredCollision = FALSE;
	LegoS32 originalElapsedMs = p_elapsedMs;
	GolVec3 direction;
	GolVec3 position;

	ClearWallContacts();

	if (m_flags & c_flagSpinOut) {
		if (static_cast<LegoU32>(p_elapsedMs) >= m_spinOutMs) {
			EndSpinOut();
		}
		else {
			m_spinOutMs -= p_elapsedMs;
		}
	}

	LegoU32 flags = m_flags;
	if (flags & c_flagSpinning) {
		if (flags & c_flagSpinFresh) {
			m_flags = flags & ~c_flagSpinFresh;
		}
		else {
			LegoU32 timer = m_yawImpulseMs;
			if (static_cast<LegoU32>(p_elapsedMs) >= timer) {
				if (timer != 0) {
					p_elapsedMs = timer;
					m_yawImpulseMs = 0;
				}
				else {
					EndSpin();
				}
			}
			else {
				m_yawImpulseMs = timer - p_elapsedMs;
			}
		}
	}
	else {
		LegoU32 timer = m_yawImpulseMs;
		if (static_cast<LegoU32>(p_elapsedMs) >= timer) {
			const GolVec3& forward = m_physicsEntity.GetOrientation().m_rows[2];
			m_yawImpulseMs = 0;
			direction.m_x = forward.m_x;
			direction.m_y = forward.m_y;
			direction.m_z = forward.m_z;
			CancelAngularMomentumAlong(&direction);
			m_flags &= ~c_flagYawImpulse;
		}
		else {
			m_yawImpulseMs = timer - p_elapsedMs;
		}
	}

	if (static_cast<LegoU32>(p_elapsedMs) > m_spinStopAtMs) {
		m_spinStopAtMs = 0;
	}
	else {
		m_spinStopAtMs -= p_elapsedMs;
	}

	if (m_rollImpulseMs != 0) {
		if (static_cast<LegoU32>(p_elapsedMs) >= m_rollImpulseMs) {
			const GolVec3& right = m_physicsEntity.GetOrientation().m_rows[0];
			m_rollImpulseMs = 0;
			direction.m_x = right.m_x;
			direction.m_y = right.m_y;
			direction.m_z = right.m_z;
			CancelAngularMomentumAlong(&direction);
		}
		else {
			m_rollImpulseMs -= p_elapsedMs;
		}
	}

	if (m_pitchImpulseMs != 0) {
		if (static_cast<LegoU32>(p_elapsedMs) >= m_pitchImpulseMs) {
			const GolVec3& up = m_physicsEntity.GetOrientation().m_rows[1];
			m_pitchImpulseMs = 0;
			direction.m_x = up.m_x;
			direction.m_y = up.m_y;
			direction.m_z = up.m_z;
			CancelAngularMomentumAlong(&direction);
		}
		else {
			m_pitchImpulseMs -= p_elapsedMs;
		}
	}

	if (m_flags & c_flagSliding) {
		ComputeSlideBankTarget();
	}

	m_stepRemainderMs = p_elapsedMs;
	SaveState();

	for (;;) {
		if (m_wallContact == 0) {
			if (p_elapsedMs == 0) {
				break;
			}
		}

		if (p_elapsedMs != 0) {
			AccumulateForces();
			RacerRigidBody::Update(p_elapsedMs);
			LimitUprightTilt();

			if (m_flags & c_flagSliding) {
				UpdateSlideBank(p_elapsedMs);
				UpdateSlideContacts(p_elapsedMs);
			}
			else {
				UpdateWheelContacts(p_elapsedMs);
			}

			UpdateFacingDirection(p_elapsedMs);
			UpdateVelocityStats();
			UpdateWheelSurfaces();
			m_physicsEntity.LocalToWorld(m_centerOfMassLocal, &m_centerOfMassWorld);
			UpdateWorldInverseInertia();
		}

		if (m_wallContact != 0) {
			if (p_elapsedMs != 0) {
				LegoU32 result = ResolveWallCollisions(p_elapsedMs, !(m_flags & c_flagNoTrackCollision));
				if (m_wallContact != 0) {
					p_elapsedMs = result;
					continue;
				}
			}

			ApplyWallResponse();
			UpdateVelocityStats();
			recoveredCollision = TRUE;
			ClearWallContacts();
			SaveState();
			m_stepRemainderMs -= p_elapsedMs;
			p_elapsedMs = m_stepRemainderMs;
			continue;
		}

		p_elapsedMs = ResolveWallCollisions(p_elapsedMs, !(m_flags & c_flagNoTrackCollision));
		if (p_elapsedMs != 0) {
			continue;
		}

		if (!recoveredCollision) {
			continue;
		}

		break;
	}

	if (recoveredCollision) {
		m_wallContact = TRUE;
	}

	if (m_contactCount == 0) {
		m_airborneMs += originalElapsedMs;
	}
	else {
		m_airborneMs = 0;
	}

	m_physicsEntity.GetPosition(&position);

	if (m_skidSound != NULL) {
		m_skidSound->SetPosition(&position);
		m_skidSound->SetVelocity(m_velocity);

		if (m_flags & c_flagPowerslide) {
			m_skidSound->SetFrequencyScale((m_powerslideFactor * 0.5f + 1.4f) - ((0.17f - m_forwardSpeed) * 4.0f));
		}
		else {
			m_skidSound->SetFrequencyScale(1.4f - ((0.17f - m_forwardSpeed) * 4.0f));
		}
	}

	if (m_spinSound != NULL) {
		m_spinSound->SetPosition(&position);
	}

	UpdateVisualBank(originalElapsedMs);
}

// FUNCTION: LEGORACERS 0x004452b0
void RacerCarBody::UpdateVisualBank(LegoS32 p_elapsedMs)
{
	LegoFloat targetAngle;
	LegoFloat minTargetAngle;

	if (m_flags & c_flagSliding) {
		targetAngle = -m_slideBankAngle;
	}
	else if (m_flags & c_flagPowerslide) {
		if (m_turnRadius <= -g_minTurnRadius || m_turnRadius >= g_minTurnRadius) {
			targetAngle = m_turnRadius;
			targetAngle = 1.0f / targetAngle;
			targetAngle = -targetAngle;
			targetAngle *= g_minTurnRadius;
			targetAngle *= m_powerslideFactor;

			LegoFloat speedScale = m_speed;
			speedScale *= 1000.0f;
			speedScale /= m_maxSpeed;
			targetAngle *= speedScale;

			if (targetAngle > g_maxVisualBankAngle) {
				targetAngle = g_maxVisualBankAngle;
			}
			else {
				minTargetAngle = -g_maxVisualBankAngle;
				if (targetAngle < minTargetAngle) {
					targetAngle = minTargetAngle;
				}
			}
		}
		else {
			targetAngle = 0.0f;
		}
	}
	else {
		targetAngle = 0.0f;
	}

	if (targetAngle < m_visualBankAngle) {
		m_visualBankAngle -= static_cast<LegoFloat>(p_elapsedMs) * g_visualBankRate;
		if (m_visualBankAngle < targetAngle) {
			m_visualBankAngle = targetAngle;
		}
	}
	else if (targetAngle > m_visualBankAngle) {
		m_visualBankAngle += static_cast<LegoFloat>(p_elapsedMs) * g_visualBankRate;
		if (m_visualBankAngle > targetAngle) {
			m_visualBankAngle = targetAngle;
		}
	}

	LegoFloat angleMagnitude = m_visualBankAngle;
	if (angleMagnitude < 0.0f) {
		angleMagnitude = -angleMagnitude;
	}

	if (angleMagnitude != 0.0f) {
		GolVec3 position;
		GolVec3 right;
		GolVec3 forward;
		GolVec3 rotatedForward;

		m_physicsEntity.GetAxes(&right, &forward);
		m_physicsEntity.GetPosition(&position);

		LegoFloat offset = static_cast<LegoFloat>(tan(angleMagnitude)) * (m_trackWidth * 0.5f);
		GolMath::RotateAboutAxis(&forward, &rotatedForward, &right, m_visualBankAngle);
		position.m_z += offset;
		m_carEntity->SetDirectionUp(right, rotatedForward);
		m_carEntity->SetPosition(position);
	}
	else {
		GolOrientedEntity* entity = m_carEntity;
		entity->CopyOrientationFrom(m_physicsEntity);
		entity->CopyPositionFrom(m_physicsEntity);
	}
}

// FUNCTION: LEGORACERS 0x00445500
void RacerCarBody::AccumulateForces()
{
	LegoFloat steeringAmount = 0.0f;
	GolVec3 force;

	LegoFloat baseForce = -m_gravity;
	baseForce *= m_massScale;
	LegoU8 flags = static_cast<LegoU8>(m_flags);
	m_yawRate = 0.0f;
	m_gravityForce = baseForce;

	if (flags & c_flagSteering) {
		GolVec2 right;
		right.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
		right.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
		steeringAmount = right.m_x;
		LegoFloat steeringY = right.m_y;
		LegoFloat steeringZ = m_velocityDirection.m_z * m_physicsEntity.GetOrientation().m_rows[0].m_z;
		steeringY = GOL_MUL(steeringY, m_velocityDirection.m_y);
		steeringY += steeringZ;
		steeringAmount *= m_velocityDirection.m_x;
		steeringAmount += steeringY;
		if (steeringAmount <= 0.0f) {
			StopSteering();
		}
	}

	if (m_contactCount == 0) {
		force.Clear();
		force.m_z = GOL_MUL(m_gravityForce, g_gravityForceScale);
		AddForce(&force);

		LegoFloat scale = m_thrust * m_massScale;
		force.m_x = m_facingDirection.m_x * scale;
		force.m_y = m_facingDirection.m_y;
		force.m_y *= scale;
		force.m_z = m_facingDirection.m_z;
		force.m_z *= scale;
		LegoFloat forwardLimit = -m_gravityForce;
		if (force.m_z > forwardLimit) {
			force.m_z = forwardLimit;
		}
		AddForce(&force);

		if (m_turnRadius != 0.0f && !(m_flags & c_flagYawImpulse)) {
			ApplyYawImpulse(m_forwardSpeed / m_turnRadius, 200);
		}
	}
	else {
		LegoFloat averageSupportThreshold = GetAverageSupportThreshold();
		LegoFloat averageFriction = GetAverageFriction();
		LegoFloat supportX = m_supportForce.m_x;
		LegoFloat supportY = m_supportForce.m_y;
		LegoFloat supportZ = m_supportForce.m_z;
		LegoFloat forceMagnitude =
			static_cast<LegoFloat>(sqrt(supportZ * supportZ + supportY * supportY + supportX * supportX));
		LegoFloat forceThreshold = m_gravity;
		forceThreshold *= m_massScale;
		forceThreshold *= averageSupportThreshold;
		if (forceMagnitude > forceThreshold) {
			AddForce(&m_supportForce);
		}

		if (m_flags & c_flagSliding) {
			WheelProbe* entry = m_wheelProbes;
			GolVec3* axlePoint = &m_frontAxleMid;
			for (LegoU32 i = 0; i < 2; i++, axlePoint++) {
				if (entry->m_flags & 1) {
					if (m_contactCount < 1) {
						AddForceAtPoint(&entry->m_contactForce, axlePoint);
					}

					CancelAngularMomentum(&m_supportNormal, &m_frontAxleMid + (i == 0));
				}
				entry++;
			}
		}
		else if (m_rollImpulseMs == 0 && m_pitchImpulseMs == 0) {
			WheelProbe* entry = m_wheelProbes;
			for (LegoS32 i = 0; i < sizeOfArray(m_wheelProbes); i++) {
				if (entry->m_flags & 1) {
					if (m_contactCount < 3) {
						AddForceAtPoint(&entry->m_contactForce, &entry->m_wheelPosition);
					}

					CancelAngularMomentum(&m_supportNormal, &m_wheelProbes[g_wheelDiagonalIndices[i]].m_wheelPosition);
				}
				entry++;
			}
		}

		LegoFloat contactScale;
		if (!(m_flags & (c_flagSteering | c_flagSpinning))) {
			contactScale = 1.0f;
		}
		else {
			LegoFloat scale = m_gravity;
			scale *= m_massScale;
			scale *= averageFriction;
			scale *= m_slipRatio;
			scale = -scale;
			force.m_x = m_velocityDirection.m_x * scale;
			force.m_y = m_velocityDirection.m_y;
			force.m_y *= scale;
			force.m_z = m_velocityDirection.m_z;
			force.m_z *= scale;
			AddForce(&force);
			contactScale = 1.0f - m_slipRatio;
		}

		if (!(m_flags & c_flagSpinning) && !(m_flags & c_flagYawImpulse)) {
			LegoFloat scale = m_mass * -0.0099999998f;
			scale *= contactScale;
			force.m_x = m_lateralVelocity.m_x * scale;
			force.m_y = m_lateralVelocity.m_y;
			force.m_y *= scale;
			force.m_z = m_lateralVelocity.m_z;
			force.m_z *= scale;
			AddForce(&force);

			if (m_thrust != 0.0f) {
				scale = m_thrust;
				scale *= m_massScale;
				if (m_contactCount >= 3 && !(m_flags & c_flagSteering)) {
					GolVec3 right;
					right.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
					right.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
					right.m_z = m_physicsEntity.GetOrientation().m_rows[0].m_z;
					force.m_x = right.m_x * scale;
					force.m_y = right.m_y;
					force.m_y *= scale;
					force.m_z = right.m_z;
					force.m_z *= scale;
				}
				else {
					force.m_x = m_facingDirection.m_x * scale;
					force.m_y = m_facingDirection.m_y;
					force.m_y *= scale;
					force.m_z = m_facingDirection.m_z;
					force.m_z *= scale;
				}
				AddForce(&force);
			}
			else {
				scale = m_mass * -0.001f;
				force.m_x = m_forwardVelocity.m_x * scale;
				force.m_y = m_forwardVelocity.m_y;
				force.m_y *= scale;
				force.m_z = m_forwardVelocity.m_z;
				force.m_z *= scale;
				AddForce(&force);
			}

			if (m_turnRadius != 0.0f) {
				force.m_x = -m_facingDirection.m_y;
				force.m_y = m_facingDirection.m_x;
				force.m_z = 0.0f;
				GolMath::NormalizeVector3(force, &force);

				scale = m_mass;
				scale *= m_forwardSpeed;
				scale *= m_forwardSpeed;
				scale /= m_turnRadius;
				m_centripetalForce = scale;
				force.m_x = force.m_x * scale;
				LegoFloat scaledY = force.m_y;
				scaledY *= scale;
				force.m_y = scaledY;
				LegoFloat scaledZ = force.m_z;
				scaledZ *= scale;
				force.m_z = scaledZ;
				AddForce(&force);

				if (m_flags & c_flagSteering) {
					if (steeringAmount >= m_steeringAlignmentMin) {
						scale = m_forwardSpeed / m_turnRadius;
						m_yawRate = scale;
						steeringAmount = m_steeringGain;
						steeringAmount *= scale;
					}
					else {
						steeringAmount = 0.0f;
					}
				}
				else {
					if (m_forwardSpeed < g_slowSpeedThreshold && m_forwardSpeed > g_minMovingSpeed) {
						LegoFloat turnRadius = m_turnRadius;
						scale = g_slowSpeedThreshold / turnRadius;
					}
					else {
						scale = m_forwardSpeed / m_turnRadius;
					}

					m_yawRate = scale;
					steeringAmount = scale;
				}
				ApplyYawImpulse(steeringAmount, 200);
			}
		}
		else {
			LegoFloat scale = m_mass * -0.0020000001f;
			scale *= contactScale;
			force.m_x = m_lateralVelocity.m_x * scale;
			force.m_y = m_lateralVelocity.m_y;
			force.m_y *= scale;
			force.m_z = m_lateralVelocity.m_z;
			force.m_z *= scale;
			AddForce(&force);
		}
	}

	if (!(m_flags & (c_flagSliding | c_flagSpinOut))) {
		LegoFloat sumZ = 0.0f;
		LegoFloat sumY = 0.0f;
		LegoFloat sumX = 0.0f;
		WheelProbe* entry = m_wheelProbes;
		while (entry < &m_wheelProbes[sizeOfArray(m_wheelProbes)]) {
			GolVec3& surfaceForce = entry->m_surfaceForce;
			sumX += surfaceForce.m_x;
			sumY += surfaceForce.m_y;
			sumZ += surfaceForce.m_z;
			entry++;
		}

		LegoFloat scale = m_massScale;
		scale *= g_wheelAverageScale;
		force.m_x = sumX * scale;
		force.m_y = sumY;
		force.m_y *= scale;
		force.m_z = sumZ;
		force.m_z *= scale;
		AddForce(&force);
	}

	LegoFloat drag = 0.0f;
	if (!(m_flags & c_flagSliding)) {
		WheelProbe* entry = m_wheelProbes;
		while (entry < &m_wheelProbes[sizeOfArray(m_wheelProbes)]) {
			drag += entry->m_rollingResistance;
			entry++;
		}
		drag *= g_wheelAverageScale;
	}
	drag += m_dragCoefficient;
	drag *= m_speed;
	drag = -drag;
	GolVec3& velocity = m_velocity;
	force.m_x = velocity.m_x * drag;
	force.m_y = velocity.m_y;
	force.m_y *= drag;
	force.m_z = velocity.m_z;
	force.m_z *= drag;
	AddForce(&force);

	if (m_flags & c_flagExternalForce0) {
		AddForce(&m_externalForce0);
	}

	if (m_flags & c_flagExternalForce1) {
		AddForce(&m_externalForce1);
	}
}

// FUNCTION: LEGORACERS 0x00445bb0
void RacerCarBody::ApplyPitchImpulse(LegoFloat p_rate, LegoU32 p_durationMs)
{
	if (m_rollImpulseMs) {
		return;
	}

	m_pitchImpulseMs = p_durationMs;

	const GolMatrix34& transform = m_physicsEntity.GetTransform();
	GolVec3 direction;
	direction.m_x = transform.m_m[1][0];
	direction.m_y = transform.m_m[1][1];
	direction.m_z = transform.m_m[1][2];
	CancelAngularMomentumAlong(&direction);

	direction.m_x *= p_rate;
	direction.m_y *= p_rate;
	direction.m_z *= p_rate;
	AddAngularImpulse(&direction);
}

// FUNCTION: LEGORACERS 0x00445c30
void RacerCarBody::ApplyYawImpulse(LegoFloat p_rate, LegoU32 p_durationMs)
{
	m_yawImpulseMs = p_durationMs;

	const GolMatrix34& transform = m_physicsEntity.GetTransform();
	GolVec3 direction;
	direction.m_x = transform.m_m[2][0];
	direction.m_y = transform.m_m[2][1];
	direction.m_z = transform.m_m[2][2];
	CancelAngularMomentumAlong(&direction);

	direction.m_x *= p_rate;
	direction.m_y *= p_rate;
	direction.m_z *= p_rate;
	AddAngularImpulse(&direction);
}

// FUNCTION: LEGORACERS 0x00445cb0
LegoFloat RacerPhysics::ComputeMinTurnRadius()
{
	LegoFloat scale = GetAverageLateralGrip();
	scale *= m_gravity * m_massScale;

	if (scale == 0.0f) {
		if (m_contactCount == 0) {
			return g_fallbackTurnRadius;
		}

		return g_maxTurnRadius;
	}

	LegoFloat value = m_forwardSpeed;
	LegoFloat valueSquared = value * value;
	return valueSquared * m_mass / scale;
}

// FUNCTION: LEGORACERS 0x00445d10
void RacerCarBody::LimitUprightTilt()
{
	GolVec3 forward;
	GolVec3 axis;
	GolVec3 right;

	m_physicsEntity.GetAxes(&right, &forward);
	if (forward.m_z < g_uprightTiltMinCosine) {
		axis.m_x = forward.m_y;
		axis.m_y = -forward.m_x;
		axis.m_z = 0.0f;
		GolMath::NormalizeVector3(axis, &axis);

		LegoFloat sine;
		LegoFloat cosine;
		GolMath::SinCos(g_uprightTiltMaxAngle, &sine, &cosine);

		forward.m_x = -(sine * axis.m_y);
		forward.m_y = sine * axis.m_x;
		forward.m_z = cosine;
		m_physicsEntity.SetUpDirection(forward, right);
	}
}

// FUNCTION: LEGORACERS 0x00445dc0
void RacerCarBody::UpdateWheelContacts(LegoS32 p_elapsedMs)
{

	GolVec3 collisionNormal;
	LegoU32 flags = m_flags;
	if (flags & c_flagAtRest) {
		if (m_velocity.m_x == 0.0f && m_velocity.m_y == 0.0f && m_velocity.m_z == 0.0f &&
			m_angularVelocity.m_x == 0.0f && m_angularVelocity.m_y == 0.0f && m_angularVelocity.m_z == 0.0f) {
			return;
		}

		m_flags = flags & ~c_flagAtRest;
	}

	WheelProbe* probesEnd = &m_wheelProbes[sizeOfArray(m_wheelProbes)];
	AgePlaneCache();

	LegoU32 previousContactCount = m_contactCount;

	GolVec3 position;
	m_physicsEntity.GetPosition(&position);

	LegoFloat verticalOffset = -(position.m_z - m_savedPosition.m_z);
	if (verticalOffset < 0.0f) {
		verticalOffset = 0.0f;
	}

	LegoFloat sweepHeight = m_carEntity->GetBoundsRadius() + verticalOffset;
	LegoFloat sweepDistance;
	LegoBool32 resetFromAir;
	if (m_contactCount != 0 && !(m_flags & c_flagSpinOut)) {
		sweepDistance = static_cast<LegoFloat>(p_elapsedMs) * g_wheelSupportSweepScale;
		resetFromAir = FALSE;
	}
	else {
		sweepDistance = 0.0f;
		resetFromAir = TRUE;
	}

	m_contactCount = 0;
	ComputeWheelPositions();

	WheelProbe* entry;
	for (entry = m_wheelProbes; entry < probesEnd; entry++) {
		entry->m_contactForce.m_z = 0.0f;
		entry->m_contactForce.m_y = 0.0f;
		entry->m_contactForce.m_x = 0.0f;
		entry->m_hitDistanceSquared = -FLT_MAX;
		entry->m_flags &= ~(WheelProbe::c_flagContact | WheelProbe::c_flagHit);
	}

	LegoFloat& bestDistance = *(LegoFloat*) &p_elapsedMs;
	bestDistance = -FLT_MAX;
	WheelProbe* selectedEntry = NULL;
	GolBoundingVolume::HitTriangle* eventContext = &g_carBodyHitTriangle;
	GolBoundingVolume::HitTriangle* collisionContext = eventContext;

	for (LegoU32 resourceIndex = 1; resourceIndex < m_collisionWorldCount; resourceIndex++) {
		GolBoundedEntity* resource = m_collisionWorlds[resourceIndex];
		ComputeWheelRaysLocal(resource, sweepHeight, sweepDistance);

		WheelProbe* probe = m_wheelProbes;
		if (probe < probesEnd) {
			GolVec3* rayEnd = &probe->m_rayEnd;
			do {
				if (probe->m_flags & WheelProbe::c_flagHit) {
					probe++;
					rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
					continue;
				}
				{
					GolVec3 hitPoint;
					if (resource->IntersectSegment(
							&probe->m_rayStart,
							rayEnd,
							collisionContext,
							&hitPoint,
							&probe->m_hitRecord,
							NULL
						)) {
						probe->m_flags |= WheelProbe::c_flagHit;
						resource->LocalToWorld(hitPoint, &probe->m_hitPoint);

						collisionNormal = eventContext->m_normal;
						resource->RotateToWorld(collisionNormal, &probe->m_contactForce);

						probe->m_hitDistanceSquared = hitPoint.DistanceSquaredTo(*rayEnd);

						if (probe->m_hitDistanceSquared > bestDistance) {
							selectedEntry = probe;
							bestDistance = probe->m_hitDistanceSquared;
						}
					}
				}
				probe++;
				rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
			} while (probe < probesEnd);
		}
	}

	entry = m_wheelProbes;
	GolBoundedEntity* trackWorld = m_collisionWorlds[0];
	if (entry < probesEnd) {
		GolVec3* trackRayEnd = &entry->m_rayEnd;
		GolVec3* trackHitPoint = &entry->m_hitPoint;
		RaceEventRecord** trackHitRecord = &entry->m_hitRecord;
		GolVec3* trackRayStart = &entry->m_rayStart;
		GolVec3** rayEndCursor = &trackRayEnd;
		do {
			if (entry->m_flags & WheelProbe::c_flagHit) {
				trackHitRecord = (RaceEventRecord**) ((char*) trackHitRecord + sizeof(WheelProbe));
				entry++;
				trackRayStart = (GolVec3*) ((char*) trackRayStart + sizeof(WheelProbe));
				trackHitPoint = (GolVec3*) ((char*) trackHitPoint + sizeof(WheelProbe));
				trackRayEnd = (GolVec3*) ((char*) trackRayEnd + sizeof(WheelProbe));

				continue;
			}

			trackRayStart->m_x = entry->m_wheelPosition.m_x;
			trackRayStart->m_y = entry->m_wheelPosition.m_y;
			trackRayStart->m_z = sweepHeight + entry->m_wheelPosition.m_z;
			trackRayEnd->m_x = entry->m_wheelPosition.m_x;
			trackRayEnd->m_y = entry->m_wheelPosition.m_y;
			trackRayEnd->m_z = entry->m_wheelPosition.m_z - sweepDistance;

			if (!TestCachedPlanes(entry)) {
				if (trackWorld->IntersectSegment(
						trackRayStart,
						trackRayEnd,
						collisionContext,
						trackHitPoint,
						trackHitRecord,
						NULL
					)) {
					entry->m_cachedPlane = CachePlane(eventContext, *trackHitRecord);
				}
				else {
					goto afterHitTest;
				}
			}

			entry->m_contactForce.m_x = entry->m_cachedPlane->m_plane.m_normal.m_x;
			entry->m_contactForce.m_y = entry->m_cachedPlane->m_plane.m_normal.m_y;
			entry->m_contactForce.m_z = entry->m_cachedPlane->m_plane.m_normal.m_z;
			entry->m_hitDistanceSquared = trackHitPoint->DistanceSquaredTo(*trackRayEnd);

			if (entry->m_hitDistanceSquared > bestDistance) {
				selectedEntry = entry;
				bestDistance = entry->m_hitDistanceSquared;
			}

			entry->m_flags |= WheelProbe::c_flagHit;
		afterHitTest:
			entry++;
			trackRayStart = (GolVec3*) ((char*) trackRayStart + sizeof(WheelProbe));
			trackHitRecord = (RaceEventRecord**) ((char*) trackHitRecord + sizeof(WheelProbe));
			trackHitPoint = (GolVec3*) ((char*) trackHitPoint + sizeof(WheelProbe));
			trackRayEnd = (GolVec3*) ((char*) trackRayEnd + sizeof(WheelProbe));
		} while (entry < probesEnd);
	}

	if (selectedEntry == NULL) {
		if (previousContactCount == 0) {
			return;
		}

		m_velocity.m_z -= g_airborneDropStep;
		return;
	}

	LegoFloat contactLimit = static_cast<LegoFloat>(sqrt(bestDistance)) - g_wheelContactPadding;
	if (contactLimit < 0.0f) {
		contactLimit = 0.0f;
	}

	LegoFloat contactLimitSquared = ((((contactLimit * contactLimit))));
	GolVec3& sn = m_supportNormal;
	m_supportNormal.m_z = 0.0f;
	m_supportNormal.m_y = 0.0f;
	m_supportNormal.m_x = 0.0f;

	for (entry = m_wheelProbes; entry < probesEnd; entry++) {
		if (entry->m_hitDistanceSquared >= contactLimitSquared) {
			LegoFloat ny = sn.m_y;
			LegoFloat nz = sn.m_z;
			sn.m_x += entry->m_contactForce.m_x;
			sn.m_y = ny + entry->m_contactForce.m_y;
			sn.m_z = nz + entry->m_contactForce.m_z;
			entry->m_flags |= WheelProbe::c_flagContact;
			m_contactCount++;
		}
		else {
			entry->m_contactForce.m_z = 0.0f;
			entry->m_contactForce.m_y = 0.0f;
			entry->m_contactForce.m_x = 0.0f;
			entry->m_flags &= ~WheelProbe::c_flagContact;
		}
	}

	SnapToContacts(selectedEntry);

	if (m_contactCount >= 3) {
		const GolMatrix34& transform = m_physicsEntity.GetTransform();
		sn.m_x = transform.m_orientation.m_rows[2].m_x;
		sn.m_y = transform.m_orientation.m_rows[2].m_y;
		sn.m_z = transform.m_orientation.m_rows[2].m_z;

		for (entry = m_wheelProbes; entry < probesEnd; entry++) {
			entry->m_flags |= WheelProbe::c_flagContact;
		}

		m_contactCount = 4;
	}
	else {
		GolMath::NormalizeVector3(sn, &sn);
	}

	if (resetFromAir) {
		if (m_airborneMs > 400) {
			LegoFloat dot = DotVectors(m_velocity, sn);
			if (dot < 0.0f) {
				if (dot < -g_landingBounceThreshold) {
					LegoFloat bounceScale = g_landingBounceScaleFourWheel;
					LegoFloat scaled = dot * bounceScale;
					m_velocity.m_z -= scaled;
					m_contactCount = 0;

					for (entry = m_wheelProbes; entry < probesEnd; entry++) {
						entry->m_flags &= ~WheelProbe::c_flagContact;
					}
					return;
				}

				m_velocity.m_z -= dot;
			}
		}
	}

	LegoS32 contactSlots = m_contactCount + 8;
	LegoFloat responseScale = m_gravityForce * m_supportNormal.m_z;
	LegoFloat normalX = m_supportNormal.m_x;
	LegoFloat normalY = m_supportNormal.m_y;
	LegoFloat normalZ = m_supportNormal.m_z;
	m_supportForce.m_x = -(normalX * responseScale);
	m_supportForce.m_y = -(normalY * responseScale);
	m_supportForce.m_z = m_gravityForce - normalZ * responseScale;
	LegoFloat negInv = -(1.0f / static_cast<LegoFloat>(contactSlots));
	g_carBodyContactForce.m_x = 0.0f;
	g_carBodyContactForce.m_y = 0.0f;
	LegoFloat gravityNow = m_gravityForce;
	g_carBodyContactForce.m_z = gravityNow * negInv;

	for (entry = m_wheelProbes; entry < probesEnd; entry++) {
		if (entry->m_flags & WheelProbe::c_flagContact) {
			entry->m_contactForce = g_carBodyContactForce;
		}
	}
}

// FUNCTION: LEGORACERS 0x004464a0
void RacerCarBody::UpdateSlideBank(LegoS32 p_elapsedMs)
{
	if (m_slideLift < m_slideLiftTarget) {
		LegoFloat delta = m_slideLiftRate;
		LegoFloat elapsed = static_cast<LegoFloat>(p_elapsedMs);
		delta *= elapsed;
		delta *= 0.001f;
		m_slideLift += delta;
		if (m_slideLift > m_slideLiftTarget) {
			m_slideLift = m_slideLiftTarget;
		}
	}
	else if (m_slideLift > m_slideLiftTarget) {
		LegoFloat delta = m_slideLiftRate;
		LegoFloat elapsed = static_cast<LegoFloat>(p_elapsedMs);
		delta *= elapsed;
		delta *= 0.001f;
		m_slideLift -= delta;
		if (m_slideLift < m_slideLiftTarget) {
			m_slideLift = m_slideLiftTarget;
		}
	}

	if (m_slideBankAngle < m_slideBankTarget) {
		m_slideBankAngle += static_cast<LegoFloat>(p_elapsedMs) * g_slideBankRate;
		if (m_slideBankAngle > m_slideBankTarget) {
			m_slideBankAngle = m_slideBankTarget;
		}
	}
	else if (m_slideBankAngle > m_slideBankTarget) {
		m_slideBankAngle -= static_cast<LegoFloat>(p_elapsedMs) * g_slideBankRate;
		if (m_slideBankAngle < m_slideBankTarget) {
			m_slideBankAngle = m_slideBankTarget;
		}
	}
}

// FUNCTION: LEGORACERS 0x004465c0
void RacerCarBody::UpdateSlideContacts(LegoU32 p_elapsedMs)
{
	GolVec3 hitPoint;
	RaceEventRecord* hitRecord;
	GolVec3 direction;
	GolVec3 up;
	LegoU32 entryIndex;
	LegoU32 axleIndex;
	GolVec3* currentHitPoint;
	GolVec3* rayEnd;
	GolVec3* rayStart;
	GolVec3 collisionNormal;

	LegoU32 flags = m_flags;
	if (flags & c_flagAtRest) {
		if (m_velocity.m_x == 0.0f && m_velocity.m_y == 0.0f && m_velocity.m_z == 0.0f &&
			m_angularVelocity.m_x == 0.0f && m_angularVelocity.m_y == 0.0f && m_angularVelocity.m_z == 0.0f) {
			return;
		}

		m_flags = flags & ~c_flagAtRest;
	}

	AgePlaneCache();

	LegoFloat elapsedMs = static_cast<LegoFloat>(static_cast<LegoS32>(p_elapsedMs));
	ComputeWheelPositions();

	LegoFloat average = m_wheelProbes[0].m_wheelPosition.m_x;
	average += m_wheelProbes[1].m_wheelPosition.m_x;
	m_frontAxleMid.m_x = average * 0.5f;
	average = m_wheelProbes[0].m_wheelPosition.m_y;
	average += m_wheelProbes[1].m_wheelPosition.m_y;
	m_frontAxleMid.m_y = average * 0.5f;
	average = m_wheelProbes[0].m_wheelPosition.m_z;
	average += m_wheelProbes[1].m_wheelPosition.m_z;
	m_frontAxleMid.m_z = average * 0.5f;
	average = m_wheelProbes[3].m_wheelPosition.m_x;
	average += m_wheelProbes[2].m_wheelPosition.m_x;
	m_rearAxleMid.m_x = average * 0.5f;
	average = m_wheelProbes[2].m_wheelPosition.m_y;
	average += m_wheelProbes[3].m_wheelPosition.m_y;
	m_rearAxleMid.m_y = average * 0.5f;
	average = m_wheelProbes[2].m_wheelPosition.m_z;
	average += m_wheelProbes[3].m_wheelPosition.m_z;
	m_rearAxleMid.m_z = average * 0.5f;

	LegoU32 previousContactCount = m_contactCount;
	GolVec3 position;
	m_physicsEntity.GetPosition(&position);

	LegoFloat verticalOffset = -(position.m_z - m_savedPosition.m_z);
	if (verticalOffset < 0.0f) {
		verticalOffset = 0.0f;
	}

	LegoFloat sweepHeight = m_carEntity->GetBoundsRadius() + verticalOffset;
	LegoBool32 resetFromAir;
	LegoFloat sweepDistance;
	if (m_contactCount != 0) {
		sweepDistance = elapsedMs * g_slideSweepScale;
		resetFromAir = FALSE;
	}
	else {
		sweepDistance = 0.0f;
		resetFromAir = TRUE;
	}
	sweepDistance += m_slideLift;

	WheelProbe* entry;
	m_contactCount = 0;
	WheelProbe* selectedEntry = NULL;
	LegoU32 selectedIndex = 0;
	WheelProbe* probes = m_wheelProbes;
	entry = probes;

	for (axleIndex = 0; axleIndex < sizeOfArray(m_axleMidpoints); axleIndex++) {
		GolVec3* sweepCenter = &m_axleMidpoints[axleIndex];
		WheelProbe& probe = probes[axleIndex];
		GolVec3& sweepStart = probes[axleIndex].m_rayStart;
		sweepStart.m_x = sweepCenter->m_x;
		sweepStart.m_y = sweepCenter->m_y;
		sweepStart.m_z = sweepCenter->m_z + sweepHeight;
		probes[axleIndex].m_rayEnd.m_x = sweepCenter->m_x;
		probes[axleIndex].m_rayEnd.m_y = sweepCenter->m_y;
		probes[axleIndex].m_rayEnd.m_z = sweepCenter->m_z - sweepDistance;
		probe.m_contactForce.m_z = 0.0f;
		probe.m_flags &= ~(WheelProbe::c_flagContact | WheelProbe::c_flagHit);
		probe.m_contactForce.m_y = 0.0f;
		entry->m_contactForce.m_x = 0.0f;
		probe.m_hitDistanceSquared = -FLT_MAX;
		entry++;
	}

	LegoFloat bestDistance = -FLT_MAX;
	GolBoundingVolume::HitTriangle* eventContext = &g_carBodyHitTriangle;
	GolBoundingVolume::HitTriangle* collisionContext = eventContext;

	for (LegoU32 resourceIndex = 1; resourceIndex < m_collisionWorldCount; resourceIndex++) {
		GolBoundedEntity* resource = m_collisionWorlds[resourceIndex];

		entryIndex = 0;
		entry = m_wheelProbes;
		currentHitPoint = &entry->m_hitPoint;
		rayEnd = &entry->m_rayEnd;
		rayStart = &entry->m_rayStart;
		do {
			if (entry->m_flags & WheelProbe::c_flagHit) {
				goto nextProbe;
			}
			{
				GolVec3 start;
				resource->WorldToLocal(*rayStart, &start);
				resource->WorldToLocal(*rayEnd, &position);

				if (!resource->IntersectSegment(&start, &position, collisionContext, &hitPoint, &hitRecord, NULL)) {
					entry++;
					rayStart = (GolVec3*) ((char*) rayStart + sizeof(WheelProbe));
					rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
					currentHitPoint = (GolVec3*) ((char*) currentHitPoint + sizeof(WheelProbe));
					continue;
				}

				entry->m_flags |= WheelProbe::c_flagHit;
				resource->LocalToWorld(hitPoint, currentHitPoint);

				collisionNormal = eventContext->m_normal;
				resource->RotateToWorld(collisionNormal, &entry->m_contactForce);

				if (entryIndex == 0) {
					m_wheelProbes[0].m_hitRecord = hitRecord;
					m_wheelProbes[1].m_hitRecord = hitRecord;
				}
				else {
					m_wheelProbes[2].m_hitRecord = hitRecord;
					m_wheelProbes[3].m_hitRecord = hitRecord;
				}

				entry->m_hitDistanceSquared = hitPoint.DistanceSquaredTo(position);

				if (entry->m_hitDistanceSquared > bestDistance) {
					selectedEntry = entry;
					selectedIndex = entryIndex;
					bestDistance = entry->m_hitDistanceSquared;
				}
			}
		nextProbe:
			entry++;
			rayStart = (GolVec3*) ((char*) rayStart + sizeof(WheelProbe));
			rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
			currentHitPoint = (GolVec3*) ((char*) currentHitPoint + sizeof(WheelProbe));
		} while (++entryIndex < sizeOfArray(m_axleMidpoints));
	}

	GolBoundedEntity* trackWorld = m_collisionWorlds[0];
	entryIndex = 0;
	entry = m_wheelProbes;
	rayEnd = &entry->m_rayEnd;
	currentHitPoint = &entry->m_hitPoint;
	rayStart = &entry->m_rayStart;
	do {
		if (!(entry->m_flags & WheelProbe::c_flagHit)) {
			if (!TestCachedPlanes(entry)) {
				if (!trackWorld
						 ->IntersectSegment(rayStart, rayEnd, collisionContext, currentHitPoint, &hitRecord, NULL)) {
					entry++;
					rayStart = (GolVec3*) ((char*) rayStart + sizeof(WheelProbe));
					currentHitPoint = (GolVec3*) ((char*) currentHitPoint + sizeof(WheelProbe));
					rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
					continue;
				}

				entry->m_cachedPlane = CachePlane(eventContext, hitRecord);

				if (entryIndex == 0) {
					m_wheelProbes[0].m_hitRecord = hitRecord;
					m_wheelProbes[1].m_hitRecord = hitRecord;
				}
				else {
					m_wheelProbes[2].m_hitRecord = hitRecord;
					m_wheelProbes[3].m_hitRecord = hitRecord;
				}
			}

			entry->m_contactForce.m_x = entry->m_cachedPlane->m_plane.m_normal.m_x;
			entry->m_contactForce.m_y = entry->m_cachedPlane->m_plane.m_normal.m_y;
			entry->m_contactForce.m_z = entry->m_cachedPlane->m_plane.m_normal.m_z;

			entry->m_hitDistanceSquared = currentHitPoint->DistanceSquaredTo(*rayEnd);

			if (entry->m_hitDistanceSquared > bestDistance) {
				bestDistance = entry->m_hitDistanceSquared;
				selectedEntry = entry;
				selectedIndex = entryIndex;
			}

			entry->m_flags |= WheelProbe::c_flagHit;
		}
		entry++;
		rayStart = (GolVec3*) ((char*) rayStart + sizeof(WheelProbe));
		currentHitPoint = (GolVec3*) ((char*) currentHitPoint + sizeof(WheelProbe));
		rayEnd = (GolVec3*) ((char*) rayEnd + sizeof(WheelProbe));
	} while (++entryIndex < sizeOfArray(m_axleMidpoints));

	if (selectedEntry == NULL) {
		if (previousContactCount == 0) {
			return;
		}

		m_velocity.m_z -= g_airborneDropStep;
		return;
	}

	LegoFloat contactLimit = static_cast<LegoFloat>(sqrt(bestDistance)) - g_wheelContactPadding;
	if (contactLimit < 0.0f) {
		contactLimit = 0.0f;
	}

	bestDistance = (contactLimit * contactLimit);
	GolVec3& sn = m_supportNormal;
	m_supportNormal.m_z = 0.0f;
	m_supportNormal.m_y = 0.0f;
	m_supportNormal.m_x = 0.0f;
	WheelProbe* entriesEnd = &m_wheelProbes[sizeOfArray(m_axleMidpoints)];

	for (entry = m_wheelProbes; entry < entriesEnd; entry++) {
		if (entry->m_hitDistanceSquared >= bestDistance) {
			LegoFloat ny = sn.m_y;
			LegoFloat nz = sn.m_z;
			sn.m_x += entry->m_contactForce.m_x;
			sn.m_y = ny + entry->m_contactForce.m_y;
			sn.m_z = nz + entry->m_contactForce.m_z;
			entry->m_flags |= WheelProbe::c_flagContact;
			m_contactCount++;
		}
		else {
			entry->m_contactForce.m_x = 0.0f;
			entry->m_contactForce.m_y = 0.0f;
			entry->m_contactForce.m_z = 0.0f;
			entry->m_flags &= ~WheelProbe::c_flagContact;
		}
	}

	if (m_contactCount >= 2) {
		direction.m_x = m_wheelProbes[0].m_hitPoint.m_x - m_wheelProbes[1].m_hitPoint.m_x;
		direction.m_y = m_wheelProbes[0].m_hitPoint.m_y - m_wheelProbes[1].m_hitPoint.m_y;
		direction.m_z = m_wheelProbes[0].m_hitPoint.m_z - m_wheelProbes[1].m_hitPoint.m_z;

		GolOrientedEntity* orientationEntity = &m_physicsEntity;
		const GolMatrix34& transform = orientationEntity->GetTransform();
		up.m_x = transform.m_m[2][0];
		up.m_y = transform.m_m[2][1];
		up.m_z = transform.m_m[2][2];
		orientationEntity->SetDirectionUp(direction, up);

		sn.m_x = transform.m_m[2][0];
		sn.m_y = transform.m_m[2][1];
		sn.m_z = transform.m_m[2][2];
	}
	else {
		GolMath::NormalizeVector3(sn, &sn);
	}

	GolVec3* selectedCenter = &m_axleMidpoints[selectedIndex];
	GolVec3 delta;
	delta.m_x = selectedEntry->m_hitPoint.m_x - selectedCenter->m_x;
	delta.m_y = selectedEntry->m_hitPoint.m_y - selectedCenter->m_y;
	delta.m_z = selectedEntry->m_hitPoint.m_z - selectedCenter->m_z + m_slideLift;

	{
		GolVec3 newPosition;
		GolOrientedEntity* physicsEntity = &m_physicsEntity;
		physicsEntity->GetPosition(&newPosition);
		newPosition.m_x += delta.m_x;
		newPosition.m_y += delta.m_y;
		newPosition.m_z += delta.m_z;
		physicsEntity->SetPosition(newPosition);
	}

	m_frontAxleMid.m_x += delta.m_x;
	m_frontAxleMid.m_y += delta.m_y;
	m_frontAxleMid.m_z += delta.m_z;
	m_rearAxleMid.m_x += delta.m_x;
	m_rearAxleMid.m_y += delta.m_y;
	m_rearAxleMid.m_z += delta.m_z;

	if (resetFromAir) {
		LegoFloat dot = GolCameraBase::Dot2(&m_velocity, &sn);
		if (dot < 0.0f) {
			if (dot < -g_landingBounceThreshold) {
				LegoFloat scaled = g_landingBounceScale;
				scaled *= dot;
				m_velocity.m_z -= scaled;
				m_contactCount = 0;

				for (entry = m_wheelProbes; entry < entriesEnd; entry++) {
					entry->m_flags &= ~WheelProbe::c_flagContact;
				}
				return;
			}

			m_velocity.m_z -= dot;
		}
	}

	LegoFloat responseScale = m_gravityForce;
	responseScale *= m_supportNormal.m_z;
	m_supportForce.m_x = -(GOL_MUL(m_supportNormal.m_x, responseScale));
	m_supportForce.m_y = -(GOL_MUL(m_supportNormal.m_y, responseScale));
	LegoFloat nz = m_supportNormal.m_z;
	nz *= responseScale;
	m_supportForce.m_z = m_gravityForce - nz;

	g_carBodyContactForce.m_x = 0.0f;
	g_carBodyContactForce.m_y = 0.0f;
	g_carBodyContactForce.m_z = -(m_gravityForce * 0.5f);

	for (entry = m_wheelProbes; entry < entriesEnd; entry++) {
		if (entry->m_flags & WheelProbe::c_flagContact) {
			entry->m_contactForce = g_carBodyContactForce;
		}
	}
}

// FUNCTION: LEGORACERS 0x00446e60
void RacerCarBody::SetWheelGeometry(GolVec3* p_anchorWheel, LegoFloat p_trackWidth, LegoFloat p_wheelbase)
{
	::memcpy(&m_anchorWheelOffset, p_anchorWheel, sizeof(m_anchorWheelOffset));
	m_trackWidth = p_trackWidth;
	m_wheelbase = p_wheelbase;
	ComputeWheelPositions();
}

// FUNCTION: LEGORACERS 0x00446ea0
void RacerCarBody::SetBodyPoint(LegoU32 p_index, GolVec3* p_point)
{
	GolVec3* source = &m_bodyPointsLocal[p_index];
	*source = *p_point;
	m_physicsEntity.LocalToWorld(*source, &m_bodyPointsWorld[p_index]);
}

// FUNCTION: LEGORACERS 0x00446ef0
void RacerPhysics::SetTurnRadius(LegoFloat p_turnRadius)
{
	if (p_turnRadius > 0.0f) {
		if (p_turnRadius < g_minTurnRadius) {
			m_turnRadius = g_minTurnRadius;
		}
		else if (p_turnRadius <= g_maxTurnRadius) {
			m_turnRadius = p_turnRadius;
		}
		else {
			m_turnRadius = 0.0f;
		}
	}
	else if (p_turnRadius < 0.0f) {
		if (p_turnRadius > -g_minTurnRadius) {
			m_turnRadius = -g_minTurnRadius;
		}
		else if (p_turnRadius >= -g_maxTurnRadius) {
			m_turnRadius = p_turnRadius;
		}
		else {
			m_turnRadius = 0.0f;
		}
	}
	else {
		m_turnRadius = 0.0f;
	}
}

// FUNCTION: LEGORACERS 0x00446fa0
void RacerCarBody::SnapFacingDirection()
{
	m_facingDirection.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
	m_facingDirection.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
	m_facingDirection.m_z = m_physicsEntity.GetOrientation().m_rows[0].m_z;
	UpdateVelocityStats();
}

// FUNCTION: LEGORACERS 0x00446fd0
void RacerCarBody::UpdateFacingDirection(LegoU32 p_elapsedMs)
{
	LegoFloat sine;
	LegoFloat cosine;
	GolVec3 direction;

	direction.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
	direction.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
	direction.m_z = m_physicsEntity.GetOrientation().m_rows[0].m_z;

	if (!m_contactCount || m_forwardSpeed < g_slowSpeedThreshold) {
		RotateFacingToward(p_elapsedMs, &direction);
		return;
	}

	if (m_contactCount <= 2) {
		LegoFloat dot = m_supportNormal.m_z;
		dot *= direction.m_z;
		LegoFloat value = m_supportNormal.m_y;
		value *= direction.m_y;
		dot += value;
		value = direction.m_x;
		value *= m_supportNormal.m_x;
		dot += value;

		GolVec3 mult;
		mult.m_x = dot * m_supportNormal.m_x;
		mult.m_y = m_supportNormal.m_y;
		mult.m_y *= dot;
		mult.m_z = dot * m_supportNormal.m_z;
		direction.m_x -= mult.m_x;
		direction.m_y -= mult.m_y;
		direction.m_z -= mult.m_z;
		GolMath::NormalizeVector3(direction, &direction);
		RotateFacingToward(p_elapsedMs, &direction);
		return;
	}

	if ((m_flags & c_flagSteering) && m_thrust > 0.0f) {
		GolVec3* current = &m_facingDirection;
		LegoFloat dot = m_facingDirection.m_z;
		dot *= direction.m_z;
		LegoFloat value = current->m_y;
		value *= direction.m_y;
		dot += value;
		value = direction.m_x;
		value *= current->m_x;
		dot += value;
		if (dot > 1.0f) {
			dot = 1.0f;
		}

		LegoS32 tableIndex = static_cast<LegoS32>((dot + 1.0f) * -511.5f);
		LegoFloat angle = *(g_arcCosineTable - tableIndex);
		LegoFloat step = m_yawRate;
		LegoFloat elapsed = static_cast<LegoFloat>(static_cast<LegoS32>(p_elapsedMs));
		step *= elapsed;
		if (step > 0.0f) {
			angle += step;
		}
		else {
			angle -= step;
		}

		if (angle > m_facingLagMax) {
			GolVec3 axis;
			value = direction.m_z;
			value *= current->m_y;
			LegoFloat crossValue = current->m_z;
			crossValue *= direction.m_y;
			axis.m_x = value - crossValue;
			value = current->m_z;
			value *= direction.m_x;
			crossValue = direction.m_z;
			crossValue *= current->m_x;
			axis.m_y = value - crossValue;
			value = direction.m_y;
			value *= current->m_x;
			crossValue = current->m_y;
			crossValue *= direction.m_x;
			axis.m_z = value - crossValue;
			GolMath::RotateAboutAxis(&direction, current, &axis, m_facingLagMax);
			GolMath::NormalizeVector3(*current, current);
			return;
		}

		GolMath::SinCos(step, &cosine, &sine);
		value = current->m_x;
		value *= sine;
		LegoFloat crossValue = m_facingDirection.m_y;
		crossValue *= cosine;
		current->m_x = value - crossValue;
		value = m_facingDirection.m_y;
		value *= sine;
		crossValue = current->m_x;
		crossValue *= cosine;
		m_facingDirection.m_y = value + crossValue;
		GolMath::NormalizeVector3(*current, current);
		return;
	}

	RotateFacingToward(p_elapsedMs, &direction);
}

// FUNCTION: LEGORACERS 0x00447230
void RacerCarBody::RotateFacingToward(LegoS32 p_elapsedMs, GolVec3* p_target)
{
	GolVec3* current = &m_facingDirection;
	GolVec3* target = p_target;

	LegoFloat dot = current->m_z;
	dot *= target->m_z;
	LegoFloat value = current->m_y;
	value *= target->m_y;
	dot += value;
	value = target->m_x;
	value *= current->m_x;
	dot += value;

	if (dot > g_facingAlignedDot) {
		current->m_x = target->m_x;
		current->m_y = target->m_y;
		current->m_z = target->m_z;
		return;
	}

	LegoFloat maxStep = static_cast<LegoFloat>(p_elapsedMs);
	maxStep *= g_facingTurnRateScale;
	LegoS32 tableIndex = static_cast<LegoS32>((dot + 1.0f) * -511.5f);
	LegoFloat angle = *(g_arcCosineTable - tableIndex);
	if (maxStep > angle) {
		current->m_x = target->m_x;
		current->m_y = target->m_y;
		current->m_z = target->m_z;
		return;
	}

	GolVec3 axis;
	value = target->m_y;
	value *= current->m_z;
	LegoFloat crossValue = current->m_y;
	crossValue *= target->m_z;
	axis.m_x = value - crossValue;
	value = target->m_z;
	value *= current->m_x;
	crossValue = current->m_z;
	crossValue *= target->m_x;
	axis.m_y = value - crossValue;
	value = current->m_y;
	value *= target->m_x;
	crossValue = target->m_y;
	crossValue *= current->m_x;
	axis.m_z = value - crossValue;
	GolMath::RotateAboutAxis(current, current, &axis, maxStep);
	GolMath::NormalizeVector3(*current, current);
}

// FUNCTION: LEGORACERS 0x00447330
void RacerCarBody::UpdateVelocityStats()
{
	GolVec3* velocity = &m_velocity;

	if (((((((((((((((((m_velocity.m_x)))))))))))))))) == 0.0f && m_velocity.m_y == 0.0f && m_velocity.m_z == 0.0f) {
		m_speed = 0.0f;
		m_velocityDirection.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
		m_velocityDirection.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
		m_velocityDirection.m_z = m_physicsEntity.GetOrientation().m_rows[0].m_z;

		GolVec3* angularVelocity = &m_angularVelocity;
		if (angularVelocity->m_x == 0.0f && angularVelocity->m_y == 0.0f && angularVelocity->m_z == 0.0f) {
			m_flags |= c_flagAtRest;
		}
		else {
			m_flags &= ~c_flagAtRest;
		}
	}
	else {
		LegoFloat velocityX = velocity->m_x;
		LegoFloat velocityY = velocity->m_y;
		LegoFloat velocityZ = velocity->m_z;
		LegoFloat speed =
			static_cast<LegoFloat>(sqrt(velocityZ * velocityZ + velocityY * velocityY + velocityX * velocityX));
		m_speed = speed;
		GolMath::NormalizeVector3(*velocity, &m_velocityDirection);
		m_flags &= ~c_flagAtRest;
	}

	LegoFloat forwardSpeed = velocity->m_z;
	forwardSpeed *= m_facingDirection.m_z;
	LegoFloat contribution = velocity->m_y;
	contribution *= m_facingDirection.m_y;
	forwardSpeed += contribution;
	contribution = velocity->m_x;
	contribution *= m_facingDirection.m_x;
	forwardSpeed += contribution;

	GolVec3* forwardVelocity = &m_forwardVelocity;
	{
		LegoFloat projected = forwardSpeed;
		projected *= m_facingDirection.m_x;
		forwardVelocity->m_x = projected;

		projected = m_facingDirection.m_y;
		projected *= forwardSpeed;
		forwardVelocity->m_y = projected;

		projected = m_facingDirection.m_z;
		projected *= forwardSpeed;
		forwardVelocity->m_z = projected;
	}

	GolVec3 projectedVelocity;
	projectedVelocity.m_x = forwardSpeed;
	projectedVelocity.m_x *= m_facingDirection.m_x;
	projectedVelocity.m_y = m_facingDirection.m_y;
	projectedVelocity.m_y *= forwardSpeed;
	projectedVelocity.m_z = m_facingDirection.m_z;
	projectedVelocity.m_z *= forwardSpeed;

	m_lateralVelocity.m_x = velocity->m_x - projectedVelocity.m_x;
	m_lateralVelocity.m_y = velocity->m_y - projectedVelocity.m_y;
	m_lateralVelocity.m_z = velocity->m_z - projectedVelocity.m_z;
	m_forwardSpeed = forwardSpeed;
}

// FUNCTION: LEGORACERS 0x004474c0
void RacerCarBody::SaveState()
{
	RacerCarBody* self = this;
	GolOrientedEntity* entity = &self->m_physicsEntity;
	entity->GetPosition(&self->m_savedPosition);

	self->m_savedVelocity = self->m_velocity;

	entity->CopyOrientation(&self->m_savedOrientation);

	g_carBodySavedInverseInertia[0][0] = self->m_worldInverseInertia.m_m[0][0];
	g_carBodySavedInverseInertia[0][1] = self->m_worldInverseInertia.m_m[0][1];
	g_carBodySavedInverseInertia[0][2] = self->m_worldInverseInertia.m_m[0][2];
	g_carBodySavedInverseInertia[1][0] = self->m_worldInverseInertia.m_m[1][0];
	g_carBodySavedInverseInertia[1][1] = self->m_worldInverseInertia.m_m[1][1];
	g_carBodySavedInverseInertia[1][2] = self->m_worldInverseInertia.m_m[1][2];
	g_carBodySavedInverseInertia[2][0] = self->m_worldInverseInertia.m_m[2][0];
	g_carBodySavedInverseInertia[2][1] = self->m_worldInverseInertia.m_m[2][1];
	g_carBodySavedInverseInertia[2][2] = self->m_worldInverseInertia.m_m[2][2];
	g_carBodySavedAngularVelocity = self->m_angularVelocity;
	g_carBodySavedAngularMomentum = self->m_angularMomentum;
	g_carBodySavedSlideLift = self->m_slideLift;
	g_carBodySavedSlideBankAngle = self->m_slideBankAngle;
	g_carBodySavedPoints.m_facingDirection = self->m_facingDirection;

	WheelProbe* entry = self->m_wheelProbes;
	SavedWheelState* snapshotEntry = g_carBodySavedWheels;
	while (entry < self->m_wheelProbes + sizeOfArray(self->m_wheelProbes)) {
		snapshotEntry->m_wheelPosition = entry->m_wheelPosition;

		RaceEventRecord* record = entry->m_hitRecord;
		entry->m_previousHitRecord = record;
		snapshotEntry->m_hitRecord = record;

		snapshotEntry->m_flags = entry->m_flags;
		snapshotEntry->m_rollingResistance = entry->m_rollingResistance;
		snapshotEntry->m_supportThreshold = entry->m_supportThreshold;
		snapshotEntry->m_friction = entry->m_friction;
		snapshotEntry->m_lateralGrip = entry->m_lateralGrip;
		snapshotEntry->m_unk0x060 = entry->m_unk0x060;
		snapshotEntry->m_surfaceForce = entry->m_surfaceForce;

		entry++;
		snapshotEntry++;
	}

	for (LegoS32 pointIndex = 0; pointIndex < sizeOfArray(self->m_bodyPointsWorld); pointIndex++) {
		g_carBodySavedPoints.m_bodyPointsWorld[pointIndex] = self->m_bodyPointsWorld[pointIndex];
	}
}

// FUNCTION: LEGORACERS 0x00447690
void RacerCarBody::RestoreState()
{
	RacerCarBody* self = this;
	GolOrientedEntity* entity = &self->m_physicsEntity;
	entity->SetPosition(self->m_savedPosition);

	self->m_velocity = self->m_savedVelocity;

	entity->SetOrientationMatrix(self->m_savedOrientation);

	self->m_worldInverseInertia.m_m[0][0] = g_carBodySavedInverseInertia[0][0];
	self->m_worldInverseInertia.m_m[0][1] = g_carBodySavedInverseInertia[0][1];
	self->m_worldInverseInertia.m_m[0][2] = g_carBodySavedInverseInertia[0][2];
	self->m_worldInverseInertia.m_m[1][0] = g_carBodySavedInverseInertia[1][0];
	self->m_worldInverseInertia.m_m[1][1] = g_carBodySavedInverseInertia[1][1];
	self->m_worldInverseInertia.m_m[1][2] = g_carBodySavedInverseInertia[1][2];
	self->m_worldInverseInertia.m_m[2][0] = g_carBodySavedInverseInertia[2][0];
	self->m_worldInverseInertia.m_m[2][1] = g_carBodySavedInverseInertia[2][1];
	self->m_worldInverseInertia.m_m[2][2] = g_carBodySavedInverseInertia[2][2];
	self->m_angularVelocity = g_carBodySavedAngularVelocity;
	self->m_angularMomentum = g_carBodySavedAngularMomentum;
	self->m_slideLift = g_carBodySavedSlideLift;
	self->m_slideBankAngle = g_carBodySavedSlideBankAngle;
	self->m_facingDirection = g_carBodySavedPoints.m_facingDirection;

	WheelProbe* entry = self->m_wheelProbes;
	SavedWheelState* snapshotEntry = g_carBodySavedWheels;
	while (entry < self->m_wheelProbes + sizeOfArray(self->m_wheelProbes)) {
		entry->m_wheelPosition = snapshotEntry->m_wheelPosition;
		entry->m_hitRecord = snapshotEntry->m_hitRecord;
		entry->m_flags = snapshotEntry->m_flags;
		entry->m_rollingResistance = snapshotEntry->m_rollingResistance;
		entry->m_supportThreshold = snapshotEntry->m_supportThreshold;
		entry->m_friction = snapshotEntry->m_friction;
		entry->m_lateralGrip = snapshotEntry->m_lateralGrip;
		entry->m_unk0x060 = snapshotEntry->m_unk0x060;
		entry->m_surfaceForce = snapshotEntry->m_surfaceForce;

		entry++;
		snapshotEntry++;
	}

	for (LegoS32 pointIndex = 0; pointIndex < 4; pointIndex++) {
		self->m_bodyPointsWorld[pointIndex] = g_carBodySavedPoints.m_bodyPointsWorld[pointIndex];
	}

	entity->LocalToWorld(self->m_centerOfMassLocal, &self->m_centerOfMassWorld);
	self->UpdateVelocityStats();
}

// FUNCTION: LEGORACERS 0x00447880
void RacerCarBody::ClearWallContacts()
{
	m_bodyPointHit[0] = 0;
	m_bodyPointHit[1] = 0;
	m_bodyPointHit[2] = 0;
	m_bodyPointHit[3] = 0;
	m_wallContact = 0;
}

// FUNCTION: LEGORACERS 0x004478b0
LegoU32 RacerCarBody::ResolveWallCollisions(LegoU32 p_elapsedMs, LegoBool32 p_queryTrack)
{
	RaceEventRecord* hitRecord = NULL;
	m_wallContact = 0;
	LegoFloat bestDistance = -FLT_MAX;
	LegoFloat hitAmount;
	LegoFloat selectedHitAmount = 0.0f;
	GolVec3 hitPoint;
	GolVec3 worldNormal;
	GolVec3 collisionNormal;

	GolOrientedEntity* entity = &m_physicsEntity;
	for (LegoU32 i = 0; i < sizeOfArray(m_bodyPointsLocal); i++) {
		entity->LocalToWorld(m_bodyPointsLocal[i], &m_bodyPointsWorld[i]);
		m_bodyPointHit[i] = 0;
	}

	for (LegoU32 resourceIndex = 1; resourceIndex < m_collisionWorldCount; resourceIndex++) {
		GolBoundedEntity* resource = m_collisionWorlds[resourceIndex];

		for (LegoS32 pointIndex = 0; pointIndex < sizeOfArray(m_bodyPointsWorld); pointIndex++) {
			if (!m_bodyPointHit[pointIndex]) {
				resource->WorldToLocal(
					g_carBodySavedPoints.m_bodyPointsWorld[pointIndex],
					&g_carBodyRayStartsLocal[pointIndex]
				);
				resource->WorldToLocal(m_bodyPointsWorld[pointIndex], &g_carBodyRayEndsLocal[pointIndex]);

				if (resource->IntersectSegment(
						&g_carBodyRayStartsLocal[pointIndex],
						&g_carBodyRayEndsLocal[pointIndex],
						&g_carBodyHitTriangle,
						&hitPoint,
						&hitRecord,
						&hitAmount
					)) {
					collisionNormal.m_x = g_carBodyHitTriangle.m_normal.m_x;
					collisionNormal.m_y = g_carBodyHitTriangle.m_normal.m_y;
					collisionNormal.m_z = g_carBodyHitTriangle.m_normal.m_z;
					resource->RotateToWorld(collisionNormal, &worldNormal);

					if (DotVectors(hitPoint - g_carBodyRayEndsLocal[pointIndex], collisionNormal) > 0.0f) {
						if (hitRecord && !OnCollisionRecord(&hitPoint, hitRecord, resource, &g_carBodyHitTriangle)) {
							continue;
						}

						LegoFloat deltaX = g_carBodyRayEndsLocal[pointIndex].m_x - hitPoint.m_x;
						LegoFloat deltaY = g_carBodyRayEndsLocal[pointIndex].m_y - hitPoint.m_y;
						LegoFloat deltaZ = g_carBodyRayEndsLocal[pointIndex].m_z - hitPoint.m_z;
						LegoFloat distance = deltaZ * deltaZ + deltaY * deltaY + deltaX * deltaX;

						if (distance > bestDistance) {
							bestDistance = distance;
							m_wallNormal = worldNormal;
							m_bodyPointHit[pointIndex] = 1;
							selectedHitAmount = hitAmount;
							m_wallContact++;
						}
					}
				}
			}
		}
	}

	if (p_queryTrack) {
		GolBoundedEntity* resource = m_collisionWorlds[0];

		for (LegoS32 pointIndex = 0; pointIndex < sizeOfArray(m_bodyPointsWorld); pointIndex++) {
			if (!m_bodyPointHit[pointIndex]) {
				if (resource->IntersectSegment(
						&g_carBodySavedPoints.m_bodyPointsWorld[pointIndex],
						&m_bodyPointsWorld[pointIndex],
						&g_carBodyHitTriangle,
						&hitPoint,
						&hitRecord,
						&hitAmount
					)) {
					worldNormal = g_carBodyHitTriangle.m_normal;

					if (DotVectors(hitPoint - m_bodyPointsWorld[pointIndex], g_carBodyHitTriangle.m_normal) >= 0.0f) {
						GolVec3& point = m_bodyPointsWorld[pointIndex];
						if (hitRecord && !OnCollisionRecord(&hitPoint, hitRecord, resource, &g_carBodyHitTriangle)) {
							continue;
						}

						LegoFloat deltaX = point.m_x - hitPoint.m_x;
						LegoFloat deltaY = point.m_y - hitPoint.m_y;
						LegoFloat deltaZ = point.m_z - hitPoint.m_z;
						LegoFloat distance = deltaZ * deltaZ + (deltaX * deltaX + deltaY * deltaY);

						if (distance > bestDistance) {
							bestDistance = distance;
							m_wallNormal = worldNormal;
							m_bodyPointHit[pointIndex] = 1;
							LegoU32 collisionCount = m_wallContact;
							collisionCount++;
							m_wallContact = collisionCount;
							selectedHitAmount = hitAmount;
						}
					}
				}
			}
		}
	}

	if (!m_wallContact) {
		return 0;
	}

	LegoU32 result =
		static_cast<LegoS32>(static_cast<LegoFloat>(static_cast<LegoS32>(p_elapsedMs)) * selectedHitAmount);
	if (result < 5) {
		result = 0;
	}
	else {
		result -= 5;
	}
	RestoreState();
	return result;
}

// FUNCTION: LEGORACERS 0x00447cf0
void RacerCarBody::ApplyWallResponse()
{
	GolVec3* direction = &m_wallNormal;
	GolVec3* velocity = &m_velocity;

	if (m_flags & c_flagSteering) {
		StopSteering();
	}

	LegoFloat dot = velocity->m_z;
	dot = GOL_MUL(dot, direction->m_z);
	dot += velocity->m_y * direction->m_y;
	LegoFloat contribution = velocity->m_x;
	contribution *= direction->m_x;
	dot += contribution;
	if (dot < 0.0f) {
		GolVec3 scaled;
		scaled.m_x = direction->m_x * dot;
		scaled.m_y = direction->m_y;
		scaled.m_y *= dot;
		scaled.m_z = direction->m_z;
		scaled.m_z *= dot;
		velocity->m_x -= scaled.m_x;
		velocity->m_y -= scaled.m_y;
		velocity->m_z -= scaled.m_z;
	}

	const GolMatrix3& orientation = m_physicsEntity.GetOrientation();
	GolVec3 row0;
	row0.m_x = orientation.m_rows[0].m_x;
	LegoU8 flags = static_cast<LegoU8>(m_flags);
	row0.m_y = orientation.m_rows[0].m_y;
	row0.m_z = orientation.m_rows[0].m_z;

	if (!(flags & c_flagSpinning)) {
		LegoFloat row0X = row0.m_x;
		LegoFloat row0Y = row0.m_y;
		LegoFloat row0Z = row0.m_z;
		LegoFloat row0ZProduct = direction->m_z;
		row0ZProduct *= row0Z;
		LegoFloat rowDot = direction->m_y;
		rowDot *= row0Y;
		rowDot += row0ZProduct;
		row0X *= direction->m_x;
		rowDot += row0X;

		if (rowDot < 0.0f) {
			GolVec2 row1;
			row1.m_x = orientation.m_rows[1].m_x;
			row1.m_y = orientation.m_rows[1].m_y;
			LegoFloat sideY = row1.m_y;
			LegoFloat sideDot = m_wallNormal.m_z;
			sideDot *= orientation.m_rows[1].m_z;
			LegoFloat sideYProduct = m_wallNormal.m_y;
			sideYProduct *= sideY;
			sideDot += sideYProduct;
			sideDot += row1.m_x * m_wallNormal.m_x;

			LegoFloat amount;
			if (sideDot < 0.0f) {
				amount = -g_wallResponseScale;
				amount *= ((sideDot + 1.0f) * 0.5f) + 0.5f;
			}
			else {
				amount = (((1.0f - sideDot) * 0.5f) + 0.5f) * g_wallResponseScale;
			}

			ApplyYawImpulse(amount, 200);
			m_flags |= c_flagYawImpulse;
		}
	}

	if (dot < 0.0f) {
		LegoFloat scale = g_wallHorizontalDamping * dot;
		LegoFloat scaledValue = direction->m_x;
		scaledValue *= scale;
		velocity->m_x -= scaledValue;
		scaledValue = direction->m_y;
		scaledValue *= scale;
		velocity->m_y -= scaledValue;
		LegoFloat verticalScale = g_wallVerticalDamping;
		verticalScale *= dot;
		verticalScale *= direction->m_z;
		velocity->m_z -= verticalScale;
	}

	GolVec3 scaled;
	scaled.m_x = direction->m_x * 0.0040000002f;
	scaled.m_y = direction->m_y * 0.0040000002f;
	scaled.m_z = direction->m_z * 0.0040000002f;
	*velocity += scaled;

	if (!(m_velocity.m_z < g_wallMaxRiseSpeed)) {
		m_velocity.m_z = g_wallMaxRiseSpeed;
	}
}

// FUNCTION: LEGORACERS 0x00447f30
void RacerCarBody::StartSteering(LegoFloat p_gain, LegoFloat p_slipRatio, LegoFloat p_maxAngle)
{
	LegoFloat tableIndex = p_maxAngle * 162.974655f;
	m_steeringGain = p_gain;

	m_slipRatio = p_slipRatio;
	m_flags |= c_flagSteering;
	LegoU32 flags = m_flags;
	m_facingLagMax = p_maxAngle;
	m_steeringAlignmentMin = GetCosineTableValue(static_cast<LegoS32>(tableIndex) & 0x3ff);

	if (m_skidSound != NULL) {
		return;
	}

	GolVec3 direction;
	direction.m_x = m_physicsEntity.GetOrientation().m_rows[0].m_x;
	direction.m_y = m_physicsEntity.GetOrientation().m_rows[0].m_y;
	direction.m_z = m_physicsEntity.GetOrientation().m_rows[0].m_z;
	if ((flags & c_flagSliding) || m_wallContact) {
		return;
	}

	if (!(flags & c_flagPowerslide)) {
		LegoFloat dot = m_velocityDirection.m_z;
		dot *= direction.m_z;
		LegoFloat yDot = m_velocityDirection.m_y;
		yDot *= direction.m_y;
		dot += yDot;
		dot += m_velocityDirection.m_x * direction.m_x;
		if (dot >= g_skidSoundAlignmentMax) {
			return;
		}
	}

	if (m_soundsEnabled) {
		m_skidSound = m_soundSource->AcquireSoundById(c_soundSkid);
	}

	if (m_skidSound != NULL) {
		m_skidSound->SetDistanceRangeWithMinSquared(
			g_physicsSoundMinDistance * g_physicsSoundMinDistance,
			g_physicsSoundMaxDistance
		);
		m_skidSound->SetVolume(0.80000001f);
		m_skidSound->Play(TRUE);
	}
}

// FUNCTION: LEGORACERS 0x00448070 FOLDED
void RacerCarBody::StopSteering()
{
	LegoU32 flags = m_flags;
	SpatialSoundInstance* resource = m_skidSound;

	flags &= ~(c_flagSteering | c_flagBit9);
	m_steeringAlignmentMin = -1.0f;
	m_facingLagMax = 3.1415927f;
	m_flags = flags;

	if (resource != NULL) {
		m_soundSource->ReleaseSound(resource);
		m_skidSound = NULL;
	}
}

// FUNCTION: LEGORACERS 0x004480c0
void RacerCarBody::ApplyImpulse(GolVec3* p_impulse, GolVec3*)
{
	GolVec3 scaled;
	scaled.m_x = m_inverseMass;
	scaled.m_x *= p_impulse->m_x;
	scaled.m_y = p_impulse->m_y * m_inverseMass;
	scaled.m_z = p_impulse->m_z * m_inverseMass;

	m_velocity.m_x += scaled.m_x;
	m_velocity.m_y += scaled.m_y;
	m_velocity.m_z += scaled.m_z;
}

// FUNCTION: LEGORACERS 0x00448110
void RacerCarBody::ApplyDirectionalImpulse(GolVec3* p_direction, LegoFloat p_magnitude)
{
	GolVec3 scaled;
	LegoFloat scale = m_inverseMass;
	scale *= p_magnitude;
	scaled.m_x = scale * p_direction->m_x;
	scaled.m_y = p_direction->m_y;
	scaled.m_y *= scale;
	scaled.m_z = p_direction->m_z * scale;

	m_velocity.m_x += scaled.m_x;
	m_velocity.m_y += scaled.m_y;
	m_velocity.m_z += scaled.m_z;
}

// FUNCTION: LEGORACERS 0x00448160
void RacerCarBody::StartSpin(LegoFloat p_turns, LegoFloat p_rate, LegoFloat p_alignFraction)
{
	if (m_flags & c_flagSpinning) {
		return;
	}

	const GolMatrix34& transform = m_physicsEntity.GetTransform();
	GolVec3 direction;
	direction.m_x = transform.m_m[2][0];
	direction.m_y = transform.m_m[2][1];
	direction.m_z = transform.m_m[2][2];
	CancelAngularMomentumAlong(&direction);

	LegoS32 speed = static_cast<LegoS32>(6.2831855f / p_rate);
	m_spinPeriodMs = speed;
	ApplyYawImpulse(p_rate, static_cast<LegoS32>(static_cast<LegoFloat>(speed) * p_turns));
	m_flags = (m_flags & ~(c_flagSpinning | c_flagSpinFresh | 1)) | (c_flagSpinning | c_flagSpinFresh);

	if (p_alignFraction > 0.0f) {
		if (p_alignFraction > p_turns) {
			p_alignFraction = p_turns;
		}

		m_spinStopAtMs =
			static_cast<LegoS32>(static_cast<LegoFloat>(static_cast<LegoS32>(m_spinPeriodMs)) * p_alignFraction);
	}

	if (!m_spinSound) {
		if (m_soundsEnabled) {
			m_spinSound = m_soundSource->AcquireSoundById(c_soundSpin);
		}

		if (m_spinSound) {
			m_spinSound->SetDistanceRangeWithMinSquared(
				g_physicsSoundMinDistance * g_physicsSoundMinDistance,
				g_physicsSoundMaxDistance
			);
			m_spinSound->Play(TRUE);
		}
	}
}

// FUNCTION: LEGORACERS 0x00448290
void RacerCarBody::FinishSpin()
{
	if (m_spinStopAtMs) {
		if (m_spinStopAtMs > m_spinPeriodMs) {
			do {
				m_spinStopAtMs -= m_spinPeriodMs;
			} while (m_spinStopAtMs > m_spinPeriodMs);
		}

		m_yawImpulseMs = m_spinStopAtMs;
		m_spinStopAtMs = 0;
		m_spinPeriodMs = 0;
	}
}

// FUNCTION: LEGORACERS 0x004482e0
void RacerCarBody::EndSpin()
{
	if (m_flags & c_flagSpinning) {
		m_yawImpulseMs = 0;

		const GolVec3& orientationRow = m_physicsEntity.GetOrientation().m_rows[2];
		GolVec3 direction;
		direction.m_x = orientationRow.m_x;
		direction.m_y = orientationRow.m_y;
		direction.m_z = orientationRow.m_z;
		CancelAngularMomentumAlong(&direction);
		m_flags &= ~(c_flagSpinning | c_flagSpinFresh | c_flagYawImpulse);

		if (m_spinSound != NULL) {
			m_spinSound->Stop();
			m_soundSource->ReleaseSound(m_spinSound);
			m_spinSound = NULL;
		}
	}
}

// FUNCTION: LEGORACERS 0x00448370
void RacerCarBody::SetThrust(LegoFloat p_thrust)
{
	m_thrust = p_thrust;
	UpdateDragCoefficient();
}

// FUNCTION: LEGORACERS 0x00448390
void RacerCarBody::SetMaxSpeed(LegoFloat p_maxSpeed)
{
	m_maxSpeed = p_maxSpeed;
	UpdateDragCoefficient();
}

// FUNCTION: LEGORACERS 0x004483b0
void RacerCarBody::UpdateDragCoefficient()
{
	if (m_thrust < 0.0f) {
		LegoFloat numerator = m_mass;
		LegoFloat thrust = -m_thrust;
		numerator *= thrust;
		m_dragCoefficient = numerator / (m_maxSpeed * m_maxSpeed);
	}
	else if (m_thrust > 0.0f) {
		m_dragCoefficient = (m_mass * m_thrust) / (m_maxSpeed * m_maxSpeed);
	}
	else {
		m_dragCoefficient = 0.0f;
	}
}

// FUNCTION: LEGORACERS 0x00448430
void RacerCarBody::SnapToContacts(WheelProbe* p_probe)
{
	GolVec3 position;
	GolVec3 direction1;
	GolVec3 direction0;
	GolVec3 offset;
	WheelProbe* selectedEntry;
	if (m_contactCount > 1 && !m_rollImpulseMs && !m_pitchImpulseMs) {
		LegoU32 currentIndex = 0;
		selectedEntry = m_wheelProbes;

		if (m_contactCount < 4) {
			selectedEntry = p_probe;
			currentIndex = p_probe - m_wheelProbes;
		}

		LegoU32 entryIndex = g_wheelLengthwiseIndices[currentIndex];
		if (m_wheelProbes[entryIndex].m_flags & 1) {
			LegoU32 upperIndex;
			if (entryIndex < currentIndex) {
				upperIndex = currentIndex;
			}
			else {
				upperIndex = entryIndex;
				entryIndex = currentIndex;
			}

			const GolVec3& upper = m_wheelProbes[upperIndex].m_hitPoint;
			const GolVec3& lower = m_wheelProbes[entryIndex].m_hitPoint;
			direction0.m_x = lower.m_x - upper.m_x;
			direction0.m_y = lower.m_y - upper.m_y;
			direction0.m_z = lower.m_z - upper.m_z;
		}
		else {
			direction0.m_x = m_physicsEntity.GetOrientation().m_m[0][0];
			direction0.m_y = m_physicsEntity.GetOrientation().m_m[0][1];
			direction0.m_z = m_physicsEntity.GetOrientation().m_m[0][2];
		}

		entryIndex = g_wheelSidewaysIndices[currentIndex];
		if (m_wheelProbes[entryIndex].m_flags & 1) {
			LegoU32 lowerIndex;
			if (entryIndex > currentIndex) {
				lowerIndex = currentIndex;
			}
			else {
				lowerIndex = entryIndex;
				entryIndex = currentIndex;
			}

			const GolVec3& lower = m_wheelProbes[lowerIndex].m_hitPoint;
			const GolVec3& upper = m_wheelProbes[entryIndex].m_hitPoint;
			direction1.m_x = upper.m_x - lower.m_x;
			direction1.m_y = upper.m_y - lower.m_y;
			direction1.m_z = upper.m_z - lower.m_z;
		}
		else {
			direction1.m_x = m_physicsEntity.GetOrientation().m_m[1][0];
			direction1.m_y = m_physicsEntity.GetOrientation().m_m[1][1];
			direction1.m_z = m_physicsEntity.GetOrientation().m_m[1][2];
		}

		m_physicsEntity.SetDirectionSide(direction0, direction1);
	}
	else {
		selectedEntry = p_probe;
	}

	offset.m_x = selectedEntry->m_hitPoint.m_x - selectedEntry->m_wheelPosition.m_x + m_contactOffsetX;
	offset.m_y = selectedEntry->m_hitPoint.m_y - selectedEntry->m_wheelPosition.m_y + m_contactOffsetY;
	offset.m_z = selectedEntry->m_hitPoint.m_z - selectedEntry->m_wheelPosition.m_z + m_rideHeight;

	GolOrientedEntity* entity = &m_physicsEntity;
	entity->GetPosition(&position);
	position += offset;
	entity->SetPosition(position);
	ComputeWheelPositions();
}

// FUNCTION: LEGORACERS 0x00448660
void RacerCarBody::StartSliding()
{
	m_flags |= c_flagSliding;
	ApplyPitchImpulse(-0.003f, 150);
	m_slideLift = 0;
	m_slideBankAngle = 0;
	m_slideBankTarget = 0;
	ComputeWheelPositions();

	LegoFloat center = m_wheelProbes[0].m_wheelPosition.m_x;
	center += m_wheelProbes[1].m_wheelPosition.m_x;
	m_frontAxleMid.m_x = center * 0.5f;

	center = m_wheelProbes[0].m_wheelPosition.m_y;
	center += m_wheelProbes[1].m_wheelPosition.m_y;
	m_frontAxleMid.m_y = center * 0.5f;

	center = m_wheelProbes[0].m_wheelPosition.m_z;
	center += m_wheelProbes[1].m_wheelPosition.m_z;
	m_frontAxleMid.m_z = center * 0.5f;

	center = m_wheelProbes[2].m_wheelPosition.m_x;
	center += m_wheelProbes[3].m_wheelPosition.m_x;
	m_rearAxleMid.m_x = center * 0.5f;

	center = m_wheelProbes[2].m_wheelPosition.m_y;
	center += m_wheelProbes[3].m_wheelPosition.m_y;
	m_rearAxleMid.m_y = center * 0.5f;

	center = m_wheelProbes[2].m_wheelPosition.m_z;
	center += m_wheelProbes[3].m_wheelPosition.m_z;
	m_rearAxleMid.m_z = center * 0.5f;
}

// FUNCTION: LEGORACERS 0x00448730
void RacerCarBody::StopSliding()
{
	m_flags &= ~c_flagSliding;
	m_slideLift = 0;
	m_slideBankAngle = 0;
	m_slideBankTarget = 0;
}

// FUNCTION: LEGORACERS 0x00448760
void RacerCarBody::StartExternalForce0(GolVec3* p_force)
{
	LegoFloat scale = m_massScale;
	m_externalForce0.m_x = p_force->m_x * scale;
	LegoFloat y = p_force->m_y;
	y *= scale;
	m_externalForce0.m_y = y;
	LegoFloat z = p_force->m_z;
	z *= scale;
	LegoFloat& externalForceZ = m_externalForce0.m_z;
	externalForceZ = z;
	m_flags |= c_flagExternalForce0;
}

// FUNCTION: LEGORACERS 0x004487a0
void RacerCarBody::EndExternalForce0()
{
	m_flags &= ~c_flagExternalForce0;
}

// FUNCTION: LEGORACERS 0x004487b0
void RacerCarBody::StartExternalForce1(GolVec3* p_force)
{
	LegoFloat scale = m_massScale;
	m_externalForce1.m_x = p_force->m_x * scale;
	LegoFloat y = p_force->m_y;
	y *= scale;
	m_externalForce1.m_y = y;
	LegoFloat z = p_force->m_z;
	z *= scale;
	LegoFloat& externalForceZ = m_externalForce1.m_z;
	externalForceZ = z;
	m_flags |= c_flagExternalForce1;
}

// FUNCTION: LEGORACERS 0x004487f0
void RacerCarBody::EndExternalForce1()
{
	m_flags &= ~c_flagExternalForce1;
}

// FUNCTION: LEGORACERS 0x00448800
void RacerCarBody::StartSpinOut()
{
	m_spinOutMs = 600;
	m_flags |= c_flagSpinOut;
}

// FUNCTION: LEGORACERS 0x00448820
void RacerCarBody::EndSpinOut()
{
	m_spinOutMs = 0;
	m_flags &= ~c_flagSpinOut;
}

// FUNCTION: LEGORACERS 0x00448840
void RacerCarBody::ComputeSlideBankTarget()
{
	if (m_turnRadius > 0.0f) {
		LegoFloat value = m_turnRadius / g_maxTurnRadius;
		if (value > 1.0f) {
			value = 1.0f;
		}

		m_slideBankTarget = -(1.0f - value) * g_slideBankMaxAngle;
	}
	else if (m_turnRadius < 0.0f) {
		LegoFloat value = -m_turnRadius / g_maxTurnRadius;
		if (value > 1.0f) {
			value = 1.0f;
		}

		m_slideBankTarget = (1.0f - value) * g_slideBankMaxAngle;
	}
	else {
		m_slideBankTarget = 0.0f;
	}
}

// FUNCTION: LEGORACERS 0x004488e0
LegoU32 RacerCarBody::AddCollisionWorld(GolBoundedEntity* p_world)
{
	LegoU32 result = m_collisionWorldCount;
	LegoU32 i = 0;
	for (; i < result; i++) {
		if (m_collisionWorlds[i] == p_world) {
			return result;
		}
	}

	if (result < sizeOfArray(m_collisionWorlds)) {
		m_collisionWorlds[result] = p_world;
		result = m_collisionWorldCount + 1;
		m_collisionWorldCount = result;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00448930
void RacerCarBody::RemoveCollisionWorld(GolBoundedEntity* p_world)
{
	LegoU32 count = m_collisionWorldCount;
	LegoU32 index = 0;
	if (count > 0) {
		for (; index < count; index++) {
			if (m_collisionWorlds[index] == p_world) {
				LegoU32 nextIndex = index + 1;
				if (nextIndex < count) {
					GolBoundedEntity** entry = &m_collisionWorlds[nextIndex - 1];
					do {
						nextIndex++;
						*entry = entry[1];
						entry++;
					} while (nextIndex < m_collisionWorldCount);
				}

				m_collisionWorldCount--;
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS 0x00448990
LegoFloat RacerCarBody::GetAverageSupportThreshold()
{
	LegoFloat result = 0.0f;
	WheelProbe* entry = m_wheelProbes;
	while (entry < &m_wheelProbes[sizeOfArray(m_wheelProbes)]) {
		result += entry->m_supportThreshold;
		entry++;
	}

	return result * g_wheelAverageScale;
}

// FUNCTION: LEGORACERS 0x004489c0
LegoFloat RacerCarBody::GetAverageFriction()
{
	LegoFloat result = 0.0f;
	WheelProbe* entry = m_wheelProbes;
	while (entry < &m_wheelProbes[sizeOfArray(m_wheelProbes)]) {
		result += entry->m_friction;
		entry++;
	}

	return result * g_wheelAverageScale;
}

// FUNCTION: LEGORACERS 0x004489f0
LegoFloat RacerPhysics::GetAverageLateralGrip()
{
	LegoFloat total = 0.0f;
	LegoS32 count = 0;

	for (WheelProbe* entry = m_wheelProbes; entry < &m_wheelProbes[4]; entry++) {
		if (entry->m_flags & WheelProbe::c_flagContact) {
			total += entry->m_lateralGrip;
			count++;
		}
	}

	if (count) {
		LegoFloat countFloat = static_cast<LegoFloat>(count);
		return total / countFloat * m_gripScale;
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS 0x00448a50
void RacerCarBody::AgePlaneCache()
{
	CollisionCacheRecord* entry = m_planeCache;
	CollisionCacheRecord* end = &m_planeCache[sizeOfArray(m_planeCache)];
	while (entry < end) {
		entry->m_age++;
		entry++;
	}
}

// FUNCTION: LEGORACERS 0x00448a70
RacerPhysics::CollisionCacheRecord* RacerCarBody::CachePlane(
	GolBoundingVolume::HitTriangle* p_plane,
	RaceEventRecord* p_record
)
{
	CollisionCacheRecord* result;
	LegoU32 count = m_planeCacheCount;
	if (count < sizeOfArray(m_planeCache)) {
		result = &m_planeCache[count];
		m_planeCacheCount = count + 1;
	}
	else {
		CollisionCacheRecord* entry = m_planeCache;
		CollisionCacheRecord* end = &m_planeCache[sizeOfArray(m_planeCache)];
		LegoU32 age = 0;
		result = entry;
		while (entry < end) {
			if (age < entry->m_age) {
				result = entry;
				age = entry->m_age;
			}

			entry++;
		}
	}

	result->m_plane = *p_plane;
	result->m_record = p_record;
	result->m_age = 0;

	return result;
}

// FUNCTION: LEGORACERS 0x00448ae0
LegoBool32 RacerCarBody::TestCachedPlanes(WheelProbe* p_probe)
{
	if (p_probe->m_cachedPlane != NULL) {
		if (TestCachedPlane(p_probe, p_probe->m_cachedPlane)) {
			p_probe->m_cachedPlane->m_age = 0;
			p_probe->m_hitRecord = p_probe->m_cachedPlane->m_record;

			return TRUE;
		}
	}

	CollisionCacheRecord* entry = m_planeCache;
	CollisionCacheRecord* end = &m_planeCache[m_planeCacheCount];
	while (entry < end) {
		if (p_probe->m_cachedPlane != entry && TestCachedPlane(p_probe, entry)) {
			p_probe->m_cachedPlane = entry;
			p_probe->m_hitRecord = entry->m_record;
			entry->m_age = 0;

			return TRUE;
		}

		entry++;
	}

	return FALSE;
}

// FUNCTION: LEGORACERS 0x00448b80
LegoBool32 RacerCarBody::TestCachedPlane(WheelProbe* p_probe, CollisionCacheRecord* p_record)
{
	GolVec3 scaled;
	LegoFloat start = p_record->m_plane.m_normal.m_z * p_probe->m_rayStart.m_z;
	start += p_record->m_plane.m_normal.m_y * p_probe->m_rayStart.m_y;
	start += p_probe->m_rayStart.m_x * p_record->m_plane.m_normal.m_x;
	start += p_record->m_plane.m_planeDistance;
	LegoFloat end = p_record->m_plane.m_normal.m_z;
	end *= p_probe->m_rayEnd.m_z;
	LegoFloat endY = p_record->m_plane.m_normal.m_y;
	endY *= p_probe->m_rayEnd.m_y;
	end += endY;
	LegoFloat endX = p_record->m_plane.m_normal.m_x;
	endX *= p_probe->m_rayEnd.m_x;
	end += endX;
	end += p_record->m_plane.m_planeDistance;

	LegoBool32 startNonNegative = start >= 0.0f;
	LegoBool32 endNonNegative = end >= 0.0f;
	if (startNonNegative == endNonNegative) {
		return FALSE;
	}

	if (startNonNegative) {
		end = -end;
	}
	else {
		start = -start;
	}

	GolVec3* point = &p_probe->m_hitPoint;
	point->m_x = p_probe->m_rayEnd.m_x - p_probe->m_rayStart.m_x;
	point->m_y = p_probe->m_rayEnd.m_y - p_probe->m_rayStart.m_y;
	LegoFloat& pointZ = point->m_z;
	pointZ = p_probe->m_rayEnd.m_z - p_probe->m_rayStart.m_z;

	LegoFloat amount = start / (start + end);
	scaled.m_x = amount * point->m_x;
	scaled.m_y = point->m_y;
	scaled.m_y *= amount;
	scaled.m_z = amount * point->m_z;

	point->m_x = scaled.m_x + p_probe->m_rayStart.m_x;
	point->m_y = scaled.m_y + p_probe->m_rayStart.m_y;
	point->m_z = scaled.m_z + p_probe->m_rayStart.m_z;

	return GolMath::PointInTriangle(point, p_record->m_plane.GetFloatData());
}

// FUNCTION: LEGORACERS 0x00448c70
void RacerCarBody::ComputeWheelPositions()
{
	GolOrientedEntity* entity = &m_physicsEntity;
	WheelProbe* points = m_wheelProbes;
	GolVec3* anchor = &points[1].m_wheelPosition;
	entity->LocalToWorld(m_anchorWheelOffset, anchor);

	GolVec3 lengthOffset;
	entity->GetOrientationRow0(&lengthOffset);
	LegoFloat lengthScale = m_wheelbase;
	LegoFloat lengthY = lengthOffset.m_y;
	lengthOffset.m_x *= lengthScale;
	lengthOffset.m_y = (lengthY * lengthScale);
	lengthOffset.m_z *= lengthScale;

	GolVec3 widthOffset;
	entity->GetOrientationRow1(&widthOffset);
	LegoFloat widthScale = m_trackWidth;
	LegoFloat widthY = widthOffset.m_y;
	widthOffset.m_x *= widthScale;
	widthOffset.m_y = widthY * widthScale;
	widthOffset.m_z *= widthScale;

	points[0].m_wheelPosition.m_x = anchor->m_x - widthOffset.m_x;
	points[0].m_wheelPosition.m_y = anchor->m_y - widthOffset.m_y;
	points[0].m_wheelPosition.m_z = anchor->m_z - widthOffset.m_z;

	points[3].m_wheelPosition.m_x = anchor->m_x - lengthOffset.m_x;
	points[3].m_wheelPosition.m_y = anchor->m_y - lengthOffset.m_y;
	points[3].m_wheelPosition.m_z = anchor->m_z - lengthOffset.m_z;

	points[2].m_wheelPosition.m_x = points[0].m_wheelPosition.m_x - lengthOffset.m_x;
	points[2].m_wheelPosition.m_y = points[0].m_wheelPosition.m_y - lengthOffset.m_y;
	points[2].m_wheelPosition.m_z = points[0].m_wheelPosition.m_z - lengthOffset.m_z;
}

// FUNCTION: LEGORACERS 0x00448d90
void RacerCarBody::ComputeWheelRaysLocal(GolBoundedEntity* p_world, LegoFloat p_sweepHeight, LegoFloat p_sweepDistance)
{
	GolVec3 row0;
	GolVec3 row1;
	p_world->GetOrientationRow0(&row0);
	p_world->GetOrientationRow1(&row1);

	LegoFloat resourceUpZ = p_world->GetOrientation().m_m[2][2];
	GolVec3 zDistance;
	zDistance.m_x = GOL_MUL(row0.m_z, p_sweepDistance);
	zDistance.m_y = GOL_MUL(row1.m_z, p_sweepDistance);
	zDistance.m_z = resourceUpZ * p_sweepDistance;

	GolVec3 zHeight;
	zHeight.m_x = row0.m_z * p_sweepHeight;
	zHeight.m_y = row1.m_z * p_sweepHeight;
	zHeight.m_z = resourceUpZ * p_sweepHeight;

	WheelProbe* entries = m_wheelProbes;

	GolVec3 center;
	p_world->WorldToLocal(entries[1].m_wheelPosition, &center);

	entries[1].m_rayStart.m_x = center.m_x + zHeight.m_x;
	entries[1].m_rayStart.m_y = center.m_y + zHeight.m_y;
	entries[1].m_rayStart.m_z = center.m_z + zHeight.m_z;
	entries[1].m_rayEnd.m_x = ((((center.m_x - zDistance.m_x))));
	entries[1].m_rayEnd.m_y = ((((center.m_y - zDistance.m_y))));
	entries[1].m_rayEnd.m_z = center.m_z - zDistance.m_z;

	row0.m_x = m_physicsEntity.GetOrientation().m_m[0][0];
	row0.m_y = m_physicsEntity.GetOrientation().m_m[0][1];
	row0.m_z = m_physicsEntity.GetOrientation().m_m[0][2];

	row1.m_x = m_physicsEntity.GetOrientation().m_m[1][0];
	row1.m_y = m_physicsEntity.GetOrientation().m_m[1][1];
	row1.m_z = m_physicsEntity.GetOrientation().m_m[1][2];

	GolVec3 localRow0;
	p_world->RotateToLocal(row0, &localRow0);

	GolVec3 localRow1;
	p_world->RotateToLocal(row1, &localRow1);

	LegoFloat wheelbase = m_wheelbase;
	localRow0.m_x = GOL_MUL(localRow0.m_x, wheelbase);
	localRow0.m_y = GOL_MUL(localRow0.m_y, wheelbase);
	localRow0.m_z = GOL_MUL(localRow0.m_z, wheelbase);
	LegoFloat trackWidth = m_trackWidth;
	localRow1.m_x = (GOL_MUL(localRow1.m_x, trackWidth));
	localRow1.m_y = (GOL_MUL(localRow1.m_y, trackWidth));
	localRow1.m_z = (GOL_MUL(localRow1.m_z, trackWidth));

	GolVec3 corner;
	corner.m_x = center.m_x - localRow1.m_x;
	corner.m_y = center.m_y - localRow1.m_y;
	corner.m_z = center.m_z - localRow1.m_z;

	entries[0].m_rayStart.m_x = corner.m_x + zHeight.m_x;
	entries[0].m_rayStart.m_y = corner.m_y + zHeight.m_y;
	entries[0].m_rayStart.m_z = corner.m_z + zHeight.m_z;
	entries[0].m_rayEnd.m_x = corner.m_x - zDistance.m_x;
	entries[0].m_rayEnd.m_y = corner.m_y - zDistance.m_y;
	entries[0].m_rayEnd.m_z = corner.m_z - zDistance.m_z;

	GolVec3 corner2;
	corner2.m_x = center.m_x - localRow0.m_x;
	corner2.m_y = center.m_y - localRow0.m_y;
	corner2.m_z = center.m_z - localRow0.m_z;

	entries[3].m_rayStart.m_x = corner2.m_x + zHeight.m_x;
	entries[3].m_rayStart.m_y = corner2.m_y + zHeight.m_y;
	entries[3].m_rayStart.m_z = corner2.m_z + zHeight.m_z;
	GolCameraBase::Subtract(&corner2, &zDistance, &entries[3].m_rayEnd);

	GolCameraBase::Subtract(&corner, &localRow0, &corner2);
	GolCameraBase::Add(&corner2, &zHeight, &entries[2].m_rayStart);
	GolCameraBase::Subtract(&corner2, &zDistance, &entries[2].m_rayEnd);
}

// FUNCTION: LEGORACERS 0x00449060
GolOrientedEntity* RacerCarBody::GetEntity()
{
	return m_carEntity;
}

// FUNCTION: LEGORACERS 0x00449070
undefined4 RacerPhysics::StartPowerslide(undefined4 p_factorBits)
{
	LegoU32 flags = m_flags;
	flags |= c_flagPowerslide;
	m_flags = flags;

	m_powerslideFactorBits = p_factorBits;
	return p_factorBits;
}

// FUNCTION: LEGORACERS 0x00449090
undefined4 RacerPhysics::EndPowerslide()
{
	LegoU32 flags = m_flags;
	flags &= ~c_flagPowerslide;
	m_flags = flags;

	m_powerslideFactor = g_defaultPowerslideFactor;
	return m_powerslideFactorBits;
}

// FUNCTION: LEGORACERS 0x004490b0
void RacerCarBody::MoveBy(GolVec3* p_delta)
{
	ClearWallContacts();
	SaveState();

	GolVec3 position;
	m_carEntity->GetPosition(&position);

	GolVec3 targetPosition;
	targetPosition.m_x = position.m_x + p_delta->m_x;
	targetPosition.m_y = position.m_y + p_delta->m_y;
	targetPosition.m_z = position.m_z + p_delta->m_z;
	m_carEntity->SetPosition(targetPosition);

	m_physicsEntity.SetPosition(targetPosition);
	ResolveWallCollisions(0, !(m_flags & c_flagNoTrackCollision));

	if (m_wallContact) {
		m_carEntity->SetPosition(position);
		m_physicsEntity.SetPosition(position);
	}
}
