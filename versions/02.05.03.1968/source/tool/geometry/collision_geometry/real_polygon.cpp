/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/geometry/collision_geometry/real_polygon.h"

/* ---------- code */

real real_polygon2d::area() const
{
	return polygon2d_area(count, (real_point2d const *)elements);
}

void real_polygon2d::distance(real_plane2d const &plane, real &minimum_distance, real &maximum_distance) const
{
	plane2d_distance_to_polygon(&plane, count, (real_point2d const *)elements, &minimum_distance, &maximum_distance);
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

		if ((clip_above && (above || !below)) || (!clip_above && (below || !above)))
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
		result.resize(plane2d_clip_polygon(&plane, clip_above, epsilon, count, (real_point2d const *)elements, result.count, (real_point2d *)result.elements));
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
	return polygon3d_area(count, (real_point3d const *)elements, &plane.n);
}

void real_polygon3d::distance(real_plane3d const &plane, real &minimum_distance, real &maximum_distance) const
{
	plane3d_distance_to_polygon(&plane, count, (real_point3d const *)elements, &minimum_distance, &maximum_distance);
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

		if ((clip_above && (above || !below)) || (!clip_above && (below || !above)))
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
		result.resize(plane3d_clip_polygon(&plane, clip_above, epsilon, count, (real_point3d const *)elements, result.count, (real_point3d *)result.elements));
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
