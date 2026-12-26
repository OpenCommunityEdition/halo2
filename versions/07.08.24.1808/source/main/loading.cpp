/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_options.h"
#include "main/loading.h"
#include "cache/cache_files.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "cseries/progress.h"
#include "game/game.h"
#include "main/level_definitions.h"
#include "main/levels.h"
#include "main/main.h"
#include "main/main_render.h"
#include "scenario/scenario.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "text/unicode.h"

#include "cseries/system_headers.h"
#include "architect/h2alang/h2alang.h"

/* ---------- constants */

#define THIS_FILE "..\\main\\loading.cpp"

enum
{
	k_milliseconds_per_second = 1000,
	k_loading_progress_render_interval_milliseconds = 250,
	k_tag_load_progress_render_interval_milliseconds = 250,
	k_tag_load_progress_text_length = 24576
};

/* ---------- types */

struct s_loading_globals
{
	char const *blocking_map_name;
	bool tag_load_in_progress;
	unsigned long tag_load_start_milliseconds;
#ifdef TAG_BUILD
	long tag_load_structure_bsp_index;
	wchar_t tag_load_name[256];
	unsigned long tag_load_progress_start_milliseconds;
	unsigned long tag_load_progress_last_render_milliseconds;
#endif
	bool progress_valid;
	wchar_t progress_string[256];
	unsigned long progress_last_render_milliseconds;
};

/* ---------- prototypes */

static bool cache_files_copy_in_progress(void);
static char const *get_next_scenario_path(void);
static void main_loading_progress_new(wchar_t const *description, void *user_data);
static void main_loading_progress_update(wchar_t const *description, wchar_t const *optional_description, real progress, void *user_data);
static void main_loading_progress_done(wchar_t const *description, void *user_data);
static void main_loading_progress_render(void);
#ifdef TAG_BUILD
static void main_tag_load_progress(unsigned long group_tag, char const *tag_name);
#endif

/* ---------- globals */

static long tag_load_progress_count; /* nothing reads it; the name is a guess */
static s_loading_globals loading_globals;

bool disable_progress_screen;

#ifdef TAG_BUILD
static tag_load_progress_callback previous_tag_load_progress_callback;
#endif

/* ---------- code */

void main_loading_initialize(void)
{
	progress_callbacks callbacks;

	csmemset(&callbacks, 0, sizeof(callbacks));
	callbacks.new_proc = main_loading_progress_new;
	callbacks.update_proc = main_loading_progress_update;
	callbacks.done_proc = main_loading_progress_done;
	progress_set_default_callbacks(&callbacks);

	loading_globals.progress_valid = false;
}

void main_loading_idle(void)
{
}

bool main_loading_is_idle(void)
{
	bool idle = true;

	if (cache_files_copy_in_progress())
	{
		idle = false;
	}

	return idle;
}

/* the tools do not copy maps */
static bool cache_files_copy_in_progress(void)
{
	return false;
}

void main_loading_dispose(void)
{
	loading_globals.progress_valid = false;
	progress_set_default_callbacks(NULL);
}

bool main_load_map(wchar_t const *map_name, e_map_load_type map_load_type)
{
	bool success = true;

	return success;
}

e_map_load_status main_load_map_status_secure(s_map_id const *map_id)
{
	e_map_load_status status = _map_load_status_none;

	status = _map_load_status_loaded;

	return status;
}

e_map_load_status main_load_map_status(wchar_t const *map_name)
{
	e_map_load_status status = _map_load_status_none;

	status = _map_load_status_loaded;

	return status;
}

bool main_load_next_map_loading(void)
{
	bool next_map_loading = false;
	char const *next_map_path = get_next_scenario_path();

	if (next_map_path)
	{
		wchar_t next_map_path_wide[256];

		if (!MultiByteToWideChar(CP_UTF8, 0, next_map_path, -1, next_map_path_wide, NUMBEROF(next_map_path_wide)))
		{
			match_assert(THIS_FILE, 561, false);

			return next_map_loading;
		}

		switch (main_load_map_status(next_map_path_wide))
		{
		case _map_load_status_loaded:
		case _map_load_status_failed_to_load:
			next_map_loading = false;
			break;
		default:
			next_map_loading = true;
			break;
		}
	}

	return next_map_loading;
}

static char const *get_next_scenario_path(void)
{
	char const *next_map_path = NULL;
	game_options const *options = game_options_get();

	if (options && options->game_mode == _game_mode_campaign)
	{
		e_campaign_id campaign_id = options->campaign_id;
		e_map_id map_id = options->map_id;

		if (campaign_id == _campaign_id_none)
		{
			campaign_id = levels_get_campaign_id_from_path(options->scenario_path);
			map_id = levels_get_map_id_from_path(options->scenario_path);
		}

		if (campaign_id != _campaign_id_none)
		{
			e_map_id next_campaign_map_id = levels_get_campaign_next_map_id(campaign_id, map_id);

			if (next_campaign_map_id != _map_id_none)
			{
				s_campaign_runtime_level_definition const *level_data = levels_get_runtime_campaign_map(campaign_id, next_campaign_map_id);

				if (level_data)
				{
					next_map_path = level_data->scenario_file;
				}
			}
		}
	}

	return next_map_path;
}

bool main_blocking_load_in_progress(real *progress)
{
	bool blocking_load_in_progress = false;

	if (progress)
	{
		*progress = 1.0f;
	}

	return blocking_load_in_progress;
}

