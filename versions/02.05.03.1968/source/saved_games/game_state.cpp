/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_options.h"
#include "game/game_time.h"
#include "main/console.h"
#include "saved_games/game_state.h"
#include <new>
#include <stdio.h>

/* ---------- constants */

enum
{
	k_game_state_cpu_size = 0x3BE000,
	k_game_state_gpu_size = 0x40000,
	k_game_state_file_size = k_game_state_cpu_size + k_game_state_gpu_size,
	NUMBER_OF_SAVED_GAME_FILES = 2
};

enum _game_state_test_option
{
	GAME_STATE_TEST_OPTION_DEFAULT = 0,
	GAME_STATE_TEST_OPTION_REPRO,
	GAME_STATE_TEST_OPTION_STRESS,
	k_game_state_test_option_count
};

/* ---------- types */

struct game_state_header
{
	unsigned long allocation_size_checksum;
	void *base_address;
	char map_name[256];
	char build_number[32];
	unsigned long cache_file_checksum;
	long unused;
	game_options options;
	short structure_bsp_index;
	byte unused2[62];
};

struct s_game_state_globals
{
	bool initialized;
	bool locked;
	bool saved_game_valid;
	bool fallback_valid;
	short current_saved_game_index;
	game_state_header saved_game_headers[NUMBER_OF_SAVED_GAME_FILES];
	unsigned long game_time_at_last_save;
	short number_of_bad_reverts;
	void *base_address;
	long cpu_allocation_size;
	long gpu_allocation_size;
	unsigned long allocation_size_checksum;
	long revert_time;
	game_state_header *header;
#ifdef DEBUG
	void *game_state_backup_address;
	long last_recent_backup_time;
	long last_old_backup_time;
	bool upload_game_state_to_debug_server_periodic;
	bool currently_uploading_periodic_game_state_to_debug_server;
	long last_upload_to_debug_server_time;
	long periodic_debug_server_upload_count;
	bool currently_uploading_immediate_game_state_to_debug_server;
	bool upload_game_state_to_debug_server_immediatly;
	bool upload_game_state_recent_backup_complete;
	bool upload_game_state_old_backup_complete;
	_game_state_test_option game_state_test_option;
#endif
};

/* ---------- globals */

static s_game_state_globals game_state_globals;

/* ---------- code */

void game_state_dispose_from_old_map(void)
{
}

bool game_state_reverted(void)
{
	return game_state_globals.revert_time == game_time_get();
}

void game_state_toggle_periodic_uploading_to_debug_server(bool upload_core)
{
#ifdef DEBUG
	game_state_globals.upload_game_state_to_debug_server_periodic = upload_core;
	game_state_globals.last_upload_to_debug_server_time = 0;
	game_state_globals.currently_uploading_periodic_game_state_to_debug_server = false;
	console_printf("Uploading cores to debug server %s\n", upload_core ? "enabled" : "disabled");
#endif
}

#ifdef DEBUG

void game_state_upload_core_name(char const *core_name);

void game_state_upload_core(void)
{
	game_state_upload_core_name("core");
}

#endif

bool game_state_debug_server_file_uploading_enabled(void)
{
	bool upload_to_server = true;

#ifdef DEBUG
	upload_to_server = game_state_globals.game_state_test_option != GAME_STATE_TEST_OPTION_REPRO;
#endif

	return upload_to_server;
}
