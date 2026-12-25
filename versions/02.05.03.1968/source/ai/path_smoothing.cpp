/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- prototypes */

void find_tangent_point(real_point2d const *point, real_point2d const *center, real radius, bool clockwise, real_point2d *tangent_point);

/* ---------- private code */

void find_tangent_point( // static, but nothing calls it yet
	real_point2d const *point,
	real_point2d const *center,
	real radius,
	bool clockwise,
	real_point2d *tangent_point)
{
	real_vector2d center_to_point;
	vector_from_points2d(center, point, &center_to_point);

	real center_to_point_magnitude_squared = magnitude_squared2d(&center_to_point);

	real factor;
	if (center_to_point_magnitude_squared > 0.0f)
	{
		factor = radius / center_to_point_magnitude_squared;
	}
	else
	{
		factor = 0.0f;
	}

	real radical = center_to_point_magnitude_squared - radius * radius;
	if (radical > 0.0f)
	{
		radical = square_root(radical);

		real_point2d tangent_points[2];
		set_real_point2d(
			&tangent_points[0],
			(center_to_point.i * radius + center_to_point.j * radical) * factor + center->x,
			(center_to_point.j * radius - center_to_point.i * radical) * factor + center->y);
		set_real_point2d(
			&tangent_points[1],
			(center_to_point.i * radius - center_to_point.j * radical) * factor + center->x,
			(center_to_point.j * radius + center_to_point.i * radical) * factor + center->y);

		real_vector2d tangent_vectors[2];
		vector_from_points2d(point, &tangent_points[0], &tangent_vectors[0]);
		vector_from_points2d(point, &tangent_points[1], &tangent_vectors[1]);

		*tangent_point = tangent_points[(cross_product2d(&tangent_vectors[0], &tangent_vectors[1]) > 0.0f) != clockwise];
	}
	else
	{
		real_vector2d radius_vector;
		vector_from_points2d(center, point, &radius_vector);
		if (normalize2d(&radius_vector) == 0.0f)
		{
			radius_vector = *global_left2d;
		}
		point_from_line2d(center, &radius_vector, radius, tangent_point);
	}
}
