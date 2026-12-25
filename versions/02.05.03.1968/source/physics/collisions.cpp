/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- prototypes */

void clip_position_to_plane(real_point3d *position, real_plane3d const *plane, real_point3d *result);
void clip_velocity_to_plane(real_vector3d const *velocity, real_plane3d const *plane, real_vector3d *result);
void clip_position_to_line(real_point3d const *position, real_point3d const *point, real_vector3d const *vector, real_point3d *result);
void clip_velocity_to_line(real_vector3d const *velocity, real_point3d const *point, real_vector3d const *vector, real_vector3d *result);

/* ---------- code */

void clip_position_to_plane( // static, but nothing calls it yet
	real_point3d *position,
	real_plane3d const *plane,
	real_point3d *result)
{
	point_from_line3d(position, &plane->n, -(plane3d_distance_to_point(plane, position)), result);
}

void clip_velocity_to_plane( // static, but nothing calls it yet
	real_vector3d const *velocity,
	real_plane3d const *plane,
	real_vector3d *result)
{
	point_from_line3d((real_point3d const *)velocity, &plane->n, -(dot_product3d(velocity, &plane->n)), (real_point3d *)result);
}

void clip_position_to_line( // static, but nothing calls it yet
	real_point3d const *position,
	real_point3d const *point,
	real_vector3d const *vector,
	real_point3d *result)
{
	real_vector3d offset;

	vector_from_points3d(point, position, &offset);
	point_from_line3d(point, vector, dot_product3d(&offset, vector) / magnitude_squared3d(vector), result);
}

void clip_velocity_to_line( // static, but nothing calls it yet
	real_vector3d const *velocity,
	real_point3d const *point,
	real_vector3d const *vector,
	real_vector3d *result)
{
	scale_vector3d(vector, dot_product3d(velocity, vector) / magnitude_squared3d(vector), result);
}