void main_tag_load_begin(long game_mode, long structure_bsp_index, wchar_t const *map_or_bsp_name)
{
	match_assert(THIS_FILE, 621, map_or_bsp_name);
	match_assert(THIS_FILE, 622, !loading_globals.tag_load_in_progress);

	tag_load_missing_tags_reset();
	loading_globals.tag_load_in_progress = true;
	loading_globals.tag_load_start_milliseconds = system_milliseconds();

#ifdef TAG_BUILD
	if (game_mode != _game_mode_editor && game_mode != _game_mode_tool)
	{
		loading_globals.tag_load_structure_bsp_index = structure_bsp_index;
		csstrnzcpy(loading_globals.tag_load_name, map_or_bsp_name, NUMBEROF(loading_globals.tag_load_name));
		loading_globals.tag_load_progress_start_milliseconds = system_milliseconds();
		loading_globals.tag_load_progress_last_render_milliseconds = 0;
		previous_tag_load_progress_callback = tag_set_progress_callback(main_tag_load_progress);
	}
#endif
}

void main_tag_load_end(void)
{
	match_assert(THIS_FILE, 646, loading_globals.tag_load_in_progress);

#ifdef TAG_BUILD
	tag_set_progress_callback(previous_tag_load_progress_callback);
	previous_tag_load_progress_callback = NULL;
#endif

	if (false)
	{
		long delta_in_milliseconds = system_milliseconds() - loading_globals.tag_load_start_milliseconds;

		match_assert(THIS_FILE, 658, 1000 == k_milliseconds_per_second);
		error(_error_delayed, c_string_resource(2273).c_str(), delta_in_milliseconds / 1000, delta_in_milliseconds / 100 % 10, delta_in_milliseconds / 10 % 10, delta_in_milliseconds % 10);
	}

	loading_globals.tag_load_in_progress = false;
}

static void main_loading_progress_new(wchar_t const *description, void *user_data)
{
	csnzprintf(loading_globals.progress_string, NUMBEROF(loading_globals.progress_string), L"%s...", description);
	loading_globals.progress_valid = true;
	main_loading_progress_render();
}

static void main_loading_progress_update(wchar_t const *description, wchar_t const *optional_description, real progress, void *user_data)
{
	csnzprintf(loading_globals.progress_string, NUMBEROF(loading_globals.progress_string), L"%s... %.3f%%", description, progress);

	if (optional_description)
	{
		csnzappendf(loading_globals.progress_string, NUMBEROF(loading_globals.progress_string), L"|n    %s", optional_description);
	}

	main_loading_progress_render();
}

static void main_loading_progress_done(wchar_t const *description, void *user_data)
{
	match_assert(THIS_FILE, 774, loading_globals.progress_valid);

	csnzprintf(loading_globals.progress_string, NUMBEROF(loading_globals.progress_string), L"%s... done", description);
	main_loading_progress_render();
	loading_globals.progress_valid = false;
}

static void main_loading_progress_render(void)
{
	unsigned long now = system_milliseconds();

	if (game_in_progress() || disable_progress_screen)
	{
		/* the game renders itself */
	}
	else if (now >= loading_globals.progress_last_render_milliseconds + k_loading_progress_render_interval_milliseconds &&
		loading_globals.progress_valid &&
		!loading_globals.tag_load_in_progress)
	{
		char utf8_progress_string[256];

		wchar_string_to_utf8_string(loading_globals.progress_string, (utf8 *)utf8_progress_string, sizeof(utf8_progress_string));
		main_loop_pregame(_main_pregame_frame_loading_debug, utf8_progress_string);
		loading_globals.progress_last_render_milliseconds = now;
	}
}

#ifdef TAG_BUILD
static void main_tag_load_progress(unsigned long group_tag, char const *tag_name)
{
	unsigned long milliseconds = system_milliseconds();

	if (milliseconds >= loading_globals.tag_load_progress_last_render_milliseconds + k_tag_load_progress_render_interval_milliseconds ||
		group_tag == SCENARIO_GROUP_TAG ||
		group_tag == STRUCTURE_BSP_TAG ||
		group_tag == STRUCTURE_LIGHTMAP_TAG)
	{
		tag_group const *group = tag_group_get(group_tag);
		char textbuf[k_tag_load_progress_text_length];

		if (loading_globals.tag_load_structure_bsp_index == NONE)
		{
			csnzprintf(textbuf, sizeof(textbuf), "|nloading scenario %s...|n%s.%s", loading_globals.tag_load_name, tag_name, group == NULL ? "unknown" : group->name);
		}
		else
		{
			csnzprintf(textbuf, sizeof(textbuf), "|nloading BSP #%d %s...|n%s.%s", loading_globals.tag_load_structure_bsp_index, loading_globals.tag_load_name, tag_name, group == NULL ? "unknown" : group->name);
		}
		csnzappendf(textbuf, sizeof(textbuf), "|n|n%s", error_get());

		main_loop_pregame(_main_pregame_frame_loading_debug, textbuf);
		loading_globals.tag_load_progress_last_render_milliseconds = milliseconds;
	}

	if (previous_tag_load_progress_callback)
	{
		previous_tag_load_progress_callback(group_tag, tag_name);
	}

	tag_load_progress_count++;
}
#endif
