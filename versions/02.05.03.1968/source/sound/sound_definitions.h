#ifndef __SOUND_DEFINITIONS_H__
#define __SOUND_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define SOUND_DEFINITIONS_H "..\\..\\source\\sound\\sound_definitions.h"

enum
{
	MAXIMUM_PITCH_RANGES_PER_SOUND = 8,
	MAXIMUM_PERMUTATIONS_PER_PITCH_RANGE = 256,
	MAXIMUM_PERMUTATIONS_PER_RANDOM_PITCH_RANGE = 32,
	SOUND_COMPRESSION_BLOCK_SIZE = 64
};

enum
{
	MAXIMUM_TRACKS_PER_LOOPING_SOUND = 4,
	MAXIMUM_DETAIL_SOUNDS_PER_LOOPING_SOUND = 32
};

enum
{
	_sound_sample_rate_22k = 0,
	_sound_sample_rate_44k,
	NUMBER_OF_SOUND_SAMPLE_RATES
};

enum
{
	_sound_encoding_mono = 0,
	_sound_encoding_stereo,
	NUMBER_OF_SOUND_ENCODINGS
};

enum
{
	_sound_compression_none = 0,
	_sound_compression_xbox_adpcm,
	_sound_compression_ima_adpcm,
	_sound_compression_ogg,
	NUMBER_OF_SOUND_COMPRESSION_TYPES
};

enum
{
	_sound_definition_fit_to_compression_block_size_bit = 0,
	_sound_definition_linked_permutations_bit,
	NUMBER_OF_SOUND_DEFINITION_FLAGS
};

enum e_looping_sound_track_flags
{
	_fade_in_at_start_bit = 0,
	_fade_out_at_stop_bit,
	_fade_in_alternate_bit,
	_track_use_as_surround_master_control_bit,
	_fade_out_at_alt_stop_bit,
	NUMBER_OF_LOOPING_SOUND_TRACK_FLAGS
};

enum e_looping_sound_detail_flags
{
	_detail_dont_play_with_alternate_bit = 0,
	_detail_dont_play_without_alternate_bit,
	_detail_start_immediately_bit,
	NUMBER_OF_LOOPING_SOUND_DETAIL_FLAGS
};

enum e_looping_sound_flags
{
	_looping_sound_deafening_bit = 0,
	_looping_sound_fake_impulse_sound_bit = 1,
	_looping_sound_stops_music_bit,
	_looping_sound_always_spatialized_bit,
	_looping_sound_synchronize_bit,
	_looping_sound_synchronize_tracks_bit,
	_looping_sound_fake_spatialized_bit,
	_looping_sound_combine_all_3d_instances_bit,
	NUMBER_OF_LOOPING_SOUND_FLAGS
};

/* ---------- macros */

#define sound_definition_get(index) ((sound_definition *)tag_get(SOUND_DEFINITION_TAG, index))
#define looping_sound_definition_get(index) ((looping_sound_definition *)tag_get(LOOPING_SOUND_DEFINITION_TAG, index))

/* ---------- types */

struct sound_scale_modifiers
{
	real skip_fraction;
	real gain;
	real pitch;
	long unused0[3];
};

struct sound_permutation
{
	char name[32];
	real skip_fraction;
	real gain;
	short duplicate_compression;
	short next_permutation_index;
	long cache_block_index;
	void *cache_base_address;
	long cache_tag_index;
	long unused0;
	long runtime_tag_index;
	tag_data samples;
	tag_data mouth_data;
	tag_data subtitle_data;
};

struct s_sound_permutation_info
{
	long unknown_00[3];
	tag_data mouth_data;
};

struct sound_pitch_range
{
	char name[32];
	real natural_pitch;
	real bend_lower_bound;
	real bend_upper_bound;
	short actual_permutation_count;
	unsigned short plenty_of_unused_space_here;
	real runtime_oo_natural_pitch;
	unsigned long runtime_permutation_flags;
	short runtime_last_permutation_index;
	short runtime_discarded_permutation_index;
	tag_block permutations;                       /* sound_permutation */
	tag_block permutation_infos;                  /* s_sound_permutation_info */
};

struct sound_definition
{
	unsigned long flags;
	short class_index;
	short sample_rate;
	real minimum_distance;
	real maximum_distance;
	real skip_fraction;
	real pitch_lower_bound;
	real pitch_upper_bound;
	real inner_cone_angle;
	real outer_cone_angle;
	real outer_cone_gain;
	real gain;
	real maximum_bend;
	unsigned short output_effect;
	unsigned short pad;
	long unused[2];
	sound_scale_modifiers scale_lower_bound;
	sound_scale_modifiers scale_upper_bound;
	short encoding;
	short compression;
	tag_reference promotion_sound;
	short promotion_count;
	unsigned short pad2;
	long runtime_maximum_play_time;
	long runtime_promotion_counter;
	long runtime_promotion_time;
	long runtime_scripting_time;
	long runtime_scripting_sound_index;
	tag_block pitch_ranges;                       /* sound_pitch_range */
};

struct looping_sound_track
{
	string_id name;
	unsigned long flags;
	real gain;
	real fade_in_duration;
	real fade_out_duration;
	tag_reference start_sound;
	tag_reference loop_sound;
	tag_reference stop_sound;
	tag_reference alternate_loop_sound;
	tag_reference alternate_stop_sound;
	unsigned short output_effect;
	unsigned short pad;
	tag_reference alternate_transition_in_sound;
	tag_reference alternate_transition_out_sound;
	real alternate_crossfade_duration;
	real alternate_fade_out_duration;
};

struct looping_sound_detail
{
	string_id name;
	tag_reference sound;
	real period_lower_bound;
	real period_upper_bound;
	real gain;
	unsigned long flags;
	real theta_lower_bound;
	real theta_upper_bound;
	real phi_lower_bound;
	real phi_upper_bound;
	real distance_lower_bound;
	real distance_upper_bound;
};

struct looping_sound_definition
{
	unsigned long flags;
	real music_play_time;
	real unused_marty_love;
	real runtime_minimum_distance;
	real runtime_maximum_distance;
	tag_reference continuous_damage_effect;
	tag_block tracks;
	tag_block details;
};

/* ---------- prototypes */

real sound_definition_get_maximum_distance(long sound_definition_index);
real sound_definition_get_minimum_distance(long sound_definition_index);
real sound_permutation_get_real_mouth_aperture(long sound_definition_index, short pitch_range_index, short permutation_index, short estimated_tick_index);
byte *sound_permutation_get_mouth_aperture(s_sound_permutation_info const *permutation_info, short tick_index);
short sound_definition_find_pitch_range_by_pitch(sound_definition *sound, real pitch, short old_range_index);
short sound_definition_next_permutation(sound_definition *sound, short pitch_range_index, short looping_last_permutation_index);
short sound_definition_next_permutation_deterministic(sound_definition *sound, short pitch_range_index, short looping_last_permutation_index, unsigned long *played_permutation_flags, unsigned long *random_seed);
void try_to_reset_permutations(sound_pitch_range *range, unsigned long *played_permutation_flags, short last_played_permutation_index);

/* ---------- globals */

extern long const sound_sample_rate_samples_per_second[NUMBER_OF_SOUND_SAMPLE_RATES];

/* ---------- inline code */

inline long sound_samples_per_second(short sample_rate)
{
	match_assert(SOUND_DEFINITIONS_H, 314, sample_rate>=0 && sample_rate<NUMBER_OF_SOUND_SAMPLE_RATES);

	return sound_sample_rate_samples_per_second[sample_rate];
}

#endif // __SOUND_DEFINITIONS_H__
