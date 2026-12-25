/* ---------- headers */

#include "cseries/cseries.h"
#include "math/convex_hulls.h"

/* ---------- globals */

real global_convex_hull3d_epsilon = 0.001f;

/* ---------- code */

bool convex_hull2d_test_circle(short count, real_point2d const *points, real_point2d const *p, real radius)
{
	bool inside = true;
	real radius_squared = radius * radius;

	for (short point_index = 0; point_index < count; point_index++)
	{
		real_point2d const *p0 = &points[point_index];
		real_point2d const *p1 = &points[(point_index + 1 < count) ? point_index + 1 : 0];
		real_vector2d p0p;
		real_vector2d p0p1;

		vector_from_points2d(p0, p1, &p0p1);
		vector_from_points2d(p0, p, &p0p);

		real magnitude_squared = magnitude_squared2d(&p0p1);

		if (magnitude_squared != 0.0f)
		{
			real cross = cross_product2d(&p0p, &p0p1);

			if (cross > 0.0f && cross * cross > radius_squared * magnitude_squared)
			{
				inside = false;
				break;
			}
		}
	}

	return inside;
}

bool convex_hull2d_test_point(short count, real_point2d const *points, real_point2d const *point, real epsilon)
{
	bool inside = true;

	for (short point_index = 0; point_index < count; point_index++)
	{
		real_point2d const *point0 = &points[point_index];
		real_point2d const *point1 = &points[(point_index + 1 < count) ? point_index + 1 : 0];
		real_vector2d test_vector;
		real_vector2d edge_vector;

		vector_from_points2d(point0, point1, &edge_vector);
		vector_from_points2d(point0, point, &test_vector);

		if (cross_product2d(&edge_vector, &test_vector) < -epsilon)
		{
			inside = false;
			break;
		}
	}

	return inside;
}

bool convex_hull2d_test_point_indexed(short count, short const *indices, real_point2d const *points, real_point2d const *point, real epsilon)
{
	bool inside = true;

	for (short point_index = 0; point_index < count; point_index++)
	{
		real_point2d const *point0 = &points[indices[point_index]];
		real_point2d const *point1 = &points[indices[(point_index + 1 < count) ? point_index + 1 : 0]];
		real_vector2d test_vector;
		real_vector2d edge_vector;

		vector_from_points2d(point0, point1, &edge_vector);
		vector_from_points2d(point0, point, &test_vector);

		if (cross_product2d(&edge_vector, &test_vector) < -epsilon)
		{
			inside = false;
			break;
		}
	}

	return inside;
}

bool convex_polygon2d_verify(short count, real_point2d const *points)
{
	for (short vertex_index = 0; vertex_index < count; vertex_index++)
	{
		if (!valid_real_point2d(&points[vertex_index]))
		{
			return false;
		}
	}

	return true;
}

bool convex_polygon3d_verify(short count, real_point3d const *points)
{
	real_vector3d v1v0;
	real_vector3d v1v2;
	real_vector3d cross;

	vector_from_points3d(&points[1], &points[0], &v1v0);
	vector_from_points3d(&points[1], &points[2], &v1v2);
	cross_product3d(&v1v0, &v1v2, &cross);

	for (short vertex_index = 0; vertex_index < count; vertex_index++)
	{
		real_point3d const *v0 = vertex_index == 0 ? &points[count - 1] : &points[vertex_index - 1];
		real_point3d const *v1 = &points[vertex_index];
		real_point3d const *v2 = vertex_index == count - 1 ? &points[0] : &points[vertex_index + 1];

		if (!valid_real_point3d(v1))
		{
			return false;
		}

		real_vector3d v1v0;
		real_vector3d v1v2;
		real_vector3d my_cross;

		vector_from_points3d(v1, v0, &v1v0);
		vector_from_points3d(v1, v2, &v1v2);
		cross_product3d(&v1v0, &v1v2, &my_cross);

		if (dot_product3d(&my_cross, &cross) < -0.000001f)
		{
			return false;
		}
	}

	return true;
}

bool convex_hull3d_verify(short point_count, real_point3d const *points, short vertex_count, vertex3d const *vertices, short edge_count, edge3d const *edges, short surface_count, surface3d const *surfaces)
{
	return true;
}

bool convex_hull3d_test_point(short point_count, real_point3d const *points, short vertex_count, vertex3d const *vertices, short edge_count, edge3d const *edges, short surface_count, surface3d const *surfaces, real_point3d const *point)
{
	bool inside = true;

	for (short surface_index = 0; surface_index < surface_count; surface_index++)
	{
		surface3d const *surface = &surfaces[surface_index];

		if (surface->extant && plane3d_distance_to_point(&surface->plane, point) > global_convex_hull3d_epsilon)
		{
			inside = false;
			break;
		}
	}

	return inside;
}
