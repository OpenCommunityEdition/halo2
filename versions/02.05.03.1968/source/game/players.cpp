/* ---------- headers */

/* The original was compiled with a precompiled header. Its contents are not known; the optimizer orders two calls here by the number of declarations
   it has seen, and these bring enough of them. */
#include "cseries/cseries.h"
#include "game/players.h"

/* ---------- code */

void players_dispose_from_old_structure_bsp(void)
{
}

long players_first_active_user(void)
{
	return players_next_active_user(NONE);
}

long players_next_active_user(long user_index);
