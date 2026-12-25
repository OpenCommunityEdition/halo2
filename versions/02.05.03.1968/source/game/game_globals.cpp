/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game.h"
#include "game/game_globals.h"

/* ---------- prototypes */

real game_difficulty_get_value_by_difficulty(short value_type, short difficulty); // static, not matched yet

/* ---------- code */

real game_difficulty_get_value(short value_type)
{
	return game_difficulty_get_value_by_difficulty(value_type, game_difficulty_level_get());
}
