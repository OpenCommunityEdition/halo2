/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_save.h"
#include "game/game_time.h"
#include "main/console.h"

/* ---------- constants */

enum
{
	_game_save_priority_none = 0,
	_game_save_priority_safe,
	_game_save_priority_no_timeout,
	_game_save_priority_immediate,
	_game_save_priority_cinematic_skip,

	k_number_of_game_save_priorities
};

/* ---------- prototypes */

static void game_save(long save_priority);
bool game_safe_to_save_internal(bool force_quiet); // static, not matched yet

/* ---------- globals */

bool debug_game_save;
static long game_save_priority = _game_save_priority_none;
static long game_save_ticks_until_next_check = 0;
static long game_save_start_time = 0;
static short game_save_safe_interval_count = 0;

/* ---------- public code */

bool game_safe_to_save(void)
{
	bool safe = game_safe_to_save_internal(false);
	return safe;
}

void game_save_cancel(void)
{
	if (debug_game_save)
	{
		console_printf("game save cancelled");
	}

	game_save_priority = _game_save_priority_none;
}

void game_save_immediate(void)
{
	if (debug_game_save)
	{
		console_printf("beginning immediate game save");
	}

	game_save(_game_save_priority_immediate);
}

void game_save_no_timeout(void)
{
	if (debug_game_save)
	{
		console_printf("beginning no-timeout game save");
	}

	game_save(_game_save_priority_no_timeout);
}

void game_save_safe(void)
{
	if (debug_game_save)
	{
		console_printf("beginning safe game save");
	}

	game_save(_game_save_priority_safe);
}

/* ---------- private code */

static void game_save(long save_priority)
{
	if (save_priority <= game_save_priority)
	{
	}
	else
	{
		game_save_priority = save_priority;
		game_save_ticks_until_next_check = 0;
		game_save_start_time = game_time_get();
		game_save_safe_interval_count = 0;
	}
}
