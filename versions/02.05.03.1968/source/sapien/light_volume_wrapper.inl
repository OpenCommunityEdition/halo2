/* ---------- constants */

#define LIGHT_VOLUME_WRAPPER_INL "..\\..\\source\\sapien\\light_volume_wrapper.inl"

#define DEGREES_TO_RADIANS(degrees) ((degrees) * (_pi / 180.0f))
#define RADIANS_TO_DEGREES(radians) ((radians) * (180.0f / _pi))

#define MINIMUM_LIGHT_WIDTH 0.015625f
#define MINIMUM_LIGHT_HEIGHT_SCALE 0.0625f
#define MAXIMUM_LIGHT_HEIGHT_SCALE 16.0f
#define MINIMUM_LIGHT_NEAR_DISTANCE 0.0078125f
#define MINIMUM_LIGHT_FALLOFF_LENGTH 0.125f
#define MINIMUM_LIGHT_FIELD_OF_VIEW (DEGREES_TO_RADIANS(15.0f))
#define MAXIMUM_LIGHT_FIELD_OF_VIEW (DEGREES_TO_RADIANS(120.0f))
#define MAXIMUM_LIGHT_TARGET_ANGLE (DEGREES_TO_RADIANS(60.0f))

/* ---------- code */

template<typename t_type>
inline void light_volume_attribute<t_type>::set_value(s_scenario_light *light, t_type const &value)
{
	set_value_custom_flags(light, value, global_light_volume_editing_flags);
}

template<typename t_type>
inline t_type member_light_volume_attribute<t_type>::get_value(s_scenario_light const &light) const
{
	return *(t_type const *)((byte const *)&light + (long)offset);
}

template<typename t_type>
inline void member_light_volume_attribute<t_type>::set_value_custom_flags(s_scenario_light *light, t_type const &value, boost::shared_ptr<light_volume_editing_flags> flags)
{
	match_vwarn(LIGHT_VOLUME_WRAPPER_INL, 40, false, NULL);
}

void light_get_local_transform(s_scenario_light const &light, real_matrix4x3 *transform)
{
	matrix4x3_rotation_from_angles(transform, light.object.rotation.yaw, light.object.rotation.pitch, light.object.rotation.roll);
	transform->position = light.object.position;
}

real light_definition_get_aspect_ratio(light_definition const *definition)
{
	real aspect_ratio = 1.0f;

	if (definition && definition->gel.map.index != NONE)
	{
		bitmap_group *group = bitmap_group_get(definition->gel.map.index);

		if (group->type == _bitmap_group_type_2d_textures)
		{
			bitmap_data *bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, 0, bitmap_data);

			if (bitmap)
			{
				aspect_ratio = (real)bitmap->width / (real)bitmap->height;
			}
		}
	}

	return aspect_ratio;
}

real light_definition_get_default_width(light_definition const *definition)
{
	return definition && definition->geometry.frustum.near_width >= MINIMUM_LIGHT_WIDTH ? definition->geometry.frustum.near_width : 1.0f;
}

real light_definition_get_default_height_scale(light_definition const *definition)
{
	return definition && definition->geometry.frustum.height_scale >= MINIMUM_LIGHT_HEIGHT_SCALE && definition->geometry.frustum.height_scale <= MAXIMUM_LIGHT_HEIGHT_SCALE ?
		definition->geometry.frustum.height_scale : 1.0f;
}

real light_definition_get_default_field_of_view(light_definition const *definition)
{
	if (definition)
	{
		real field_of_view = RADIANS_TO_DEGREES(definition->geometry.frustum.field_of_view);

		if (field_of_view >= 15.0f && field_of_view <= 120.0f)
		{
			return definition->geometry.frustum.field_of_view;
		}
	}

	return DEGREES_TO_RADIANS(60.0f);
}

real light_definition_get_default_cutoff(light_definition const *definition)
{
	return definition && definition->geometry.frustum.falloff_distance - MINIMUM_LIGHT_NEAR_DISTANCE >= MINIMUM_LIGHT_FALLOFF_LENGTH ?
		definition->geometry.frustum.cutoff_distance : 1.0f;
}

real light_definition_get_default_falloff(light_definition const *definition)
{
	if (definition && definition->geometry.frustum.falloff_distance >= MINIMUM_LIGHT_NEAR_DISTANCE &&
		definition->geometry.frustum.falloff_distance <= light_definition_get_default_cutoff(definition) - MINIMUM_LIGHT_FALLOFF_LENGTH)
	{
		return definition->geometry.frustum.falloff_distance;
	}

	return (light_definition_get_default_cutoff(definition) + MINIMUM_LIGHT_NEAR_DISTANCE - MINIMUM_LIGHT_FALLOFF_LENGTH) * 0.5f;
}

