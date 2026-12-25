/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "geometry/geometry_definitions_new.h"
#include "math/color_math.h"
#include "shaders/old_shader_definitions.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "tag_files/tag_group_tags.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\geometry\\geometry_definitions.cpp"

/* ---------- public code */

long geometry_classification_get_max_nodes_per_vertex(long classification)
{
	long max_nodes_per_vertex = NONE;

	switch (classification)
	{
	case _geometry_classification_worldspace:
		max_nodes_per_vertex = 0;
		break;

	case _geometry_classification_rigid:
	case _geometry_classification_rigid_boned:
		max_nodes_per_vertex = 1;
		break;

	case _geometry_classification_skinned:
		max_nodes_per_vertex = MAXIMUM_NODES_PER_GEOMETRY_VERTEX;
		break;

	default:
		match_unreachable(THIS_FILE, 2180);
		break;
	}

	return max_nodes_per_vertex;
}

bool geometry_classification_is_software_skinned(long classification)
{
	bool result = false;

	switch (classification)
	{
	case _geometry_classification_worldspace:
	case _geometry_classification_rigid:
	case _geometry_classification_rigid_boned:
		result = false;
		break;

	case _geometry_classification_skinned:
		result = true;
		break;

	default:
		match_unreachable(THIS_FILE, 2202);
		break;
	}

	return result;
}

bool geometry_classification_is_hardware_skinned(long classification)
{
	return !geometry_classification_is_software_skinned(classification);
}

bool geometry_part_type_is_opaque(long part_type)
{
	bool result = false;

	switch (part_type)
	{
	case _geometry_part_type_opaque_shadow_only:
	case _geometry_part_type_opaque_shadow_casting:
	case _geometry_part_type_opaque_non_shadowing:
		result = true;
		break;

	case _geometry_part_type_transparent:
		result = false;
		break;

	default:
		match_unreachable(THIS_FILE, 2230);
		break;
	}

	return result;
}

bool geometry_part_type_is_shadow_casting(long part_type)
{
	bool result = false;

	switch (part_type)
	{
	case _geometry_part_type_opaque_shadow_only:
	case _geometry_part_type_opaque_shadow_casting:
		result = true;
		break;

	case _geometry_part_type_opaque_non_shadowing:
	case _geometry_part_type_transparent:
		result = false;
		break;

	default:
		match_unreachable(THIS_FILE, 2252);
		break;
	}

	return result;
}

bool geometry_part_type_is_shadow_only(long part_type)
{
	bool result = false;

	switch (part_type)
	{
	case _geometry_part_type_opaque_shadow_only:
		result = true;
		break;

	case _geometry_part_type_opaque_shadow_casting:
	case _geometry_part_type_opaque_non_shadowing:
	case _geometry_part_type_transparent:
		result = false;
		break;

	default:
		match_unreachable(THIS_FILE, 2274);
		break;
	}

	return result;
}

bool geometry_part_type_is_transparent(long part_type)
{
	return !geometry_part_type_is_opaque(part_type);
}

long geometry_material_get_diffuse_map_index(geometry_material const *material)
{
	long bitmap_index = NONE;

	if (material)
	{
		if (material->shader.index != NONE)
		{
			s_shader_definition const *shader = (s_shader_definition const *)tag_get(SHADER_DEFINITION_TAG, material->shader.index);

			shader_get_property(&shader->parameters, shader->shader_template.index, _shader_parameter_type_bitmap, _shader_property_type_diffuse_map, &bitmap_index);
		}
		else if (material->old_shader.index != NONE)
		{
			shader const *old_shader = (shader const *)tag_get(OLD_SHADER_DEFINITION_TAG, material->old_shader.index);

			if (old_shader->base.type == _shader_type_environment)
			{
				_shader_environment const *environment = &((shader_environment const *)shader_get_and_verify_type(old_shader, _shader_type_environment))->environment;

				bitmap_index = environment->diffuse.base_map.index;
			}
			else if (old_shader->base.type == _shader_type_stencilshadow)
			{
				_shader_stencilshadow const *stencilshadow = &((shader_stencilshadow const *)shader_get_and_verify_type(old_shader, _shader_type_stencilshadow))->stencilshadow;

				bitmap_index = stencilshadow->base_map.index;
			}
		}
	}

	return bitmap_index;
}

