#ifndef __GAME_ENGINE_JUGGERNAUT_H__
#define __GAME_ENGINE_JUGGERNAUT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

class game_engine;

/* ---------- types */

struct s_juggernaut_globals
{
	word juggernaut_player_flags;
	word juggernaut_team_flags;
};

/* ---------- prototypes */

/* ---------- globals */

extern game_engine *juggernaut_engine;

#endif // __GAME_ENGINE_JUGGERNAUT_H__
