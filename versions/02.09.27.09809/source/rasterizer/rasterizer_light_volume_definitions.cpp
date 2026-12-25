/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "effects/light_volume_definitions.h"
#include "math/function_definitions.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\rasterizer\\rasterizer_light_volume_definitions.cpp"

enum
{
	k_light_volume_offset_function_count = 2
};

/* the bit of s_light_volume.runtime_flags behind _light_volume_runtime_linear_offsets_bit */
enum
{
	_light_volume_runtime_out_of_memory_bit = 2
};

/* ---------- types */

/* What the iterations for one row of the runtime offsets came to: s_light_volume.unknown68. */
struct s_light_volume_runtime_offset_results
{
	byte unknown0[0x8];
	long iterations;
	byte unknownC[0x4];
	real maximum_delta;
	real maximum_error;
};

struct s_light_volume_x_element
{
	real x;
	real r;
	real r_sum;
};

/* ---------- prototypes */

bool light_volume_postprocess(long tag_index, s_light_volume *volume, bool for_editing);

/* ---------- code */

bool light_volume_postprocess(long tag_index, s_light_volume *volume, bool for_editing)
{
	if (!for_editing)
	{
		volume->sprite_count = PIN(volume->sprite_count, 4, 256);
		volume->radius_fraction_minimum = PIN(volume->radius_fraction_minimum, 0.00390625f, 1.0f);
		volume->x_step_exponent = PIN(volume->x_step_exponent, 0.5f, 0.875f);
		volume->x_buffer_length = PIN(volume->x_buffer_length, 32, 512);
		volume->x_buffer_spacing = PIN(volume->x_buffer_spacing, 1, 256);
		volume->x_buffer_minimum_iterations = PIN(volume->x_buffer_minimum_iterations, 1, 256);
		volume->x_buffer_maximum_iterations = PIN(volume->x_buffer_maximum_iterations, volume->x_buffer_minimum_iterations, 256);
		volume->x_delta_maximum_error = PIN(volume->x_delta_maximum_error, 0.001f, 0.1f);

		tag_block_resize(&volume->runtime_offsets, 0);
		csmemset(volume->unknown68, 0, sizeof(volume->unknown68));

		if (TEST_BIT(volume->flags, _light_volume_force_differential_evaluation_bit))
		{
			volume->flags &= ~(FLAG(_light_volume_force_linear_radius_function_bit) | FLAG(_light_volume_force_linear_offsets_bit));
		}
		else if (TEST_BIT(volume->flags, _light_volume_force_linear_offsets_bit) ||
			volume->radius_function.get_function_type() == c_function_definition::_function_type_constant ||
			volume->radius_function.get_clamp_range_min() < 0.0f ||
			volume->radius_function.get_clamp_range_max() < 0.0f ||
			volume->radius_function.get_clamp_range_min() == volume->radius_function.get_clamp_range_max() ||
			volume->radius_fraction_minimum == 1.0f ||
			volume->sprite_count == 0)
		{
			SET_FLAG(volume->runtime_flags, _light_volume_runtime_linear_offsets_bit, true);
		}
		else if (TEST_BIT(volume->flags, _light_volume_force_linear_radius_function_bit) ||
			volume->radius_function.get_function_type() == c_function_definition::_function_type_identity ||
			volume->radius_function.get_function_type() == c_function_definition::_function_type_linear)
		{
			SET_FLAG(volume->runtime_flags, _light_volume_runtime_exponential_radius_bit, true);
		}

		if ((volume->flags & (FLAG(_light_volume_force_linear_radius_function_bit) | FLAG(_light_volume_force_linear_offsets_bit))) == 0)
		{
			s_light_volume_x_element *x_buffer = NULL;
			long buffer_length;
			long buffer_size;

			if (tag_block_resize(&volume->runtime_offsets, volume->sprite_count))
			{
				buffer_length = volume->x_buffer_spacing * (volume->sprite_count - 1) + 1;
				buffer_size = buffer_length * sizeof(s_light_volume_x_element);
				x_buffer = (s_light_volume_x_element *)match_malloc(THIS_FILE, 129, buffer_size);
			}

			if (x_buffer)
			{
				s_light_volume_runtime_offset *runtime_offsets = TAG_BLOCK_GET_ELEMENT(&volume->runtime_offsets, 0, s_light_volume_runtime_offset);
				real radius_minimum = volume->radius_function.get_clamp_range_min();
				real radius_maximum = volume->radius_function.get_clamp_range_max();
				real radius_scale = 1.0f;

				if (radius_minimum > 0.0f || radius_maximum > 0.0f)
				{
					radius_scale = 1.0f / MAX(radius_minimum, radius_maximum);
				}

				s_light_volume_runtime_offset_results *runtime_offset_results = (s_light_volume_runtime_offset_results *)volume->unknown68;

				csmemset(runtime_offsets, 0, volume->sprite_count * sizeof(s_light_volume_runtime_offset));

				for (long function_index = 0; function_index < k_light_volume_offset_function_count; function_index++)
				{
					real maximum_delta = 0.0f;
					real maximum_error = 0.0f;

					csmemset(x_buffer, 0, buffer_size);

					for (long iteration = 0; iteration < volume->x_buffer_maximum_iterations; iteration++)
					{
						long element_index;

						runtime_offset_results[function_index].iterations++;
						match_vassert(THIS_FILE, 163, runtime_offset_results[function_index].iterations <= volume->x_buffer_maximum_iterations, "volume->runtime_offset_results[function_index].iterations<=volume->x_buffer_max_iterations");

						for (element_index = 0; element_index < buffer_length; element_index++)
						{
							s_light_volume_x_element *x_element = &x_buffer[element_index];

							if (iteration == 0)
							{
								x_element->x = (real)element_index / (real)(buffer_length - 1);
							}
							else
							{
								match_assert(THIS_FILE, 176, x_element->r>0.0f);
								match_assert(THIS_FILE, 177, x_buffer[buffer_length - 1].r_sum>0.0f);

								real x = x_element->r_sum / x_buffer[buffer_length - 1].r_sum;
								real delta = (real)fabs(x - x_element->x);
								real error;

								x_element->x = x;
								maximum_delta = MAX(maximum_delta, delta);
								error = delta / x_element->r;
								maximum_error = MAX(maximum_error, error);

								if (element_index == buffer_length - 1 &&
									(iteration + 1 == volume->x_buffer_maximum_iterations ||
									(iteration + 1 >= volume->x_buffer_minimum_iterations && maximum_error <= volume->x_delta_maximum_error)))
								{
									for (long sprite_index = 0; sprite_index < volume->sprite_count; sprite_index++)
									{
										((real *)&runtime_offsets[sprite_index])[function_index] = x_buffer[sprite_index * volume->x_buffer_spacing].x;
									}

									runtime_offset_results[function_index].maximum_error = maximum_error;
									runtime_offset_results[function_index].maximum_delta = maximum_delta;
									break;
								}
							}
						}

						for (element_index = 0; element_index < buffer_length; element_index++)
						{
							real r = volume->radius_function.evaluate_and_map_to_output_range(x_buffer[element_index].x, (real)function_index) * radius_scale;

							r = PIN(r, volume->radius_fraction_minimum, 1.0f);
							x_buffer[element_index].r = r;
							x_buffer[element_index].r_sum = (element_index > 0 ? x_buffer[element_index - 1].r_sum : 0.0f) + r;
						}
					}

					match_vassert(THIS_FILE, 220, runtime_offset_results[function_index].iterations >= volume->x_buffer_minimum_iterations && runtime_offset_results[function_index].iterations <= volume->x_buffer_maximum_iterations,
						"IN_RANGE( volume->runtime_offset_results[function_index].iterations, volume->x_buffer_min_iterations, volume->x_buffer_max_iterations)");
				}

				match_free(THIS_FILE, 223, x_buffer);
			}
			else
			{
				volume->runtime_flags |= FLAG(_light_volume_runtime_linear_offsets_bit) | FLAG(_light_volume_runtime_out_of_memory_bit);
			}
		}
	}

	return true;
}
