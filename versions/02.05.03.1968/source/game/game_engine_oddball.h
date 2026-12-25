#ifndef __GAME_ENGINE_ODDBALL_H__
#define __GAME_ENGINE_ODDBALL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum
{
	k_maximum_oddball_balls = 3
};

/* ---------- forward declarations */

class game_engine;

/* ---------- types */

struct s_oddball_globals
{
	byte unknown0[0xC];
	c_static_array<long, k_maximum_oddball_balls> ball_spawn_netpoint_indices;
	c_static_array<char, k_maximum_oddball_balls> ball_second_timer;
	c_static_array<char, k_maximum_oddball_balls> ball_second_count;
	c_static_array<short, k_maximum_oddball_balls> ball_reset_timer;
};

/* ---------- globals */

extern game_engine *oddball_engine;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

bool player_has_ball(long player_index);
bool ball_available(void);

#endif // __GAME_ENGINE_ODDBALL_H__
