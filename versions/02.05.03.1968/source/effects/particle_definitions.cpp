/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "effects/particle.h"
#include "effects/particle_definitions.h"
#include "effects/particle_event_definitions.h"
#include "effects/particle_system.h"
#include "effects/particle_variable_definitions.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "rasterizer/xbox/rasterizer_xbox_particles.h"
#include "render/render_submit.h"
#include "shaders/shader_definitions.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\effects\\particle_definitions.cpp"

/* ---------- types */

struct s_particle_runtime_postprocess
{
	byte unknown0[0xC];
	tag_block layers;
};

/* ---------- public code */

void c_particle_definition::update_variables(c_particle_system const *system, c_particle const *particle, real *variables) const
{
	match_vassert(THIS_FILE, 36, variables != NULL, "c_particle_definition::update_variables() - invalid array passed in");
	match_vassert(THIS_FILE, 37, system != NULL, "c_particle_definition::update_variables() - NULL system passed in");
	match_vassert(THIS_FILE, 38, particle != NULL, "c_particle_definition::update_variables() - NULL particle passed in");

	if (m_variables.count > 0)
	{
		c_particle_variable_definition const *variable = TAG_BLOCK_GET_ELEMENT(&m_variables, 0, c_particle_variable_definition const);

		for (long variable_index = 0; variable_index < m_variables.count; variable_index++)
		{
			variables[variable_index] = variable->calculate(system, particle, variables, m_variables.count);
			variable++;
		}
	}
	else
	{
		variables[0] = particle->m_age;
	}
}

void c_particle_definition::render_particles(c_particle_system const *system, c_particle *particles, long shader_index, long layer_index, long pass_index, unsigned short first_particle_index, unsigned short particle_count, unsigned short max_particle_count) const
{
	long bitmap_index = NONE;
	real_matrix4x3 const *matrix = global_identity4x3;
	bitmap_group const *bitmap = NULL;
	bitmap_group_sequence const *sequence = NULL;
	byte center_x = 0;
	byte center_y = 0;

	render_submit_profile_increment(_render_submit_profile_type_visible, _render_submit_geometry_type_particles, _render_submit_attribute_count);
	render_submit_profile_increment(_render_submit_profile_type_visible, _render_submit_geometry_type_particles, _render_submit_attribute_primitives);
	render_submit_profile_increment(_render_submit_profile_type_visible, _render_submit_geometry_type_particles, _render_submit_attribute_calls);

	rasterizer_particle_group_begin(m_billboard_type, particle_count, shader_index, layer_index, pass_index, matrix);

	if (m_shader_parameters.count)
	{
		for (long parameter_index = 0; parameter_index < m_shader_parameters.count; parameter_index++)
		{
			s_shader_parameter const *parameter = TAG_BLOCK_GET_ELEMENT(&m_shader_parameters, parameter_index, s_shader_parameter const);

			if (parameter->bitmap.index != NONE)
			{
				bitmap_index = parameter->bitmap.index;
				break;
			}
		}
	}

	if (bitmap_index != NONE)
	{
		bitmap = bitmap_group_get(bitmap_index);

		if (bitmap->sequences.count > 0)
		{
			sequence = TAG_BLOCK_GET_ELEMENT(&bitmap->sequences, m_first_sequence_index % bitmap->sequences.count, bitmap_group_sequence const);

			if (sequence->sprites.count > 0)
			{
				bitmap_group_sprite const *sprite = TAG_BLOCK_GET_ELEMENT(&sequence->sprites, 0, bitmap_group_sprite const);
				real width = sprite->bounds.x1 - sprite->bounds.x0;
				real height = sprite->bounds.y1 - sprite->bounds.y0;
				real pad;

				if (width > height)
				{
					pad = 128.0f - height / width * 128.0f;
					center_y = (byte)real_to_long_round(pad);
				}
				else if (height > width)
				{
					pad = 128.0f - width / height * 128.0f;
					center_x = (byte)real_to_long_round(pad);
				}
			}
		}
	}

	while (particle_count > 0)
	{
		real_argb_color render_color = *global_real_argb_green;
		real next_frame_blend;
		unsigned long color;
		real_rectangle2d next_bounds;
		real_rectangle2d bounds;
		real variables[k_max_variables];
		real_point3d current_position;
		real_vector3d velocity;
		unsigned long frame_seed2;
		unsigned long frame_seed1;
		unsigned long flip;
		c_particle const *particle;

		render_color.alpha = 0.5f;

		if (first_particle_index == max_particle_count)
		{
			first_particle_index = 0;
		}

		particle = &particles[first_particle_index];

		if (particle->m_age < 1.0f)
		{
			frame_seed1 = *(unsigned long const *)&particle->m_random_seeds[0];
			frame_seed2 = *(unsigned long const *)&particle->m_random_seeds[1];

			update_variables(system, particle, variables);
			color = m_color.evaluate_color(variables);
			color = (color & 0xFFFFFF) | (((unsigned long)(m_alpha.evaluate(variables) * 255.0f) & 0xFF) << 24);
			set_real_rectangle2d(&bounds, 0.0f, 1.0f, 0.0f, 1.0f);
			set_real_rectangle2d(&next_bounds, 0.0f, 1.0f, 0.0f, 1.0f);

			if (bitmap)
			{
				if (TEST_FLAG(m_flags, _particle_select_random_sequence_bit))
				{
					sequence = TAG_BLOCK_GET_ELEMENT(&bitmap->sequences, frame_seed1 % bitmap->sequences.count, bitmap_group_sequence const);
				}

				if (sequence)
				{
					long sprite_count = sequence->sprites.count;

					if (TEST_FLAG(m_flags, _particle_frame_animation_one_shot_bit))
					{
						sprite_count--;
					}

					if (sequence->sprites.count > 0)
					{
						real real_frame_index = sprite_count * m_frame_index.evaluate(variables);
						long frame_index = (long)floor(real_frame_index);
						long next_frame_index = frame_index + 1;
						bitmap_group_sprite const *this_sprite = TAG_BLOCK_GET_ELEMENT(&sequence->sprites, frame_index % sequence->sprites.count, bitmap_group_sprite const);
						bitmap_group_sprite const *next_sprite = TAG_BLOCK_GET_ELEMENT(&sequence->sprites, next_frame_index % sequence->sprites.count, bitmap_group_sprite const);

						next_frame_blend = real_frame_index - frame_index;
						bounds = this_sprite->bounds;
						next_bounds = next_sprite->bounds;
					}
				}
			}

			flip = 0;
			SET_FLAG(flip, _rasterizer_particle_mirror_x_bit, TEST_FLAG(m_flags, _particle_randomly_flip_u_bit) && TEST_FLAG(frame_seed1, 0));
			SET_FLAG(flip, _rasterizer_particle_mirror_y_bit, TEST_FLAG(m_flags, _particle_randomly_flip_v_bit) && TEST_FLAG(frame_seed2, 0));

			current_position = particle->m_position;
			velocity = particle->m_velocity;

			if (system->get_coordinate_system() != c_particle_system_definition::_coordinate_system_world)
			{
				matrix4x3_transform_point(system->get_world_orientation(), &current_position, &current_position);
				matrix4x3_transform_vector(system->get_world_orientation(), &velocity, &velocity);
			}

			rasterizer_particle_group_add_directed(&current_position, &velocity, m_radius.evaluate(variables), m_rotation.evaluate(variables), color, next_frame_blend, flip, &bounds, &next_bounds, center_x, center_y);
			render_submit_profile_add(_render_submit_profile_type_visible, _render_submit_geometry_type_particles, _render_submit_attribute_indices, 4);
		}

		first_particle_index++;
		particle_count--;
	}

	rasterizer_particle_group_end();
}

