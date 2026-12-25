/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "physics/collision_bsp.h"
#include "physics/collision_features.h"

/* ---------- constants */

enum
{
	NUMBER_OF_VERTICES_PER_QUADRILATERAL = 4
};

/* ---------- public code */

void collision_features_new(collision_feature_list *features)
{
	csmemset(features->count, 0, sizeof(features->count));
}

void collision_features_from_point(
	real_point3d const *point,
	real height,
	real width,
	long object_index,
	unsigned long bsp_reference,
	long surface_index,
	byte flags,
	byte breakable_surface_index,
	short material_index,
	collision_feature_list *features)
{
	if (features->count[_collision_feature_sphere] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
	{
		collision_sphere *sphere = &features->spheres[features->count[_collision_feature_sphere]++];

		sphere->object_index = object_index;
		sphere->bsp_reference = bsp_reference;
		sphere->surface_index = surface_index;
		sphere->flags = flags;
		sphere->breakable_surface_index = breakable_surface_index;
		sphere->material_index = material_index;
		sphere->center = *point;
		sphere->radius = width;
	}

	if (height > 0.0f)
	{
		real z = point->z - height;

		if (features->count[_collision_feature_sphere] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
		{
			collision_sphere *sphere = &features->spheres[features->count[_collision_feature_sphere]++];

			sphere->object_index = object_index;
			sphere->bsp_reference = bsp_reference;
			sphere->surface_index = surface_index;
			sphere->flags = flags;
			sphere->breakable_surface_index = breakable_surface_index;
			sphere->material_index = material_index;
			set_real_point3d(&sphere->center, point->x, point->y, z);
			sphere->radius = width;
		}

		if (features->count[_collision_feature_cylinder] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
		{
			collision_cylinder *cylinder = &features->cylinders[features->count[_collision_feature_cylinder]++];

			cylinder->object_index = object_index;
			cylinder->bsp_reference = bsp_reference;
			cylinder->surface_index = surface_index;
			cylinder->flags = flags;
			cylinder->breakable_surface_index = breakable_surface_index;
			cylinder->material_index = material_index;
			set_real_point3d(&cylinder->base, point->x, point->y, z);
			set_real_vector3d(&cylinder->height, 0.0f, 0.0f, height);
			cylinder->width = width;
		}
	}
}

void collision_features_from_line(
	real_point3d const *point,
	real_vector3d const *vector,
	real height,
	real width,
	long object_index,
	unsigned long bsp_reference,
	long surface_index,
	byte flags,
	byte breakable_surface_index,
	short material_index,
	collision_feature_list *features)
{
	if (features->count[_collision_feature_cylinder] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
	{
		collision_cylinder *cylinder = &features->cylinders[features->count[_collision_feature_cylinder]++];

		cylinder->object_index = object_index;
		cylinder->bsp_reference = bsp_reference;
		cylinder->surface_index = surface_index;
		cylinder->flags = flags;
		cylinder->breakable_surface_index = breakable_surface_index;
		cylinder->material_index = material_index;
		cylinder->base = *point;
		cylinder->height = *vector;
		cylinder->width = width;
	}

	if (height > 0.0f)
	{
		collision_cylinder *cylinder;
		real_vector2d n;

		if (features->count[_collision_feature_cylinder] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
		{
			cylinder = &features->cylinders[features->count[_collision_feature_cylinder]++];

			cylinder->object_index = object_index;
			cylinder->bsp_reference = bsp_reference;
			cylinder->surface_index = surface_index;
			cylinder->flags = flags;
			cylinder->breakable_surface_index = breakable_surface_index;
			cylinder->material_index = material_index;
			set_real_point3d(&cylinder->base, point->x, point->y, point->z - height);
			cylinder->height = *vector;
			cylinder->width = width;
		}

		perpendicular2d((real_vector2d const *)vector, &n);

		if (normalize2d(&n) != 0.0f)
		{
			real d = dot_product2d((real_vector2d const *)point, &n);
			real_point3d points[NUMBER_OF_VERTICES_PER_QUADRILATERAL];

			points[0] = *point;
			add_vectors3d((real_vector3d const *)point, vector, (real_vector3d *)&points[1]);
			points[2] = points[1];
			points[2].z -= height;
			points[3] = points[0];
			points[3].z -= height;

			if (features->count[_collision_feature_prism] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
			{
				collision_prism *prism = &features->prisms[features->count[_collision_feature_prism]++];

				prism->object_index = object_index;
				prism->bsp_reference = bsp_reference;
				prism->surface_index = surface_index;
				prism->flags = flags;
				prism->breakable_surface_index = breakable_surface_index;
				prism->material_index = material_index;
				set_real_vector3d(&prism->plane.n, n.i, n.j, 0.0f);
				prism->plane.d = d;
				prism->height = width;
				prism->projection_axis = projection_from_vector3d(&prism->plane.n);
				prism->projection_sign = projection_sign_from_vector3d(&prism->plane.n, prism->projection_axis);
				prism->point_count = NUMBER_OF_VERTICES_PER_QUADRILATERAL;
				for (short point_index = 0; point_index < prism->point_count; point_index++)
				{
					project_point3d(&points[point_index], prism->projection_axis, prism->projection_sign, &prism->points[point_index]);
				}
			}

			{
				real_point3d swap_point = points[1];
				points[1] = points[3];
				points[3] = swap_point;
			}

			if (features->count[_collision_feature_prism] < MAXIMUM_COLLISION_FEATURES_PER_TEST)
			{
				collision_prism *prism = &features->prisms[features->count[_collision_feature_prism]++];

				prism->object_index = object_index;
				prism->bsp_reference = bsp_reference;
				prism->surface_index = surface_index;
				prism->flags = flags;
				prism->breakable_surface_index = breakable_surface_index;
				prism->material_index = material_index;
				set_real_vector3d(&prism->plane.n, -n.i, -n.j, 0.0f);
				prism->plane.d = -d;
				prism->height = width;
				prism->projection_axis = projection_from_vector3d(&prism->plane.n);
				prism->projection_sign = projection_sign_from_vector3d(&prism->plane.n, prism->projection_axis);
				prism->point_count = NUMBER_OF_VERTICES_PER_QUADRILATERAL;
				for (short point_index = 0; point_index < prism->point_count; point_index++)
				{
					project_point3d(&points[point_index], prism->projection_axis, prism->projection_sign, &prism->points[point_index]);
				}
			}
		}
	}
}

bool collision_sphere_test_point(collision_sphere const *sphere, real_point3d const *point, real *depth, real_plane3d *plane)
{
	real_vector3d center_to_point;
	real distance_squared;

	vector_from_points3d(&sphere->center, point, &center_to_point);
	distance_squared = magnitude_squared3d(&center_to_point);
	if (distance_squared < sphere->radius * sphere->radius)
	{
		real distance = square_root(distance_squared);

		if (distance > 0.0f)
		{
			scale_vector3d(&center_to_point, 1.0f / distance, &plane->n);
		}
		else
		{
			set_real_vector3d(&plane->n, 0.0f, 0.0f, 1.0f);
		}

		plane->d = dot_product3d((real_vector3d const *)&sphere->center, &plane->n) + sphere->radius;
		*depth = sphere->radius - distance;
		return true;
	}

	return false;
}

bool collision_cylinder_test_point(collision_cylinder const *cylinder, real_point3d const *point, real *depth, real_plane3d *plane)
{
	real_vector3d w;
	real wh;

	vector_from_points3d(&cylinder->base, point, &w);
	wh = dot_product3d(&w, &cylinder->height);
	if (wh >= 0.0f)
	{
		real hh = magnitude_squared3d(&cylinder->height);

		if (wh <= hh &&
			magnitude_squared3d(&w) * hh - wh * wh < cylinder->width * cylinder->width * hh)
		{
			real_vector3d scaled_height;
			real distance;

			if (hh > 0.0f)
			{
				scale_vector3d(&cylinder->height, wh / hh, &scaled_height);
				subtract_vectors3d(&w, &scaled_height, &plane->n);
			}
			else
			{
				plane->n = w;
			}

			distance = normalize3d(&plane->n);
			if (distance == 0.0f)
			{
				set_real_vector3d(&plane->n, 0.0f, 0.0f, 1.0f);
			}

			plane->d = dot_product3d((real_vector3d const *)&cylinder->base, &plane->n) + cylinder->width;
			*depth = cylinder->width - distance;
			return true;
		}
	}

	return false;
}

bool collision_prism_test_point(collision_prism const *prism, real_point3d const *point, real *depth, real_plane3d *plane)
{
	real distance = plane3d_distance_to_point(&prism->plane, point);

	if (distance >= 0.0f && distance < prism->height)
	{
		real_point3d point_on_plane;
		real_point2d projected_point;

		point_from_line3d(point, &prism->plane.n, -distance, &point_on_plane);
		project_point3d(&point_on_plane, prism->projection_axis, prism->projection_sign, &projected_point);

		for (long point_index = 0; point_index < prism->point_count; point_index++)
		{
			real_point2d const *p0 = &prism->points[point_index];
			real_point2d const *p1 = &prism->points[point_index + 1 < prism->point_count ? point_index + 1 : 0];
			real_vector2d e0;
			real_vector2d e1;

			vector_from_points2d(&projected_point, p0, &e0);
			vector_from_points2d(&projected_point, p1, &e1);
			if (cross_product2d(&e0, &e1) < 0.0f)
			{
				return false;
			}
		}

		plane->n = prism->plane.n;
		plane->d = prism->plane.d + prism->height;
		*depth = prism->height - distance;
		return true;
	}

	return false;
}

bool collision_sphere_test_vector(collision_sphere const *sphere, real_point3d const *point, real_vector3d const *vector, real *t, real_plane3d *plane)
{
	real_vector3d x;
	real xx_rr;
	bool hit = false;

	vector_from_points3d(point, &sphere->center, &x);
	xx_rr = magnitude_squared3d(&x) - sphere->radius * sphere->radius;
	if (xx_rr <= 0.0f)
	{
		*t = 0.0f;
		hit = true;
	}
	else
	{
		real xv = dot_product3d(&x, vector);

		if (xv > 0.0f)
		{
			real vv = magnitude_squared3d(vector);
			real d = xv * xv - vv * xx_rr;

			if (d >= 0.0f)
			{
				real numerator = xv - square_root(d);

				if (numerator <= vv)
				{
					*t = numerator / vv;
					hit = true;
				}
			}
		}
	}

	if (hit)
	{
		real_vector3d scaled_vector;

		scale_vector3d(vector, *t, &scaled_vector);
		subtract_vectors3d(&scaled_vector, &x, &plane->n);
		if (normalize3d(&plane->n) == 0.0f)
		{
			set_real_vector3d(&plane->n, 0.0f, 0.0f, 1.0f);
		}

		plane->d = dot_product3d((real_vector3d const *)&sphere->center, &plane->n) + sphere->radius;
	}

	return hit;
}
