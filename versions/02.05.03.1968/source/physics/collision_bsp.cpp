/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "physics/bsp3d.h"
#include "physics/collision_bsp.h"
#include "physics/collision_bsp_definitions.h"
#include <xmmintrin.h>

/* ---------- types */

struct test_pill_data
{
	collision_bsp const *bsp;
	real_point3d const *point;
	real_vector3d const *vector;
	real radius;
	collision_bsp_test_pill_result *result;
	long stack_depth;
	long plane_stack[MAXIMUM_BSP3D_DEPTH];
	short projection_axis;
	bool projection_sign;
	real_point2d p2d;
	real_vector2d v2d;
};

/* ---------- prototypes */

void add_feature(long *count, long *indices, long index);
bool bsp3d_test_pill_recursive(test_pill_data *data, long child_index); // static, not matched yet
bool sphere_test_vector(real_point3d const *center, real radius, real_point3d const *point, real_vector3d const *vector, real *t_reference);

/* ---------- code */

void add_feature( // static, but nothing calls it yet
	long *count,
	long *indices,
	long index)
{
	short index_index;

	for (index_index = 0; index_index < *count; index_index++)
	{
		if (indices[index_index] == index)
		{
			return;
		}
	}

	if (*count < MAXIMUM_COLLISION_FEATURES_PER_TEST)
	{
		indices[*count] = index;
		(*count)++;
	}
}

bool collision_bsp_test_pill(
	collision_bsp const *bsp,
	real_point3d const *point,
	real_vector3d const *vector,
	real radius,
	real maximum_t,
	collision_bsp_test_pill_result *result)
{
	test_pill_data data;

	data.bsp = bsp;
	data.point = point;
	data.vector = vector;
	data.radius = radius;
	data.result = result;
	data.stack_depth = 0;

	result->t = FLOOR(maximum_t, 0.0f);
	result->leaf_count = 0;

	return bsp3d_test_pill_recursive(&data, 0);
}

bool sphere_test_vector( // static, but nothing calls it yet
	real_point3d const *center,
	real radius,
	real_point3d const *point,
	real_vector3d const *vector,
	real *t_reference)
{
	real_vector3d x;
	real xx_rr;
	real xv;

	vector_from_points3d(point, center, &x);

	xx_rr = magnitude_squared3d(&x) - radius * radius;

	if (xx_rr <= 0.0f)
	{
		*t_reference = 0.0f;
		return true;
	}

	xv = dot_product3d(&x, vector);

	if (xv > 0.0f)
	{
		real vv = magnitude_squared3d(vector);
		real d = xv * xv - vv * xx_rr;

		if (d >= 0.0f)
		{
			real t = (xv - square_root(d)) / vv;

			if (t <= 1.0f)
			{
				*t_reference = t;
				return true;
			}
		}
	}

	return false;
}
