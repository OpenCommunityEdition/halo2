/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "memory/static_arrays.h"
#include "objects/object_types.h"
#include "objects/objects.h"
#include "sound/game_sound.h"
#include "sound/game_sound_definitions.h"
#include "tag_files/string_ids.h"

/* ---------- constants */

enum e_game_looping_sound_flag
{
	_game_looping_sound_not_attachment_bit = 0,
	_game_looping_sound_unattached_stop_bit,
	_game_looping_sound_unattached_stop_fixed_fadeout_bit,
	_game_looping_sound_unattached_stop_immediate_fadeout_bit,
	_game_looping_sound_alternate_bit,
	_game_looping_sound_scripted_bit,
	_game_looping_sound_cinematic_music_bit,
	_game_looping_sound_dont_play_details_bit,
	_game_looping_sound_audible_last_frame_bit,
	_game_looping_sound_background_tracked_bit,
	NUMBER_OF_GAME_LOOPING_SOUND_FLAGS,

	_game_looping_sound_stop_first_bit = _game_looping_sound_unattached_stop_bit,
	_game_looping_sound_stop_last_bit = _game_looping_sound_unattached_stop_immediate_fadeout_bit
};

enum e_game_looping_sound_type
{
	_game_looping_sound_unattached = 0,
	_game_looping_sound_on_object,
	_game_looping_sound_impact,
	_game_looping_sound_effect,
	_game_looping_sound_music,
	k_number_of_game_looping_sound_types
};

enum e_looping_sound_fadeout_type
{
	_looping_sound_fadeout_none = 0,
	_looping_sound_fadeout_fixed,
	_looping_sound_fadeout_immediate,
	k_number_of_looping_sound_fadeout_types
};

/* The type of a playback designator is in its two high bits, the index is in the others. */
enum
{
	k_maximum_tracked_background_sounds = 2,
	k_maximum_background_sound_palette_entries = 64,
	k_maximum_sound_environment_palette_entries = 64
};

/* ---------- macros */

#define game_looping_sound_get(game_looping_sound_index) (DATUM_GET(game_looping_sound_data, (game_looping_sound_index), game_looping_sound_datum))

/* ---------- types */

struct game_looping_sound_datum
{
	bool is_attached_to_object() const
	{
		return type == _game_looping_sound_on_object;
	}

	long get_unattached_background_sound_palette_index() const
	{
		return type == _game_looping_sound_unattached ? unattached.background_sound_palette_index : NONE;
	}

	long get_unattached_background_sound_structure_bsp_index() const
	{
		return type == _game_looping_sound_unattached ? unattached.structure_bsp_index : NONE;
	}

	long get_unattached_cluster_index() const
	{
		return type == _game_looping_sound_unattached ? unattached.cluster_index : NONE;
	}

	real_decibel get_additional_gain_db() const
	{
		return type == _game_looping_sound_unattached ? unattached.additional_gain_db : k_maximum_sound_gain_db;
	}

	long get_music_stop_tick() const
	{
		return type == _game_looping_sound_music ? music.stop_tick : NONE;
	}

	long get_object_index() const
	{
		return is_attached_to_object() ? object.object_index : NONE;
	}

	string_id get_object_attachment_marker_id() const
	{
		string_id marker_id = _string_id_empty_string;

		if (is_attached_to_object() && object_attachment_index != NONE)
		{
			marker_id = object_get_attachment_marker_name(get_object_index(), object_attachment_index);
		}

		return marker_id;
	}

	short identifier;
	c_enum<e_game_looping_sound_state, char, _game_looping_sound_starting, k_number_of_game_looping_sound_states> state;
	c_enum<e_game_looping_sound_type, char, _game_looping_sound_unattached, k_number_of_game_looping_sound_types> type;
	c_flags_no_init<e_game_looping_sound_flag, unsigned short, NUMBER_OF_GAME_LOOPING_SOUND_FLAGS> flags;
	short object_attachment_index;
	real scale;
	long definition_index;
	union
	{
		struct
		{
			long object_index;
			string_id object_function_reference;
		} object;

		struct
		{
			real_decibel additional_gain_db;
			c_enum<long, char, NONE, k_maximum_background_sound_palette_entries> background_sound_palette_index;
			char structure_bsp_index;
			short cluster_index;
		} unattached;

		struct
		{
			long stop_tick;
		} music;

		struct
		{
			long impact_index;
		} impact;

		struct
		{
			long effect_index;
		} effect;
	};
};

/* ---------- prototypes */

long scripted_looping_sound_get_sound_index(long definition_index); // static, not matched yet
void scripted_looping_sound_stop_internal(long definition_index, e_looping_sound_fadeout_type fadeout_type); // static, not matched yet

/* ---------- globals */

s_data_array *game_looping_sound_data;

/* ---------- code */

void game_sound_dispose(void)
{
	if (game_looping_sound_data)
	{
		game_looping_sound_data = NULL;
	}
}

void scripted_looping_sound_stop(long definition_index)
{
	scripted_looping_sound_stop_internal(definition_index, _looping_sound_fadeout_none);
}

void scripted_looping_sound_set_scale(long definition_index, real scale)
{
	if (definition_index != NONE)
	{
		long scripted_sound_index = scripted_looping_sound_get_sound_index(definition_index);
		if (scripted_sound_index != NONE)
		{
			game_looping_sound_datum *sound = game_looping_sound_get(scripted_sound_index);

			sound->scale = PIN(scale, 0.0f, 1.0f);
		}
	}
}
