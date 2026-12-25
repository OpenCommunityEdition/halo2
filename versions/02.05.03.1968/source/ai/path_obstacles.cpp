/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/path.h"
#include "ai/path_obstacles.h"
#include "math/real_math.h"

/* ---------- prototypes */

static bool circle_intersect_ray(real_point2d const *center, real radius, real_point2d const *point, real_vector2d const *direction, real *distance);
static void circle_tangents(real_vector2d const *direction, real distance, real radius, real_vector2d *right_direction, real_vector2d *left_direction, real *tangent_distance);

/* ---------- code */

bool obstacles_test_pill(
	obstacles const *obstacles,
	short ignore_disc_index,
	real_point2d const *point,
	real_vector2d const *direction,
	real radius,
	real distance,
	bool ignore_optional,
	obstacles_test_pill_result *result)
{
	short disc_index;

	result->distance = distance;
	result->disc_index = NONE;
	result->obstacle_index = NONE;

	for (disc_index = 0; disc_index < obstacles->disc_count; disc_index++)
	{
		if (disc_index != ignore_disc_index)
		{
			struct disc const *disc = obstacles_get_disc(obstacles, disc_index);
			real disc_distance;

			if (ignore_optional && TEST_FLAG(disc->flags, _disc_optional_bit))
			{
			}
			else if (circle_intersect_ray(&disc->center, disc->radius + radius, point, direction, &disc_distance))
			{
				if (result->distance > disc_distance)
				{
					result->distance = disc_distance;
					result->disc_index = disc_index;
					result->obstacle_index = disc->obstacle_index;
				}
			}
		}
	}

	return result->disc_index != NONE;
}

static bool circle_intersect_ray(
	real_point2d const *center,
	real radius,
	real_point2d const *point,
	real_vector2d const *direction,
	real *distance)
{
	real_vector2d x;
	real xv;

	vector_from_points2d(point, center, &x);
	xv = dot_product2d(&x, direction);

	if (xv > 0.0f)
	{
		real d;
		real xx_rr = magnitude_squared2d(&x) - radius * radius;

		if (xx_rr <= 0.0f)
		{
			*distance = 0.0f;
			return true;
		}

		d = xv * xv - xx_rr;

		if (d >= 0.0f)
		{
			*distance = xv - square_root(d);
			return true;
		}
	}

	return false;
}

void obstacles_disc_tangents(
	obstacles const *obstacles,
	short disc_index,
	real_point2d const *point,
	real radius,
	real_vector2d *right_direction,
	real_vector2d *left_direction,
	real *tangent_distance)
{
	real_vector2d direction;
	real distance;
	real const radius_epsilon = 1.0f / 256.0f;
	struct disc const *disc = obstacles_get_disc(obstacles, disc_index);

	vector_from_points2d(point, &disc->center, &direction);
	distance = normalize2d(&direction);

	if (distance > 0.0f)
	{
		circle_tangents(&direction, distance, disc->radius + radius + radius_epsilon, right_direction, left_direction, tangent_distance);
	}
	else
	{
		set_real_vector2d(right_direction, 0.0f, -1.0f);
		set_real_vector2d(left_direction, 0.0f, 1.0f);
		*tangent_distance = 0.0f;
	}
}

static void circle_tangents(
	real_vector2d const *direction,
	real distance,
	real radius,
	real_vector2d *right_direction,
	real_vector2d *left_direction,
	real *tangent_distance)
{
	real c;
	real s = 1.0f;

	if (distance > 0.0f)
	{
		s = radius / distance;
		s = MIN(s, 1.0f);
	}

	c = square_root(1.0f - s * s);
	rotate_vector2d(direction, -s, c, right_direction);
	rotate_vector2d(direction, s, c, left_direction);
	*tangent_distance = distance * c;
}
