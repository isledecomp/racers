#include "app/main.h"

// GLOBAL: LEGORACERS 0x004c4a38
LegoRacers g_racers;

// FUNCTION: LEGORACERS 0x0042f870
LegoS32 GameMain(LegoS32 p_argc, LegoChar** p_argv)
{
	if (!g_racers.Initialize(p_argc, p_argv)) {
		return 1;
	}

	g_racers.Run();
	g_racers.Destroy();
	return 0;
}