real light_definition_get_sphere_radius(light_definition const *definition)
{
	return definition ? definition->geometry.spherical.diffuse_radius : 1.0f;
}

scenario_object_palette_entry *light_get_palette_entry(s_scenario_light const &light)
{
	return light.header.palette_entry_index != NONE ?
		TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->lights_palette, light.header.palette_entry_index, scenario_object_palette_entry) : NULL;
}

light_definition *light_get_definition(s_scenario_light const &light)
{
	scenario_object_palette_entry *entry = light_get_palette_entry(light);

	return entry && entry->reference.index != NONE ? light_definition_get(entry->reference.index) : NULL;
}

short light_get_type(s_scenario_light const &light)
{
	if (TEST_FLAG(light.light.flags, _scenario_light_custom_geometry_bit))
	{
		return light.light.type;
	}
	else
	{
		light_definition *definition = light_get_definition(light);

		return definition ? definition->geometry.geometry_type : _light_type_projective;
	}
}

inline real light_get_actual_value(s_scenario_light const &light, real const &value, real (*get_default_value)(light_definition const *definition), bool default_if_zero)
{
	if (TEST_FLAG(light.light.flags, _scenario_light_custom_geometry_bit) && (!default_if_zero || value != 0.0f))
	{
		return value;
	}

	return get_default_value(light_get_definition(light));
}

real light_get_near_width(s_scenario_light const &light, bool default_if_zero)
{
	return light_get_type(light) == _light_type_pyramid ? 0.0f :
		light_get_actual_value(light, light.light.width, light_definition_get_default_width, default_if_zero);
}

real light_get_horizontal_fov(s_scenario_light const &light, bool default_if_zero)
{
	return light_get_type(light) == _light_type_orthogonal ? 0.0f :
		light_get_actual_value(light, light.light.field_of_view, light_definition_get_default_field_of_view, default_if_zero);
}

real light_get_falloff_distance(s_scenario_light const &light, bool default_if_zero)
{
	return light_get_actual_value(light, light.light.falloff_distance, light_definition_get_default_falloff, default_if_zero);
}

real light_get_cutoff_distance(s_scenario_light const &light, bool default_if_zero)
{
	return light_get_actual_value(light, light.light.cutoff_distance,
		light_get_type(light) == _light_type_spherical ? light_definition_get_sphere_radius : light_definition_get_default_cutoff, default_if_zero);
}

real light_get_aspect_ratio(s_scenario_light const &light)
{
	return light_get_actual_value(light, light.light.height_scale, light_definition_get_default_height_scale, false) /
		light_definition_get_aspect_ratio(light_get_definition(light));
}

real light_get_projection_width(s_scenario_light const &light, real distance)
{
	real width = light_get_near_width(light, false);

	return (real)tan(light_get_horizontal_fov(light, false) * 0.5f) * distance * 2.0f + width;
}

real_point3d light_get_target_point(s_scenario_light const &light)
{
	if (TEST_FLAG(light.light.flags, _scenario_light_custom_geometry_bit))
	{
		return light.light.target_point;
	}
	else
	{
		real_matrix4x3 transform;
		real_point3d target_point = *global_origin3d;

		target_point.z = light_get_cutoff_distance(light, false);
		light_get_local_transform(light, &transform);
		matrix4x3_transform_point(&transform, &target_point, &target_point);

		return target_point;
	}
}

bool valid_light_local_target_point(real_point3d const &point)
{
	return point.z >= MINIMUM_LIGHT_FALLOFF_LENGTH && (real)sqrt(point.x * point.x + point.y * point.y) / ((real)tan(MAXIMUM_LIGHT_TARGET_ANGLE) * point.z) - 1.0f < _valid_real_epsilon;
}

bool valid_light_target_point(s_scenario_light const &light)
{
	real_matrix4x3 transform;
	real_point3d local_target_point;

	light_get_local_transform(light, &transform);
	matrix4x3_inverse_transform_point(&transform, &light.light.target_point, &local_target_point);

	return valid_light_local_target_point(local_target_point);
}

void move_target_point_to_cutoff_plane(s_scenario_light *light)
{
	real_matrix4x3 transform;
	real_point3d local_target_point;

	light_get_local_transform(*light, &transform);
	matrix4x3_inverse_transform_point(&transform, &light->light.target_point, &local_target_point);

	if (local_target_point.z >= MINIMUM_LIGHT_NEAR_DISTANCE)
	{
		real scale = light_get_cutoff_distance(*light, false) / local_target_point.z;

		local_target_point.x *= scale;
		local_target_point.y *= scale;
		local_target_point.z *= scale;
		matrix4x3_transform_point(&transform, &local_target_point, &light->light.target_point);
	}
}
