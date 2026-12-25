#ifndef __GAME_SOUND_DETERMINISTIC_H__
#define __GAME_SOUND_DETERMINISTIC_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/static_arrays.h"

/* ---------- types */

struct s_game_sound_deterministic_permutation
{
	c_enum<long, char, NONE, 9> pitch_range_index;
	c_enum<long, char, NONE, 32> permutation_index;
};

/* ---------- forward declarations */

struct s_game_sound_deterministic_globals;

/* ---------- prototypes */

/* ---------- globals */

extern s_game_sound_deterministic_globals *g_game_sound_deterministic_globals;

#endif // __GAME_SOUND_DETERMINISTIC_H__
