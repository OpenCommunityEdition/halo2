/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/particle.h"
#include "effects/particle_system.h"
#include "effects/particle_variable_definitions.h"
#include "game/game_time.h"

/* ---------- public code */

real c_particle_variable_definition::calculate(c_particle_system const *system, c_particle const *particle, real const *variables, unsigned long variable_count) const
{
	real result = 0.0f;
	real input = 0.0f;

	switch (m_input_type)
	{
	case _variable_input_particle_age:
		if (particle != NULL)
		{
			input = particle->m_age;
		}
		break;
	case _variable_input_particle_emission_time:
		if (particle != NULL)
		{
			input = particle->m_emission_time;
		}
		break;
	case _variable_input_particle_random_seed_1:
	case _variable_input_particle_random_seed_2:
		if (particle != NULL)
		{
			input = particle->m_random_seeds[m_input_type - _variable_input_particle_random_seed_1];
		}
		break;
	case _variable_input_system_age:
		if (system != NULL)
		{
			input = system->get_age();
		}
		break;
	case _variable_input_system_random_seed_1:
	case _variable_input_system_random_seed_2:
		if (system != NULL)
		{
			input = system->get_random_seed(m_input_type - _variable_input_system_random_seed_1);
		}
		break;
	case _variable_input_system_lod:
		if (system != NULL)
		{
			input = system->get_lod();
		}
		break;
	case _variable_input_game_time:
		input = game_time_get() * (1.0f / TICKS_PER_SECOND);
		break;
	case _variable_input_effect_scale_a:
		input = system->get_exported_function(0);
		break;
	case _variable_input_effect_scale_b:
		input = system->get_exported_function(1);
		break;
	}

	result = m_function.evaluate(input, 0.0f);

	if (TEST_FLAG(m_flags, _variable_threshold_bit))
	{
		result = result <= m_threshold ? 0.0f : 1.0f;
	}

	return result;
}
