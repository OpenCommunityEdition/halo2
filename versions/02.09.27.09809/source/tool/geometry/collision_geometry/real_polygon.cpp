/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/geometry/collision_geometry/real_polygon.h"

/* ---------- constants */

#define THIS_FILE ".\\geometry\\collision_geometry\\real_polygon.cpp"

/* ---------- code */

/* tool never calls the functions of real_polygon2d: their code is inferred from that of real_polygon3d */

real real_polygon2d::area() const
{
	return polygon2d_area(count, get_elements());
}

void real_polygon2d::distance(real_plane2d const &plane, real &minimum_distance, real &maximum_distance) const
{
	plane2d_distance_to_polygon(&plane, count, get_elements(), &minimum_distance, &maximum_distance);
}

long real_polygon2d::clip(real_plane2d const &plane, bool clip_above, real epsilon, bool snap_to_plane, real_polygon2d &result) const
{
	if (snap_to_plane && epsilon != 0.0f)
	{
		real minimum_distance;
		real maximum_distance;
		bool above;
		bool below;

		distance(plane, minimum_distance, maximum_distance);
		above = maximum_distance > epsilon;
		below = -epsilon > minimum_distance;

		if ((clip_above && above) || (!clip_above && below) || (!above && !below))
		{
			clip(plane, clip_above, 0.0f, false, result);
		}
		else
		{
			result.clear();
		}
	}
	else
	{
		result.resize(2 * count);
		result.resize(plane2d_clip_polygon(&plane, clip_above, epsilon, count, get_elements(), result.count, result.get_elements()));
	}

	return result.count;
}

long real_polygon2d::clip(real_plane2d const &plane, bool clip_above, real epsilon, bool snap_to_plane)
{
	real_polygon2d result;

	clip(plane, clip_above, epsilon, snap_to_plane, result);
	swap(&result);

	return count;
}

real real_polygon3d::area(real_plane3d const &plane) const
{
	return polygon3d_area(count, get_elements(), &plane.n);
}

/* of the first three points */
void real_polygon3d::normal(real_vector3d &normal) const
{
	real_point3d const *points;
	real_vector3d vector0;
	real_vector3d vector1;

	match_assert(THIS_FILE, 80, this->count>=3);

	points = get_elements();
	vector_from_points3d(&points[0], &points[1], &vector0);
	vector_from_points3d(&points[0], &points[2], &vector1);
	cross_product3d(&vector0, &vector1, &normal);
	normalize3d(&normal);
}

void real_polygon3d::distance(real_plane3d const &plane, real &minimum_distance, real &maximum_distance) const
{
	plane3d_distance_to_polygon(&plane, count, get_elements(), &minimum_distance, &maximum_distance);
}

long real_polygon3d::clip(real_plane3d const &plane, bool clip_above, real epsilon, bool snap_to_plane, real_polygon3d &result) const
{
	if (snap_to_plane && epsilon != 0.0f)
	{
		real minimum_distance;
		real maximum_distance;
		bool above;
		bool below;

		distance(plane, minimum_distance, maximum_distance);
		above = maximum_distance > epsilon;
		below = -epsilon > minimum_distance;

		if ((clip_above && above) || (!clip_above && below) || (!above && !below))
		{
			clip(plane, clip_above, 0.0f, false, result);
		}
		else
		{
			result.clear();
		}
	}
	else
	{
		result.resize(2 * count);
		result.resize(plane3d_clip_polygon(&plane, clip_above, epsilon, count, get_elements(), result.count, result.get_elements()));
	}

	return result.count;
}

long real_polygon3d::clip(real_plane3d const &plane, bool clip_above, real epsilon, bool snap_to_plane)
{
	real_polygon3d result;

	clip(plane, clip_above, epsilon, snap_to_plane, result);
	swap(&result);

	return count;
}
