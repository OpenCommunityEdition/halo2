/* ---------- headers */

#include "cseries/cseries.h"
#include "saved_games/game_variant.h"

/* ---------- types */

struct s_game_variant_globals
{
	long number_of_default_variants_on_disk;
	bool initialized;
};

/* ---------- globals */

static s_game_variant_globals game_variant_globals;

/* ---------- public code */

word game_variants_number_of_default_variants_on_disk(void)
{
	return (word)game_variant_globals.number_of_default_variants_on_disk;
}
