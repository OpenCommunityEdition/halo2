/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_options.h"
#include "main/main_game.h"
#include "cache/physical_memory_map.h"
#include "interface/user_interface.h"
#include "main/main.h"

/* ---------- constants */

enum e_game_loaded_status
{
	_game_loaded_status_none = 0,
	_game_loaded_status_map_loading,
	_game_loaded_status_map_loaded,
	_game_loaded_status_map_unloading,
	_game_loaded_status_map_reloading,
	_game_loaded_status_pregame
};

/* ---------- types */

struct s_main_game_globals
{
	e_map_memory_configuration map_memory_configuration;
	e_game_loaded_status game_loaded_status;
	char game_loaded_scenario_path[260];

	bool map_reset_in_progress;
	bool map_change_pending;
	bool map_change_pending_unload;
	unsigned long map_change_initiate_time;
	long map_change_timer;
	game_options pending_game_options;

	bool load_core_on_game_launch;
	char core_name[255];

	long launch_player_count;
	game_options launch_game_options;
};

/* ---------- prototypes */

void main_menu_launch_internal(e_main_menu_entry_point entry_point); // static, not matched yet

/* ---------- globals */

static s_main_game_globals main_game_globals;

/* ---------- code */

bool main_game_change_in_progress(void)
{
	return main_game_globals.map_change_pending;
}

void main_game_change_abort(void)
{
	main_game_globals.map_change_pending = false;
}

void main_menu_launch(void)
{
	main_menu_launch_internal(_main_menu_entry_point_default);
}

void main_game_load_from_core_name(char const *core_name);

void main_game_load_from_core(void)
{
	main_game_load_from_core_name("core");
}
