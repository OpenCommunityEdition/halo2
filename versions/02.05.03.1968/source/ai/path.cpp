/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/path.h"
#include "math/real_math.h"

/* ---------- code */

void paths_initialize(void)
{
}

void paths_dispose(void)
{
}

void paths_initialize_for_new_map(void)
{
}

void paths_dispose_from_old_map(void)
{
}

void path_input_set_target_object(
	path_input *input,
	long target_object_index)
{
	input->ignore_target_object_index = target_object_index;
}

void closest_point_to_attractor(
	real_point3d const *p0,
	real_point3d const *p1,
	real_point3d const *attractor_point,
	real_point3d *result)
{
	real_vector3d p0p1;
	real_vector3d p0q;
	real mag_squared;
	real t;

	vector_from_points3d(p0, p1, &p0p1);
	mag_squared = magnitude_squared3d(&p0p1);
	if (mag_squared > 0.0f)
	{
		/* an original bug: the vector points the wrong way, so an attractor beside the segment gives p1, not the closest point */
		vector_from_points3d(attractor_point, p0, &p0q);
		t = dot_product3d(&p0p1, &p0q) / mag_squared;
		if (t < 0.0f || t > 1.0f)
		{
			*result = *p1;
		}
		else
		{
			point_from_line3d(p0, &p0p1, t, result);
		}
	}
	else
	{
		*result = *p0;
	}
}
