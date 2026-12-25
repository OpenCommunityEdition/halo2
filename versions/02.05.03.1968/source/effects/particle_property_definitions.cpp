/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/particle_property_definitions.h"
#include "math/color_math.h"

/* ---------- public code */

real c_particle_property::evaluate(real const *variables) const
{
	real result = m_function.evaluate(variables[m_input_index], variables[m_range_input_index]);

	result = m_function.map_to_output_range(result);

	switch (m_output_modifier_type)
	{
	case _output_modifier_add:
		result += variables[m_output_modifier_input_index];
		break;
	case _output_modifier_multiply:
		result *= variables[m_output_modifier_input_index];
		break;
	}

	return result;
}

unsigned long c_particle_property::evaluate_color(real const *variables) const
{
	real result = evaluate(variables);

	return m_function.evaluate_color(result);
}

void c_particle_property::evaluate_color(real const *variables, real_rgb_color *color) const
{
	real result = evaluate(variables);

	m_function.evaluate_color(result, color);
}
