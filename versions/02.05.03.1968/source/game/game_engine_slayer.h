#ifndef __GAME_ENGINE_SLAYER_H__
#define __GAME_ENGINE_SLAYER_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

class game_engine;

/* ---------- types */

struct s_slayer_globals
{
	byte unknown0[0x10];
};

/* ---------- globals */

extern game_engine *slayer_engine;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void update_speed_for_score(long dead_player_index, long killing_player_index);

#endif // __GAME_ENGINE_SLAYER_H__
