/* ---------- headers */

#include "physics/havok_tag_shapes.h"
#include "physics/physics_model_shapes.h"

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "math/real_math.h"
#include "physics/character_physics_definitions.h"
#include "physics/havok.h"
#include "physics/havok_utilities.h"
#include "physics/physics_model_definitions.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\physics\\character_physics_definitions.cpp"

/* ---------- macros */

#define character_physics_definition_get_pill(character_physics_definition, pills_block_index) \
	TAG_BLOCK_GET_ELEMENT(&(character_physics_definition)->pills, pills_block_index, s_physics_model_pill)

/* ---------- public code */

#ifdef TAG_BUILD

bool character_physics_definition_postprocess(long tag_index, s_character_physics_definition *character_physics_definition, bool for_runtime)
{
	if (!for_runtime)
	{
		real const k_default_radius = 0.1f;
		real const k_minimum_pill_length = 0.001f;
		real const k_dead_size_scale = 0.35f;
		real const k_minimum_mass = 30.0f;
		bool centered_at_origin = character_physics_definition->flags.test(s_character_physics_definition::_centered_at_origin_bit);
		bool shape_spherical = character_physics_definition->flags.test(s_character_physics_definition::_shape_spherical_bit);

		tag_block_resize(&character_physics_definition->pills, 0);
		tag_block_resize(&character_physics_definition->spheres, 0);

		if (character_physics_definition->collision_radius <= 0.0f)
		{
			character_physics_definition->collision_radius = k_default_radius;
		}
		character_physics_definition->collision_radius = FLOOR(character_physics_definition->collision_radius, get_havok_constants()->havok_collision_tolerance);

		real minimum_height = character_physics_definition->collision_radius + character_physics_definition->collision_radius + k_minimum_pill_length;
		character_physics_definition->collision_height_crouching = MAX(minimum_height, character_physics_definition->collision_height_crouching);
		character_physics_definition->collision_height_standing = MAX(minimum_height, character_physics_definition->collision_height_standing);

		tag_block_resize(&character_physics_definition->dead_spheres, s_character_physics_definition::k_dead_size_count);
		for (long dead_size_index = 0; dead_size_index < s_character_physics_definition::k_dead_size_count; dead_size_index++)
		{
			real radius = (dead_size_index * k_dead_size_scale + 1.0f) * character_physics_definition->collision_radius;
			s_physics_model_sphere *dead_sphere = TAG_BLOCK_GET_ELEMENT(&character_physics_definition->dead_spheres, dead_size_index, s_physics_model_sphere);

			new (&dead_sphere->sphere_shape) hkSphereShape(radius);
			new (&dead_sphere->transform_shape) hkTransformShape(&dead_sphere->sphere_shape);
			real offset = 0.0f;

			if (!centered_at_origin)
			{
				offset = radius;
			}
			hkRotation &rotation = dead_sphere->transform_shape.getTransform().getRotation();

			rotation.getColumn(0).set(1.0f, 0.0f, 0.0f);
			rotation.getColumn(1).set(0.0f, 1.0f, 0.0f);
			rotation.getColumn(2).set(0.0f, 0.0f, 1.0f);
			dead_sphere->transform_shape.getTransform().getTranslation().set(0.0f, 0.0f, offset);
		}

		if (shape_spherical)
		{
			tag_block_resize(&character_physics_definition->spheres, s_character_physics_definition::k_shape_type_count);
			for (long shape_type = 0; shape_type < s_character_physics_definition::k_shape_type_count; shape_type++)
			{
				s_physics_model_sphere *sphere = TAG_BLOCK_GET_ELEMENT(&character_physics_definition->spheres, shape_type, s_physics_model_sphere);

				new (&sphere->sphere_shape) hkSphereShape(character_physics_definition->collision_radius);
				new (&sphere->transform_shape) hkTransformShape(&sphere->sphere_shape);
				real offset = 0.0f;

				if (!centered_at_origin)
				{
					offset = character_physics_definition->collision_radius;
				}
				hkRotation &rotation = sphere->transform_shape.getTransform().getRotation();

				rotation.getColumn(0).set(1.0f, 0.0f, 0.0f);
				rotation.getColumn(1).set(0.0f, 1.0f, 0.0f);
				rotation.getColumn(2).set(0.0f, 0.0f, 1.0f);
				sphere->transform_shape.getTransform().getTranslation().set(0.0f, 0.0f, offset);
			}
		}
		else
		{
			tag_block_resize(&character_physics_definition->pills, s_character_physics_definition::k_shape_type_count);
			for (long shape_type = 0; shape_type < s_character_physics_definition::k_shape_type_count; shape_type++)
			{
				s_physics_model_pill *pill = character_physics_definition_get_pill(character_physics_definition, shape_type);
				real height = 0.0f;

				switch (shape_type)
				{
				case s_character_physics_definition::_shape_type_standing:
					height = character_physics_definition->collision_height_standing;
					break;
				case s_character_physics_definition::_shape_type_crouching:
					height = character_physics_definition->collision_height_crouching;
					break;
				default:
					match_unreachable(THIS_FILE, 240);
					break;
				}

				hkVector4 bottom(0.0f, 0.0f, character_physics_definition->collision_radius);
				hkVector4 top(0.0f, 0.0f, height - character_physics_definition->collision_radius);

				if (centered_at_origin)
				{
					real half_height = height * 0.5f;

					top(2) = top(2) - half_height;
					bottom(2) = bottom(2) - half_height;
				}

				new (&pill->pill_shape) c_capsule_shape(top, bottom, character_physics_definition->collision_radius);
			}
		}

		character_physics_definition->collision_mass = havok_compute_runtime_mass_from_definition_mass(FLOOR(character_physics_definition->collision_mass, k_minimum_mass));

		character_physics_definition->collision_global_material_type = c_global_material_type(character_physics_definition->collision_global_material_name);
		if (!character_physics_definition->collision_global_material_type.valid())
		{
			character_physics_definition->collision_global_material_type = k_global_material_type_default;
			error(_error_category_object_materials, _error_silent, "### character '%s' has no valid collision global material name set.  Using default material", tag_get_name(tag_index));
		}

		character_physics_definition->dead_collision_global_material_type = c_global_material_type(character_physics_definition->dead_collision_global_material_name);
		if (!character_physics_definition->dead_collision_global_material_type.valid())
		{
			character_physics_definition->dead_collision_global_material_type = k_global_material_type_default;
			error(_error_category_object_materials, _error_silent, "### character '%s' has no valid dead collision global material name set.  Using default material", tag_get_name(tag_index));
		}

		character_physics_definition->ground.runtime_minimum_normal_k = cosine(character_physics_definition->ground.maximum_slope_angle);
		character_physics_definition->ground.runtime_downhill_k0 = sine(-character_physics_definition->ground.downhill_falloff_angle);
		character_physics_definition->ground.runtime_downhill_k1 = sine(-character_physics_definition->ground.downhill_cutoff_angle);
		character_physics_definition->ground.runtime_uphill_k0 = sine(character_physics_definition->ground.uphill_falloff_angle);
		character_physics_definition->ground.runtime_uphill_k1 = sine(character_physics_definition->ground.uphill_cutoff_angle);

		character_physics_definition_fixup(character_physics_definition);
	}

	return true;
}