long geometry_material_get_lightmap_emissive_map_index(geometry_material const *material)
{
	long bitmap_index = NONE;

	if (material)
	{
		if (material->shader.index != NONE)
		{
			s_shader_definition const *shader = (s_shader_definition const *)tag_get(SHADER_DEFINITION_TAG, material->shader.index);

			shader_get_property(&shader->parameters, shader->shader_template.index, _shader_parameter_type_bitmap, _shader_property_type_lightmap_emissive_map, &bitmap_index);
		}
		else if (material->old_shader.index != NONE)
		{
			shader const *old_shader = (shader const *)tag_get(OLD_SHADER_DEFINITION_TAG, material->old_shader.index);

			if (old_shader->base.type == _shader_type_environment)
			{
				_shader_environment const *environment = &((shader_environment const *)shader_get_and_verify_type(old_shader, _shader_type_environment))->environment;

				if (TEST_BIT(environment->self_illumination.flags, _shader_environment_self_illumination_lightmap_emissive_bit))
				{
					bitmap_index = environment->self_illumination.map.index;
				}
			}
			else if (old_shader->base.type == _shader_type_transparent_generic)
			{
				_shader_transparent_generic const *generic = &((shader_transparent_generic const *)shader_get_and_verify_type(old_shader, _shader_type_transparent_generic))->generic;

				if (TEST_BIT(generic->lightmap_flags, _shader_transparent_generic_lightmap_emissive_bit) && generic->maps.count > 0)
				{
					shader_transparent_generic_map const *map = TAG_BLOCK_GET_ELEMENT(&generic->maps, 0, shader_transparent_generic_map);

					bitmap_index = map->map.index;
				}
			}
		}
	}

	return bitmap_index;
}

void geometry_material_get_lightmap_emissive_color(geometry_material const *material, real_rgb_color *color)
{
	match_assert(THIS_FILE, 2379, color);

	*color = global_real_argb_white->rgb;

	if (material)
	{
		if (material->shader.index != NONE)
		{
			s_shader_definition const *shader = (s_shader_definition const *)tag_get(SHADER_DEFINITION_TAG, material->shader.index);

			shader_get_property(&shader->parameters, shader->shader_template.index, _shader_parameter_type_color, _shader_property_type_lightmap_emissive_color, color);
		}
		else if (material->old_shader.index != NONE)
		{
			shader const *old_shader = (shader const *)tag_get(OLD_SHADER_DEFINITION_TAG, material->old_shader.index);

			if (old_shader->base.type == _shader_type_environment)
			{
				_shader_environment const *environment = &((shader_environment const *)shader_get_and_verify_type(old_shader, _shader_type_environment))->environment;

				*color = environment->self_illumination.primary_on_color;
			}
		}
	}
}

real geometry_material_get_lightmap_emissive_power(geometry_material const *material)
{
	real emissive_power = 1.0f;

	if (material)
	{
		if (material->shader.index != NONE)
		{
			s_shader_definition const *shader = (s_shader_definition const *)tag_get(SHADER_DEFINITION_TAG, material->shader.index);

			shader_get_property(&shader->parameters, shader->shader_template.index, _shader_parameter_type_value, _shader_property_type_lightmap_emissive_power, &emissive_power);
		}
		else if (material->old_shader.index != NONE)
		{
			shader const *old_shader = (shader const *)tag_get(OLD_SHADER_DEFINITION_TAG, material->old_shader.index);

			if (old_shader->base.type == _shader_type_environment)
			{
				_shader_environment const *environment = &((shader_environment const *)shader_get_and_verify_type(old_shader, _shader_type_environment))->environment;

				if (environment->self_illumination.lightmap_emissive_power > 0.0f)
				{
					emissive_power = environment->self_illumination.lightmap_emissive_power;
				}
			}
			else if (old_shader->base.type == _shader_type_transparent_generic)
			{
				_shader_transparent_generic const *generic = &((shader_transparent_generic const *)shader_get_and_verify_type(old_shader, _shader_type_transparent_generic))->generic;

				if (generic->lightmap_emissive_power > 0.0f)
				{
					emissive_power = generic->lightmap_emissive_power;
				}
			}
		}
	}

	return emissive_power;
}

real geometry_material_get_lightmap_resolution_scale(geometry_material const *material)
{
	real resolution_scale = 1.0f;

	if (material)
	{
		if (material->shader.index != NONE)
		{
			s_shader_definition const *shader = (s_shader_definition const *)tag_get(SHADER_DEFINITION_TAG, material->shader.index);

			shader_get_property(&shader->parameters, shader->shader_template.index, _shader_parameter_type_value, _shader_property_type_lightmap_resolution_scale, &resolution_scale);
		}
		else if (material->old_shader.index != NONE)
		{
			shader const *old_shader = (shader const *)tag_get(OLD_SHADER_DEFINITION_TAG, material->old_shader.index);

			if (old_shader->base.type == _shader_type_environment)
			{
				_shader_environment const *environment = &((shader_environment const *)shader_get_and_verify_type(old_shader, _shader_type_environment))->environment;

				if (environment->lightmap_resolution_scale > 0.0f)
				{
					resolution_scale = environment->lightmap_resolution_scale;
				}
			}
		}

		{
			geometry_material_property const *property = geometry_material_get_property_by_type(material, _geometry_material_property_lightmap_resolution);

			if (property)
			{
				resolution_scale *= property->real_value;
			}
		}
	}

	return resolution_scale;
}

geometry_material_property const *geometry_material_get_property_by_type(geometry_material const *material, word property_type)
{
	geometry_material_property const *result = NULL;

	if (material)
	{
		for (long property_index = 0; property_index < material->properties.count; property_index++)
		{
			geometry_material_property const *property = TAG_BLOCK_GET_ELEMENT(&material->properties, 0, geometry_material_property);

			if (property->type == property_type)
			{
				result = property;
				break;
			}
		}
	}

	return result;
}