real c_particle_definition::calc_lifespan(real const *variables) const
{
	match_vassert(THIS_FILE, 245, variables != NULL, "c_particle_definition::calc_lifespan() - invalid array passed in");

	return m_lifespan.evaluate(variables) * 30.0f;
}

void c_particle_definition::fire_event(c_particle_system *system, c_particle *particle, unsigned short event_index, c_particle_event_information const *information) const
{
	if (event_index < m_events.count)
	{
		c_particle_event_definition const *event = TAG_BLOCK_GET_ELEMENT(&m_events, event_index, c_particle_event_definition const);

		event->run(system, particle, information);
	}
}

tag_block *c_particle_definition::get_shader_parameters(void)
{
	return &m_shader_parameters;
}

tag_block const *c_particle_definition::get_shader_parameters(void) const
{
	return &m_shader_parameters;
}

tag_block *c_particle_definition::get_runtime_postprocess_layers(long index)
{
	s_particle_runtime_postprocess *postprocess = TAG_BLOCK_GET_ELEMENT(&m_runtime_postprocess, index, s_particle_runtime_postprocess);

	return &postprocess->layers;
}

tag_block const *c_particle_definition::get_runtime_postprocess_layers(long index) const
{
	s_particle_runtime_postprocess const *postprocess = TAG_BLOCK_GET_ELEMENT(&m_runtime_postprocess, index, s_particle_runtime_postprocess const);

	return &postprocess->layers;
}

long c_particle_definition::get_shader_template_index(void) const
{
	return m_shader_template.index;
}

long c_particle_definition::get_global_lighting_model_index(long index) const
{
	return *TAG_BLOCK_GET_ELEMENT(&m_runtime_global_lighting_models, index, long const);
}
