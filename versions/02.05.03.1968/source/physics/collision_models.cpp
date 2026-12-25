/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "models/model_definitions.h"
#include "physics/collision_model_definitions.h"
#include "physics/collision_models.h"

/* ---------- public code */

void collision_model_bsp_iterator_new(
	collision_model_bsp_iterator *iterator,
	s_model_definition const *model,
	collision_model_definition const *collision_model,
	char const *region_permutation_indices);

bool collision_model_bsp_iterator_next(
	collision_model_bsp_iterator *iterator);

bool collision_model_test_sphere(
	collision_model_instance const *instance,
	real_point3d const *center,
	real radius)
{
	collision_model_bsp_iterator iterator;

	collision_model_bsp_iterator_new(&iterator, instance->model, instance->collision_model, instance->region_permutation_indices);

	while (collision_model_bsp_iterator_next(&iterator))
	{
		long node_index = iterator.bsp_reference & 0xFF;
		real_matrix4x3 inverted_matrix;
		real_point3d transformed_center;
		real transformed_radius;

		matrix4x3_inverse(&instance->matrices[node_index], &inverted_matrix);
		matrix4x3_transform_point(&inverted_matrix, center, &transformed_center);

		transformed_radius = inverted_matrix.scale * radius;
	}

	return false;
}
