#ifndef __FUNCTION_DEFINITIONS_H__
#define __FUNCTION_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"
#include "tag_files/tag_groups.h"

/* ---------- types */

class c_function_definition
{
public:
	enum
	{
		k_maximum_colors_per_function_field = 4,
		k_maximum_graph_count = 2,
	};

	enum e_function_type
	{
		_function_type_identity = 0,
		_function_type_constant,
		_function_type_transition,
		_function_type_periodic,
		_function_type_linear,
		_function_type_linear_key,
		_function_type_multi_linear_key,
		_function_type_spline,
		_function_type_multi_spline,
		k_function_type_count,
	};

	enum e_color_graph_type
	{
		_function_color_graph_type_scalar = 0,
		_function_color_graph_type_one_color,
		_function_color_graph_type_two_color,
		_function_color_graph_type_three_color,
		_function_color_graph_type_four_color,
		k_function_color_graph_type_count,
	};

	real evaluate(real input, real range) const;
	real map_to_output_range(real normalized_output) const;
	unsigned long evaluate_color(real input) const;
	void evaluate_color(real input, real_rgb_color *out_color) const;
	real get_clamp_range_min(void) const;
	real get_clamp_range_max(void) const;
	unsigned char get_color_graph_type(void) const;
	bool get_ranged(void) const;

#ifdef TAG_BUILD
	bool get_ranged(void) const;
	void postprocess(void);
	void calc_default_values(void);
	void set_function_type(unsigned char function_type);

	static bool postprocess(long tag_index, void *element, bool for_editing);
#endif

private:
	unsigned char m_function_type;
	unsigned char m_flags : 4;
	unsigned char m_color_graph_type : 4;
	union
	{
		unsigned char m_function_index[k_maximum_graph_count];
		unsigned char m_control_point_count[k_maximum_graph_count];
	};
	union
	{
		unsigned long m_colors[k_maximum_colors_per_function_field];
		struct
		{
			real m_clamp_range_min;
			real m_clamp_range_max;
		};
	};
	tag_block m_data;
};

/* ---------- globals */

#ifdef TAG_BUILD
extern enum_definition function_type_enum_definition;
extern enum_definition color_graph_type_enum_definition;
extern tag_block_definition mapping_function_block;
extern tag_struct_definition mapping_function;
#endif

#endif // __FUNCTION_DEFINITIONS_H__
