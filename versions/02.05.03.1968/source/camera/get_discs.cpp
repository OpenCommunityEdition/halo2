void obstacles_get_discs_in_sphere(
	obstacles *obstacles,
	real_point3d const *center,
	real radius,
	real_vector3d const *movement_direction,
	long ignore_source_object_index,
	long ignore_target_object_index)
{
	long object_indices[256];
	short object_count;
	short object_index_index;

	match_vassert(THIS_FILE, 157, ignore_source_object_index != NONE, "matt is bad.");

	object_count = objects_in_sphere(
		FLAG(_object_class_collideable),
		_object_mask_unit | _object_mask_scenery | _object_mask_machine,
		&object_get(ignore_source_object_index)->object.location,
		center,
		radius,
		object_indices,
		NUMBEROF(object_indices));

	for (object_index_index = 0; object_index_index < object_count; object_index_index++)
	{
		long object_index = object_indices[object_index_index];
		object_datum *object = object_get(object_index);

		if (object_index == ignore_source_object_index || object_index == ignore_target_object_index)
		{
			continue;
		}

		if (TEST_FLAG(object->object.flags, _object_static_pathfinding_bit))
		{
			continue;
		}

		if (TEST_FLAG(object->object.flags, _object_hidden_bit))
		{
			continue;
		}

		if (object->object.type == _object_type_biped && TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		{
			continue;
		}

		if (object->object.type == _object_type_machine)
		{
			struct machine_definition *machine_definition = machine_definition_get(object->definition_index);

			if (!TEST_FLAG(machine_definition->machine.flags, _machine_is_pathfinding_obstacle_bit) ||
				(TEST_FLAG(machine_definition->machine.flags, _machine_is_not_pathfinding_obstacle_when_open_bit) && ((machine_datum *)object)->device.position == 1.0f))
			{
				continue;
			}
		}

		if (point_in_sphere(center, &object->object.bounding_sphere_center, object->object.bounding_sphere_radius + radius))
		{
			struct object_definition *object_definition = object_definition_get(object->definition_index);

			if (TEST_FLAG(object_definition->object.flags, _object_not_pathfinding_obstacle_bit))
			{
			}
			else if (object_definition->object.model.index != NONE)
			{
				s_model_definition *model_definition = (s_model_definition *)tag_get(MODEL_DEFINITION_TAG, object_definition->object.model.index);

				if (model_definition->collision_model.index != NONE)
				{
					collision_model_definition *collision_model = (collision_model_definition *)tag_get(COLLISION_MODEL_DEFINITION_TAG, model_definition->collision_model.index);

					if (collision_model->pathfinding_spheres.count > 0)
					{
						real_matrix4x3 world_matrix;
						short sphere_index;

						object_get_world_matrix(object_index, &world_matrix);

						for (sphere_index = 0; sphere_index < collision_model->pathfinding_spheres.count; sphere_index++)
						{
							real_point3d transformed_center;
							real transformed_radius;
							real_vector3d p;
							real r;
							collision_model_pathfinding_sphere *sphere = TAG_BLOCK_GET_ELEMENT(&collision_model->pathfinding_spheres, sphere_index, collision_model_pathfinding_sphere);

							if (sphere->node_index != NONE)
							{
								real_matrix4x3 *matrix = object_get_node_matrix(object_index, sphere->node_index);

								matrix4x3_transform_point(matrix, &sphere->center, &transformed_center);
								transformed_radius = matrix->scale * sphere->radius;
							}
							else
							{
								matrix4x3_transform_point(&world_matrix, &sphere->center, &transformed_center);
								transformed_radius = world_matrix.scale * sphere->radius;
							}

							if (transformed_center.z + transformed_radius + 1.0f < center->z && movement_direction->k > -0.2f)
							{
								continue;
							}

							if (transformed_center.z - transformed_radius - 1.0f > center->z && movement_direction->k < 0.2f)
							{
								continue;
							}

							vector_from_points3d(center, &transformed_center, &p);
							r = radius + transformed_radius;

							if (p.i * p.i + p.j * p.j + 4.0f * p.k * p.k <= r * r)
							{
								short flags = 0;

								if (object->object.type == _object_type_biped &&
									dot_product3d(&p, movement_direction) > 0.0f &&
									dot_product3d(&object->object.translational_velocity, movement_direction) > 2.0f / TICKS_PER_SECOND)
								{
									SET_FLAG(flags, _disc_optional_bit, true);
								}

								obstacles_add_disc(obstacles, object_index, flags, &transformed_center, transformed_radius);
							}
						}
					}
				}
			}
		}
	}
}