#endif

void character_physics_definition_fixup(s_character_physics_definition *character_physics_definition)
{
	for (long dead_physics_index = 0; dead_physics_index < character_physics_definition->dead_spheres.count; dead_physics_index++)
	{
		s_physics_model_sphere *dead_sphere = TAG_BLOCK_GET_ELEMENT(&character_physics_definition->dead_spheres, dead_physics_index, s_physics_model_sphere);

		new (&dead_sphere->sphere_shape) c_sphere_shape(true);
		new (&dead_sphere->transform_shape) c_transform_shape(true, NULL, &dead_sphere->sphere_shape);

		match_assert(THIS_FILE, 373, dead_sphere->sphere_shape.getReferenceCount()==k_minimum_physics_model_shape_reference_count);
		match_assert(THIS_FILE, 374, dead_sphere->transform_shape.getReferenceCount()==k_minimum_physics_model_shape_reference_count);
	}

	for (long pills_block_index = 0; pills_block_index < character_physics_definition->pills.count; pills_block_index++)
	{
		new (&character_physics_definition_get_pill(character_physics_definition, pills_block_index)->pill_shape) c_capsule_shape(true);

		match_assert(THIS_FILE, 382, character_physics_definition_get_pill(character_physics_definition, pills_block_index)->pill_shape.getReferenceCount()==k_minimum_physics_model_shape_reference_count);
	}

	for (long spheres_block_index = 0; spheres_block_index < character_physics_definition->spheres.count; spheres_block_index++)
	{
		s_physics_model_sphere *sphere = TAG_BLOCK_GET_ELEMENT(&character_physics_definition->spheres, spheres_block_index, s_physics_model_sphere);

		new (&sphere->sphere_shape) c_sphere_shape(true);
		new (&sphere->transform_shape) c_transform_shape(true, NULL, &sphere->sphere_shape);

		match_assert(THIS_FILE, 393, sphere->sphere_shape.getReferenceCount()==k_minimum_physics_model_shape_reference_count);
		match_assert(THIS_FILE, 394, sphere->transform_shape.getReferenceCount()==k_minimum_physics_model_shape_reference_count);
	}
}

hkShape const *character_physics_definition_get_shape(s_character_physics_definition const *character_physics_definition, s_character_physics_definition::e_shape_type type)
{
	hkShape const *shape = NULL;

	if (character_physics_definition->pills.count != 0)
	{
		shape = &character_physics_definition_get_pill(character_physics_definition, type)->pill_shape;
	}
	else
	{
		shape = &TAG_BLOCK_GET_ELEMENT(&character_physics_definition->spheres, type, s_physics_model_sphere)->transform_shape;
	}

	return shape;
}
