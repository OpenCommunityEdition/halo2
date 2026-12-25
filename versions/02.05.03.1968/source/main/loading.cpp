/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files_windows.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "main/console.h"
#include "main/loading.h"
#include "main/main.h"
#include "math/real_math.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "cseries/cseries_platform.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\main\\loading.cpp"

#define MILLISECONDS_PER_SECOND 1000

/* ---------- types */

struct s_loading_globals
{
	char const *blocking_map_name;
	unsigned long tag_load_start_milliseconds;
};

/* ---------- globals */

static s_loading_globals loading_globals;

/* ---------- code */

bool main_load_map(char const *map_name, level_loading_options loading_options)
{
	bool success = true;
	bool blocking = loading_options == _level_loading_blocking;
	cache_file_status map_file_status = cache_files_get_file_status(map_name);

	if (map_file_status != _cache_file_loaded && map_file_status != _cache_file_failed_to_load)
	{
		console_printf("precaching '%s'", map_name);

		if (map_file_status != _cache_file_loading)
		{
			cache_files_copy_start(map_name, loading_options == _level_loading_precache ? _cache_file_priority_background : _cache_file_priority_blocking);
		}

		cache_files_copy_set_priority(blocking);

		if (blocking)
		{
			loading_globals.blocking_map_name = map_name;
			rasterizer_progress_bar_begin(global_scenario_index != NONE);

			do
			{
				cache_files_copy_do_work();
				SwitchToThread();
				main_loop_pregame_render();
			} while (cache_files_get_file_status(map_name) == _cache_file_loading);

			rasterizer_progress_bar_end();
			loading_globals.blocking_map_name = NULL;
			map_file_status = cache_files_get_file_status(map_name);
		}
	}

	if (blocking)
	{
		if (map_file_status == _cache_file_failed_to_load)
		{
			error(_error_delayed, "");
			error(_error_delayed, "CACHE FILE FAILED TO LOAD: %s", map_name);
			success = false;
		}
		else
		{
			match_assert(THIS_FILE, 110, map_file_status==_cache_file_loaded);
		}
	}

	return success;
}

void rasterizer_progress_bar_begin(bool in_game)
{
}

void rasterizer_progress_bar_end(void)
{
}

bool main_blocking_load_in_progress(real *progress)
{
	return loading_globals.blocking_map_name &&
		cache_files_get_file_status(loading_globals.blocking_map_name) == _cache_file_loading &&
		cache_files_copy_in_progress(progress);
}

void main_tag_load_begin(long game_mode, char const *map_name)
{
	match_assert(THIS_FILE, 142, map_name);

	tag_load_missing_tags_reset();
	loading_globals.tag_load_start_milliseconds = system_milliseconds();
}

void main_tag_load_end(void)
{
	if (false)
	{
		long delta_in_milliseconds = system_milliseconds() - loading_globals.tag_load_start_milliseconds;

		match_vassert(THIS_FILE, 174, 1000 == MILLISECONDS_PER_SECOND, "1000 == MILLISECONDS_PER_SECOND");
		error(_error_log, "map loaded in %d.%d%d%d seconds", delta_in_milliseconds / 1000, delta_in_milliseconds / 100 % 10, delta_in_milliseconds / 10 % 10, delta_in_milliseconds % 10);
	}
}
