/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "game/game_engine_multiplayer_sounds.h"
#include "game/game_globals.h"
#include "game/game_time.h"
#include "scenario/scenario.h"
#include "sound/game_sound.h"
#include "sound/sound_definitions.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- types */

struct queued_mp_sound
{
	long index;
	long ticks_left;
};

struct s_multiplayer_sound_globals
{
	long queued_sound_count;
	queued_mp_sound queued_sounds[5];
};

/* ---------- prototypes */

static void _game_engine_play_multiplayer_sound(long index);
static void push_queued_sound(long index, long length);
static long get_sound_length_in_ticks(long index);

/* ---------- globals */

static bool sound_is_queueable[NUMBER_OF_MULTIPLAYER_SOUNDS] =
{
	true,   /* _multiplayer_sound_oddball_spawn */
	true,   /* _multiplayer_sound_game_over */
	true,   /* _multiplayer_sound_60_seconds */
	true,   /* _multiplayer_sound_30_seconds */
	true,   /* _multiplayer_sound_red_60_seconds */
	true,   /* _multiplayer_sound_red_30_seconds */
	true,   /* _multiplayer_sound_blue_60_seconds */
	true,   /* _multiplayer_sound_blue_30_seconds */
	true,   /* _multiplayer_sound_ctf_blue_took_flag */
	true,   /* _multiplayer_sound_ctf_blue_returned_flag */
	true,   /* _multiplayer_sound_ctf_blue_captured_flag */
	true,   /* _multiplayer_sound_ctf_red_took_flag */
	true,   /* _multiplayer_sound_ctf_red_returned_flag */
	true,   /* _multiplayer_sound_ctf_red_captured_flag */
	true,   /* _multiplayer_sound_double_kill */
	true,   /* _multiplayer_sound_triple_kill */
	true,   /* _multiplayer_sound_killtacular_kill */
	true,   /* _multiplayer_sound_running_riot */
	true,   /* _multiplayer_sound_killing_spree */
	true,   /* _multiplayer_sound_oddball */
	true,   /* _multiplayer_sound_race */
	true,   /* _multiplayer_sound_slayer */
	true,   /* _multiplayer_sound_ctf */
	true,   /* _multiplayer_sound_warthog */
	true,   /* _multiplayer_sound_ghost */
	true,   /* _multiplayer_sound_scorpion */
	false,  /* _multiplayer_sound_countdown_timer */
	false,  /* _multiplayer_sound_teleporter_activate */
	false,  /* _multiplayer_sound_flag_failure */
	false,  /* _multiplayer_sound_countdown_for_respawn */
	false,  /* _multiplayer_sound_hill_move */
	false,  /* _multiplayer_sound_respawn */
	true,   /* _multiplayer_sound_team_king */
	true,   /* _multiplayer_sound_team_oddball */
	true,   /* _multiplayer_sound_team_race */
	true,   /* _multiplayer_sound_team_slayer */
	true,   /* _multiplayer_sound_king */
	true,   /* _multiplayer_sound_blue_team_ctf */
	true,   /* _multiplayer_sound_red_team_ctf */
	true,   /* _multiplayer_sound_hill_contested */
	true,   /* _multiplayer_sound_hill_controlled */
	true,   /* _multiplayer_sound_hill_occupied */
	false   /* _multiplayer_sound_countdown_timer_end */
};

static s_multiplayer_sound_globals multiplayer_sound_globals;

/* ---------- code */

void game_engine_update_multiplayer_sound(void)
{
	if (multiplayer_sound_globals.queued_sound_count)
	{
		multiplayer_sound_globals.queued_sounds[0].ticks_left--;

		if (multiplayer_sound_globals.queued_sounds[0].ticks_left == 0)
		{
			for (long i = 1; i < multiplayer_sound_globals.queued_sound_count; i++)
			{
				multiplayer_sound_globals.queued_sounds[i - 1] = multiplayer_sound_globals.queued_sounds[i];
			}

			multiplayer_sound_globals.queued_sound_count--;

			if (multiplayer_sound_globals.queued_sound_count)
			{
				_game_engine_play_multiplayer_sound(multiplayer_sound_globals.queued_sounds[0].index);
			}
		}
	}
}

static void _game_engine_play_multiplayer_sound(long index)
{
	s_game_globals *globals = scenario_get_game_globals();
	s_game_globals_multiplayer_information *multiplayer = TAG_BLOCK_GET_ELEMENT(&globals->multiplayer_information, 0, s_game_globals_multiplayer_information);
	tag_reference *sound = NULL;

	if (!multiplayer)
	{
	}
	else if (index >= multiplayer->sounds.count)
	{
	}
	else
	{
		sound = TAG_BLOCK_GET_ELEMENT(&multiplayer->sounds, index, tag_reference);

		if (!sound)
		{
		}
		else if (sound->index == NONE)
		{
		}
		else
		{
			unspatialized_impulse_sound_new(sound->index, 1.0f);
		}
	}
}

void game_engine_play_multiplayer_sound(long index)
{
	if (sound_is_queueable[index])
	{
		push_queued_sound(index, get_sound_length_in_ticks(index) + 5);

		if (multiplayer_sound_globals.queued_sound_count == 1)
		{
			_game_engine_play_multiplayer_sound(index);
		}
	}
	else
	{
		_game_engine_play_multiplayer_sound(index);
	}
}

static void push_queued_sound(long index, long length)
{
	if (multiplayer_sound_globals.queued_sound_count < (long)NUMBEROF(multiplayer_sound_globals.queued_sounds))
	{
		multiplayer_sound_globals.queued_sounds[multiplayer_sound_globals.queued_sound_count].index = index;
		multiplayer_sound_globals.queued_sounds[multiplayer_sound_globals.queued_sound_count].ticks_left = length;
		multiplayer_sound_globals.queued_sound_count++;
	}
}

static long get_sound_length_in_ticks(long index)
{
	s_game_globals *globals = scenario_get_game_globals();
	s_game_globals_multiplayer_information *multiplayer = TAG_BLOCK_GET_ELEMENT(&globals->multiplayer_information, 0, s_game_globals_multiplayer_information);
	tag_reference *sound = NULL;
	sound_definition *definition;

	if (!multiplayer)
	{
	}
	else if (index >= multiplayer->sounds.count)
	{
	}
	else
	{
		sound = TAG_BLOCK_GET_ELEMENT(&multiplayer->sounds, index, tag_reference);

		if (!sound)
		{
		}
		else if (sound->index == NONE)
		{
		}
		else
		{
			definition = sound_definition_get(sound->index);

			return definition->runtime_maximum_play_time * TICKS_PER_SECOND / MILLISECONDS_PER_SECOND;
		}
	}

	return 0;
}

void game_engine_intialize_queued_sounds(void)
{
	long ticks_left = 2 * TICKS_PER_SECOND;

	csmemset(multiplayer_sound_globals.queued_sounds, 0, sizeof(multiplayer_sound_globals.queued_sounds));
	multiplayer_sound_globals.queued_sound_count = 0;
	multiplayer_sound_globals.queued_sound_count = 1;
	multiplayer_sound_globals.queued_sounds[0].index = NONE;
	multiplayer_sound_globals.queued_sounds[0].ticks_left = ticks_left;
}
