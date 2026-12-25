/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_time.h"
#include <stdio.h>
#include <stdlib.h>

/* ---------- types */

struct game_time_globals_definition
{
	bool initialized;
	bool paused;
	short tick_rate;
	real tick_length;
	long time;
	real speed;
	real leftover_ticks;
	real rate_scale_timer;
	real rate_scale_duration;
	real rate_scale_initial;
	real rate_scale_final;
};

/* ---------- prototypes */

bool game_time_initialized(void);

/* ---------- globals */

static game_time_globals_definition *game_time_globals;

/* ---------- code */

bool game_time_initialized(void)
{
	return game_time_globals && game_time_globals->initialized;
}

void game_time_dispose(void)
{
}
