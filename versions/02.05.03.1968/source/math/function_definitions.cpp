/* ---------- headers */

#include "cseries/cseries.h"
#include "math/function_definitions.h"
#include "math/periodic_functions.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\math\\function_definitions.cpp"

enum
{
	_function_flag_range_bit = 0,
};

/* ---------- public code */

real c_function_definition::evaluate(real input, real range) const
{
	real result = 0.0f;
	real const *values = (real const *)m_data.address;

	switch (m_function_type)
	{
	case _function_type_identity:
	{
		result = input;
	}
	break;
	case _function_type_constant:
	{
		result = values[0];

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 1;
			result = (1.0f - range) * result + range * values[0];
		}
	}
	break;
	case _function_type_transition:
	{
		result = transition_function_evaluate(m_function_index[0], input);
		result = (values[1] - values[0]) * result + values[0];

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 2;

			real temp = transition_function_evaluate(m_function_index[1], input);
			temp = (values[1] - values[0]) * temp + values[0];
			result = (1.0f - range) * result + temp * range;
		}
	}
	break;
	case _function_type_periodic:
	{
		result = periodic_function_evaluate(m_function_index[0], values[0] * input + values[1]);
		result = (values[3] - values[2]) * result + values[2];

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 4;

			real temp = periodic_function_evaluate(m_function_index[1], values[0] * input + values[1]);
			temp = (values[3] - values[2]) * temp + values[2];
			result = (1.0f - range) * result + temp * range;
		}
	}
	break;
	case _function_type_linear:
	{
		result = values[4] * input + values[5];

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 6;
			result = (1.0f - range) * result + (values[4] * input + values[5]) * range;
		}
	}
	break;
	case _function_type_linear_key:
	{
		real t_vector[4];

		t_vector[0] = 1.0f;
		t_vector[1] = PIN((input - values[9]) * values[13], 0.0f, 1.0f);
		t_vector[2] = PIN((input - values[10]) * values[14], 0.0f, 1.0f);
		t_vector[3] = PIN((input - values[11]) * values[15], 0.0f, 1.0f);
		result = t_vector[0] * values[16] + t_vector[1] * values[17] + t_vector[2] * values[18] + t_vector[3] * values[19];

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 20;

			t_vector[0] = 1.0f;
			t_vector[1] = PIN((input - values[9]) * values[13], 0.0f, 1.0f);
			t_vector[2] = PIN((input - values[10]) * values[14], 0.0f, 1.0f);
			t_vector[3] = PIN((input - values[11]) * values[15], 0.0f, 1.0f);
			result = (1.0f - range) * result +
				(t_vector[0] * values[16] + t_vector[1] * values[17] + t_vector[2] * values[18] + t_vector[3] * values[19]) * range;
		}
	}
	break;
	case _function_type_spline:
	{
		real const *values = TAG_BLOCK_GET_ELEMENT(&m_data, 8, real const);
		real_vector4d t_vector = { input, input, input, 1.0f };

		t_vector.j *= input;
		t_vector.i *= t_vector.j;
		result = values[0] * t_vector.i + values[1] * t_vector.j + values[2] * t_vector.k + values[3] * t_vector.l;

		if (TEST_FLAG(m_flags, _function_flag_range_bit))
		{
			values += 12;
			result = (1.0f - range) * result +
				(values[0] * t_vector.i + values[1] * t_vector.j + values[2] * t_vector.k + values[3] * t_vector.l) * range;
		}
	}
	break;
	}

	return PIN(result, 0.0f, 1.0f);
}

real c_function_definition::map_to_output_range(real normalized_output) const
{
	if (get_color_graph_type() == _function_color_graph_type_scalar)
	{
		real clamp_min = get_clamp_range_min();
		real clamp_max = get_clamp_range_max();

		return PIN((clamp_max - clamp_min) * normalized_output + clamp_min, clamp_min, clamp_max);
	}
	else
	{
		return normalized_output;
	}
}

unsigned long c_function_definition::evaluate_color(real input) const
{
	unsigned long result = 0xFFFFFFFF;

	match_vassert(THIS_FILE, 237, m_color_graph_type < k_function_color_graph_type_count,
		"c_function_definition::evaluate_color - invalid field type");

	if (m_function_type != _function_type_constant)
	{
		input = PIN(input, 0.0f, 1.0f);

		switch (m_color_graph_type)
		{
		case _function_color_graph_type_scalar:
		{
			unsigned char intensity = (unsigned char)real_to_long_round(input * 255.0f);
			result = 0xFF000000 | (intensity << 16) | (intensity << 8) | intensity;
		}
		break;
		case _function_color_graph_type_one_color:
		{
			result = m_colors[0];
		}
		break;
		case _function_color_graph_type_two_color:
		{
			byte_argb_color color0;
			byte_argb_color color1;

			color0.integer = m_colors[0];
			color1.integer = m_colors[3];

			color0.n[0] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[0] + color1.n[0] * input);
			color0.n[1] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[1] + color1.n[1] * input);
			color0.n[2] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[2] + color1.n[2] * input);
			color0.n[3] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[3] + color1.n[3] * input);
			result = color0.integer;
		}
		break;
		case _function_color_graph_type_three_color:
		{
			byte_argb_color color0;
			byte_argb_color color1;

			input *= 2.0;
			long color_index = real_to_long_floor(input);
			input -= color_index;
			if (color_index >= 2)
			{
				color_index = 1;
				input = 1.0f;
			}

			if (color_index == 0)
			{
				color0.integer = m_colors[0];
				color1.integer = m_colors[1];
			}
			else
			{
				color0.integer = m_colors[1];
				color1.integer = m_colors[3];
			}

			color0.n[0] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[0] + color1.n[0] * input);
			color0.n[1] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[1] + color1.n[1] * input);
			color0.n[2] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[2] + color1.n[2] * input);
			color0.n[3] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[3] + color1.n[3] * input);
			result = color0.integer;
		}
		break;
		case _function_color_graph_type_four_color:
		{
			byte_argb_color color0;
			byte_argb_color color1;

			input *= 3.0;
			long color_index = real_to_long_floor(input);
			input -= color_index;
			if (color_index >= 3)
			{
				color_index = 2;
				input = 1.0f;
			}

			color0.integer = m_colors[color_index];
			color1.integer = m_colors[color_index + 1];

			color0.n[0] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[0] + color1.n[0] * input);
			color0.n[1] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[1] + color1.n[1] * input);
			color0.n[2] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[2] + color1.n[2] * input);
			color0.n[3] = (unsigned char)real_to_long_round((1.0 - input) * color0.n[3] + color1.n[3] * input);
			result = color0.integer;
		}
		break;
		}
	}
	else
	{
		result = m_colors[0];
	}

	return result;
}

void c_function_definition::evaluate_color(real input, real_rgb_color *out_color) const
{
}

real c_function_definition::get_clamp_range_min(void) const
{
	if (get_color_graph_type() == _function_color_graph_type_scalar)
	{
		return m_clamp_range_min;
	}
	else
	{
		return 0.0f;
	}
}

real c_function_definition::get_clamp_range_max(void) const
{
	if (get_color_graph_type() == _function_color_graph_type_scalar)
	{
		return m_clamp_range_max;
	}
	else
	{
		return 1.0f;
	}
}

unsigned char c_function_definition::get_color_graph_type(void) const
{
	return m_color_graph_type;
}
