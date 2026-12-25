/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cache/cache_files.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "sound/sound_classes.h"
#include "sound/sound_definitions.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\sound\\sound_definitions.cpp"

/* ---------- globals */

long const sound_sample_rate_samples_per_second[NUMBER_OF_SOUND_SAMPLE_RATES] = { 22050, 44100 };
static real const oo_unsigned_char_max = 1.0f / UNSIGNED_CHAR_MAX;

/* ---------- public code */

real sound_definition_get_maximum_distance(long sound_definition_index)
{
	sound_definition *sound = sound_definition_get(sound_definition_index);
	real maximum_distance = sound->maximum_distance;

	if (maximum_distance == 0.0f)
	{
		maximum_distance = sound_class_get(sound->class_index)->maximum_distance;
	}

	return maximum_distance;
}

real sound_definition_get_minimum_distance(long sound_definition_index)
{
	sound_definition *definition = sound_definition_get(sound_definition_index);
	real minimum_distance = definition->minimum_distance;

	if (minimum_distance == 0.0f)
	{
		minimum_distance = sound_class_get(definition->class_index)->minimum_distance;
	}

	return minimum_distance;
}

real sound_permutation_get_real_mouth_aperture(long sound_definition_index, short pitch_range_index, short permutation_index, short estimated_tick_index)
{
	sound_definition *sound = sound_definition_get(sound_definition_index);
	sound_pitch_range *range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, pitch_range_index, sound_pitch_range);

	if (IN_RANGE(permutation_index, 0, range->permutation_infos.count - 1))
	{
		s_sound_permutation_info *permutation_info = TAG_BLOCK_GET_ELEMENT(&range->permutation_infos, permutation_index, s_sound_permutation_info);

		if (permutation_info->mouth_data.size)
		{
			estimated_tick_index = PIN(estimated_tick_index, 0, permutation_info->mouth_data.size - 1);

			return *sound_permutation_get_mouth_aperture(permutation_info, estimated_tick_index) * oo_unsigned_char_max;
		}
	}

	sound_permutation *permutation = TAG_BLOCK_GET_ELEMENT(&range->permutations, permutation_index, sound_permutation);

	error(_error_silent, "but how can you speak if you have no mouth data? (permutation %s)", permutation->name);

	return 0.0f;
}

byte *sound_permutation_get_mouth_aperture(s_sound_permutation_info const *permutation_info, short tick_index)
{
	match_assert(THIS_FILE, 892, tick_index>=0 && tick_index<permutation_info->mouth_data.size);

	return (byte *)permutation_info->mouth_data.address + tick_index;
}

short sound_definition_find_pitch_range_by_pitch(sound_definition *sound, real pitch, short old_range_index)
{
	short range_index = NONE;

	if (old_range_index != NONE && old_range_index < sound->pitch_ranges.count)
	{
		sound_pitch_range *range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, old_range_index, sound_pitch_range);

		if (range->bend_lower_bound <= pitch && pitch <= range->bend_upper_bound && range->permutations.count)
		{
			range_index = old_range_index;
		}
	}

	if (range_index == NONE)
	{
		short pitch_range_index;
		real best_ratio = FLT_MAX;

		for (pitch_range_index = 0; pitch_range_index < sound->pitch_ranges.count; pitch_range_index++)
		{
			sound_pitch_range *range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, pitch_range_index, sound_pitch_range);
			real ratio;

			if (range->permutations.count)
			{
				if (range->bend_lower_bound <= pitch && pitch <= range->bend_upper_bound)
				{
					range_index = pitch_range_index;
					break;
				}
				else
				{
					if (range->bend_upper_bound < pitch)
					{
						ratio = pitch / range->bend_upper_bound;
					}
					else
					{
						ratio = range->bend_lower_bound / pitch;
					}

					if (ratio < best_ratio)
					{
						range_index = pitch_range_index;
						best_ratio = ratio;
					}
				}
			}
		}
	}

	return range_index;
}

short sound_definition_next_permutation(sound_definition *sound, short pitch_range_index, short looping_last_permutation_index)
{
	sound_pitch_range *range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, pitch_range_index, sound_pitch_range);

	return sound_definition_next_permutation_deterministic(sound, pitch_range_index, looping_last_permutation_index, &range->runtime_permutation_flags, get_global_local_random_seed_address());
}

short sound_definition_next_permutation_deterministic(sound_definition *sound, short pitch_range_index, short looping_last_permutation_index, unsigned long *played_permutation_flags, unsigned long *random_seed)
{
	short permutation_index;
	sound_pitch_range *range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, pitch_range_index, sound_pitch_range);

	match_assert(THIS_FILE, 998, range->permutations.count);

	if (range->runtime_discarded_permutation_index != NONE && played_permutation_flags == &range->runtime_permutation_flags)
	{
		permutation_index = range->runtime_discarded_permutation_index;
		range->runtime_discarded_permutation_index = NONE;
		range->runtime_last_permutation_index = permutation_index;
	}
	else if (TEST_FLAG(sound->flags, _sound_definition_linked_permutations_bit) && looping_last_permutation_index != NONE)
	{
		sound_permutation *permutation = TAG_BLOCK_GET_ELEMENT(&range->permutations, looping_last_permutation_index, sound_permutation);

		permutation_index = permutation->next_permutation_index;
	}
	else
	{
		short attempts = 0;

		permutation_index = _random_range(random_seed, THIS_FILE, 1020, 0, range->actual_permutation_count);

		while (true)
		{
			try_to_reset_permutations(range, played_permutation_flags, looping_last_permutation_index);

			if (!TEST_FLAG(*played_permutation_flags, permutation_index))
			{
				SET_FLAG(*played_permutation_flags, permutation_index, true);

				if (attempts++ == 16
					|| _real_random(random_seed, THIS_FILE, 1031) >= TAG_BLOCK_GET_ELEMENT(&range->permutations, permutation_index, sound_permutation)->skip_fraction)
				{
					break;
				}
			}

			permutation_index++;

			if (permutation_index == range->actual_permutation_count)
			{
				permutation_index = 0;
			}
		}

		if (played_permutation_flags == &range->runtime_permutation_flags)
		{
			range->runtime_last_permutation_index = permutation_index;
		}
	}

	return permutation_index;
}

void try_to_reset_permutations(sound_pitch_range *range, unsigned long *played_permutation_flags, short last_played_permutation_index)
{
	if (!(~*played_permutation_flags & MASK(range->actual_permutation_count)))
	{
		*played_permutation_flags = 0;

		if (last_played_permutation_index != NONE && range->actual_permutation_count > 1)
		{
			SET_FLAG(*played_permutation_flags, last_played_permutation_index, true);
		}
	}
}
