/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "visibility/visibility.h"
#include "visibility/visibility_test.h"

/* ---------- constants */

/* The planes of a volume that a point is outside of. */
enum
{
	_vertex_out_left_bit = 0,
	_vertex_out_right_bit,
	_vertex_out_bottom_bit,
	_vertex_out_top_bit,
	_vertex_out_near_bit,
	_vertex_out_far_bit,
	NUMBER_OF_VERTEX_OUT_BITS,

	_vertex_out_no_bits = 0,
	_vertex_out_all_bits = MASK(NUMBER_OF_VERTEX_OUT_BITS)
};

/* ---------- prototypes */

static long visibility_volume_build_vertex_flags(visibility_volume const *volume, real_point3d const *point, bool test_against_all_planes);

/* ---------- code */

long visibility_volume_test_point(visibility_volume const *volume, real_point3d const *point)
{
	long vertex_flags = visibility_volume_build_vertex_flags(volume, point, true);
	if (vertex_flags != _vertex_out_no_bits)
	{
		return _visibility_none;
	}

	return _visibility_complete;
}

static long visibility_volume_build_vertex_flags(visibility_volume const *volume, real_point3d const *point, bool test_against_all_planes)
{
	long out_flags;

	out_flags = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_left], point) > 0.0f ? FLAG(_vertex_out_left_bit) : _vertex_out_no_bits;
	out_flags |= plane3d_distance_to_point(&volume->world_planes[_frustum_plane_right], point) > 0.0f ? FLAG(_vertex_out_right_bit) : _vertex_out_no_bits;
	out_flags |= plane3d_distance_to_point(&volume->world_planes[_frustum_plane_top], point) > 0.0f ? FLAG(_vertex_out_top_bit) : _vertex_out_no_bits;
	out_flags |= plane3d_distance_to_point(&volume->world_planes[_frustum_plane_bottom], point) > 0.0f ? FLAG(_vertex_out_bottom_bit) : _vertex_out_no_bits;
	if (test_against_all_planes)
	{
		out_flags |= plane3d_distance_to_point(&volume->world_planes[_frustum_plane_near], point) > 0.0f ? FLAG(_vertex_out_near_bit) : _vertex_out_no_bits;
		out_flags |= plane3d_distance_to_point(&volume->world_planes[_frustum_plane_far], point) > 0.0f ? FLAG(_vertex_out_far_bit) : _vertex_out_no_bits;
	}

	return out_flags;
}

long visibility_volume_test_sphere(visibility_volume const *volume, real_point3d const *point, real radius)
{
	real dist_x0;
	real dist_x1;
	real dist_y0;
	real dist_y1;
	real dist_z0;
	real dist_z1;

	if (volume->world_bounds.x1 < point->x - radius)
	{
		return _visibility_none;
	}
	if (volume->world_bounds.y1 < point->y - radius)
	{
		return _visibility_none;
	}
	if (volume->world_bounds.z1 < point->z - radius)
	{
		return _visibility_none;
	}
	if (point->x + radius < volume->world_bounds.x0)
	{
		return _visibility_none;
	}
	if (point->y + radius < volume->world_bounds.y0)
	{
		return _visibility_none;
	}
	if (point->z + radius < volume->world_bounds.z0)
	{
		return _visibility_none;
	}

	dist_x0 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_left], point);
	if (dist_x0 > radius)
	{
		return _visibility_none;
	}

	dist_x1 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_right], point);
	if (dist_x1 > radius)
	{
		return _visibility_none;
	}

	dist_y0 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_top], point);
	if (dist_y0 > radius)
	{
		return _visibility_none;
	}

	dist_y1 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_bottom], point);
	if (dist_y1 > radius)
	{
		return _visibility_none;
	}

	dist_z0 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_near], point);
	if (dist_z0 > radius)
	{
		return _visibility_none;
	}

	dist_z1 = plane3d_distance_to_point(&volume->world_planes[_frustum_plane_far], point);
	if (dist_z1 > radius)
	{
		return _visibility_none;
	}

	/* an original bug: dist_z0 is missing, so a sphere that sticks out through the near plane counts as completely inside */
	if (dist_x0 < -radius && dist_x1 < -radius && dist_y0 < -radius && dist_y1 < -radius && dist_z1 < -radius)
	{
		return _visibility_complete;
	}

	return _visibility_partial;
}

long visibility_volume_test_triangle(visibility_volume const *volume, real_point3d const *p0, real_point3d const *p1, real_point3d const *p2)
{
	long and_flags = _vertex_out_all_bits;
	long vertex_flags;

	vertex_flags = visibility_volume_build_vertex_flags(volume, p0, false);
	if (vertex_flags == _vertex_out_no_bits)
	{
		return _visibility_partial;
	}
	and_flags &= vertex_flags;

	vertex_flags = visibility_volume_build_vertex_flags(volume, p1, false);
	if (vertex_flags == _vertex_out_no_bits)
	{
		return _visibility_partial;
	}
	and_flags &= vertex_flags;

	vertex_flags = visibility_volume_build_vertex_flags(volume, p2, false);
	if (vertex_flags == _vertex_out_no_bits)
	{
		return _visibility_partial;
	}
	if (and_flags &= vertex_flags)
	{
		return _visibility_none;
	}

	return _visibility_partial;
}
