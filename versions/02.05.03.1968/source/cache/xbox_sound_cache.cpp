/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "cache/cache_files_windows.h"
#include "cache/physical_memory_map.h"
#include "cache/sound_cache.h"
#include "cseries/allocation.h"
#include "cseries/async.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "cseries/profile.h"
#include "data_mining/data_mining.h"
#include "interface/terminal.h"
#include "main/console.h"
#include "math/color_math.h"
#include "memory/data.h"
#include "memory/lruv_cache.h"
#include "memory/static_arrays.h"
#include "scenario/scenario.h"
#include "sound/sound_definitions.h"
#include <xtl.h>

/* ---------- types */

struct s_xbox_sound_cache_globals
{
	s_data_array *cache_sounds;
	void *base_address;
	s_lruv_cache *cache;
};

/* ---------- globals */

static s_xbox_sound_cache_globals xbox_sound_cache_globals;

/* ---------- code */

void sound_cache_open(void)
{
	data_make_valid(xbox_sound_cache_globals.cache_sounds);
}
