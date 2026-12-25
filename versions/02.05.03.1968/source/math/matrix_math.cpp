/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- public code */

void matrix4x3_identity(real_matrix4x3 *matrix)
{
	matrix->scale = 1.0f;
	matrix->n[0][0] = 1.0f;
	matrix->n[0][1] = 0.0f;
	matrix->n[0][2] = 0.0f;
	matrix->n[1][0] = 0.0f;
	matrix->n[1][1] = 1.0f;
	matrix->n[1][2] = 0.0f;
	matrix->n[2][0] = 0.0f;
	matrix->n[2][1] = 0.0f;
	matrix->n[2][2] = 1.0f;
	matrix->n[3][0] = 0.0f;
	matrix->n[3][1] = 0.0f;
	matrix->n[3][2] = 0.0f;
}

void matrix4x3_transpose(real_matrix4x3 *matrix)
{
	real swap;

	swap = matrix->n[1][0];
	matrix->n[1][0] = matrix->n[0][1];
	matrix->n[0][1] = swap;
	swap = matrix->n[2][0];
	matrix->n[2][0] = matrix->n[0][2];
	matrix->n[0][2] = swap;
	swap = matrix->n[2][1];
	matrix->n[2][1] = matrix->n[1][2];
	matrix->n[1][2] = swap;
}

void matrix4x3_inverse(real_matrix4x3 const *matrix, real_matrix4x3 *result)
{
	if (matrix->scale != 0.0f)
	{
		real swap;
		real x = -matrix->origin.x;
		real y = -matrix->origin.y;
		real z = -matrix->origin.z;

		if (matrix->scale != 1.0f)
		{
			result->scale = 1.0f / matrix->scale;
			x *= result->scale;
			y *= result->scale;
			z *= result->scale;
		}
		else
		{
			result->scale = 1.0f;
		}

		result->n[0][0] = matrix->n[0][0];
		result->n[1][1] = matrix->n[1][1];
		result->n[2][2] = matrix->n[2][2];
		swap = matrix->n[1][0];
		result->n[1][0] = matrix->n[0][1];
		result->n[0][1] = swap;
		swap = matrix->n[2][0];
		result->n[2][0] = matrix->n[0][2];
		result->n[0][2] = swap;
		swap = matrix->n[2][1];
		result->n[2][1] = matrix->n[1][2];
		result->n[1][2] = swap;

		result->n[3][0] = x * result->n[0][0] + y * result->n[1][0] + z * result->n[2][0];
		result->n[3][1] = x * result->n[0][1] + y * result->n[1][1] + z * result->n[2][1];
		result->n[3][2] = x * result->n[0][2] + y * result->n[1][2] + z * result->n[2][2];
	}
	else
	{
		csmemset(result, 0, sizeof(*result));
	}
}

void matrix4x3_scale(real_matrix4x3 *matrix, real scale)
{
	matrix->scale = scale;
	matrix->n[0][0] = 1.0f;
	matrix->n[0][1] = 0.0f;
	matrix->n[0][2] = 0.0f;
	matrix->n[1][0] = 0.0f;
	matrix->n[1][1] = 1.0f;
	matrix->n[1][2] = 0.0f;
	matrix->n[2][0] = 0.0f;
	matrix->n[2][1] = 0.0f;
	matrix->n[2][2] = 1.0f;
	matrix->n[3][0] = 0.0f;
	matrix->n[3][1] = 0.0f;
	matrix->n[3][2] = 0.0f;
}

void matrix4x3_translation(real_matrix4x3 *matrix, real_point3d const *point)
{
	matrix->scale = 1.0f;
	matrix->n[0][0] = 1.0f;
	matrix->n[0][1] = 0.0f;
	matrix->n[0][2] = 0.0f;
	matrix->n[1][0] = 0.0f;
	matrix->n[1][1] = 1.0f;
	matrix->n[1][2] = 0.0f;
	matrix->n[2][0] = 0.0f;
	matrix->n[2][1] = 0.0f;
	matrix->n[2][2] = 1.0f;
	matrix->position = *point;
}

void matrix4x3_rotation_from_axis_and_angle(real_matrix4x3 *matrix, real_vector3d const *axis, real sine, real cosine)
{
	real_vector3d axis_squared;
	real_vector3d axis_sine;

	axis_squared.i = axis->i * axis->i;
	axis_squared.j = axis->j * axis->j;
	axis_squared.k = axis->k * axis->k;
	axis_sine.i = sine * axis->i;
	axis_sine.j = sine * axis->j;
	axis_sine.k = sine * axis->k;

	matrix->scale = 1.0f;
	matrix->n[0][0] = axis_squared.i + cosine * (1.0f - axis_squared.i);
	matrix->n[1][0] = matrix->n[0][1] = axis->i * axis->j * (1.0f - cosine);
	matrix->n[1][0] -= axis_sine.k;
	matrix->n[0][1] += axis_sine.k;
	matrix->n[1][1] = axis_squared.j + cosine * (1.0f - axis_squared.j);
	matrix->n[2][0] = matrix->n[0][2] = axis->k * axis->i * (1.0f - cosine);
	matrix->n[2][0] += axis_sine.j;
	matrix->n[0][2] -= axis_sine.j;
	matrix->n[2][2] = axis_squared.k + cosine * (1.0f - axis_squared.k);
	matrix->n[2][1] = matrix->n[1][2] = axis->j * axis->k * (1.0f - cosine);
	matrix->n[2][1] -= axis_sine.i;
	matrix->n[1][2] += axis_sine.i;
	matrix->n[3][2] = 0.0f;
	matrix->n[3][1] = 0.0f;
	matrix->n[3][0] = 0.0f;
}

void matrix4x3_rotation_from_vectors(real_matrix4x3 *matrix, real_vector3d const *forward, real_vector3d const *up)
{
	matrix->scale = 1.0f;
	matrix->forward = *forward;
	cross_product3d(up, forward, &matrix->left);
	matrix->up = *up;
	set_real_point3d(&matrix->position, 0.0f, 0.0f, 0.0f);
}

void matrix4x3_rotation_from_angles(real_matrix4x3 *matrix, real yaw, real pitch, real roll)
{
	real a = cosine(roll);
	real b = sine(roll);
	real c = cosine(pitch);
	real d = sine(pitch);
	real e = cosine(yaw);
	real f = sine(yaw);
	real ad = a * d;
	real bd = b * d;

	matrix->scale = 1.0f;
	matrix->n[0][0] = c * e;
	matrix->n[0][1] = -bd * e + a * f;
	matrix->n[0][2] = ad * e + b * f;
	matrix->n[1][0] = -c * f;
	matrix->n[1][1] = bd * f + a * e;
	matrix->n[1][2] = -ad * f + b * e;
	matrix->n[2][0] = -d;
	matrix->n[2][1] = -b * c;
	matrix->n[2][2] = a * c;
	matrix->n[3][0] = 0.0f;
	matrix->n[3][1] = 0.0f;
	matrix->n[3][2] = 0.0f;
}

void matrix4x3_rotation_to_angles(real_matrix4x3 *matrix, real_euler_angles3d *angles)
{
	real C;
	real tr_x;
	real tr_y;

	angles->pitch = -arcsine(matrix->up.i);
	C = cosine(angles->pitch);

	if (C > 0.0001)
	{
		tr_x = matrix->up.k / C;
		tr_y = -matrix->up.j / C;
		angles->roll = arctangent(tr_y, tr_x);

		tr_x = matrix->forward.i / C;
		tr_y = -matrix->left.i / C;
		angles->yaw = arctangent(tr_y, tr_x);
	}
	else
	{
		angles->roll = 0.0f;

		tr_x = matrix->left.j;
		tr_y = matrix->forward.j;
		angles->yaw = arctangent(tr_y, tr_x);
	}
}

void matrix4x3_rotation_from_quaternion(real_matrix4x3 *matrix, real_quaternion const *quaternion);

void matrix4x3_from_point_and_vectors(real_matrix4x3 *matrix, real_point3d const *point, real_vector3d const *forward, real_vector3d const *up)
{
	matrix4x3_rotation_from_vectors(matrix, forward, up);
	matrix->position = *point;
}

void matrix4x3_from_point_and_quaternion(real_matrix4x3 *matrix, real_point3d const *point, real_quaternion const *quaternion)
{
	matrix4x3_rotation_from_quaternion(matrix, quaternion);
	matrix->position = *point;
}

void matrix4x3_to_point_and_vectors(real_matrix4x3 const *matrix, real_point3d *point, real_vector3d *forward, real_vector3d *up)
{
	*forward = matrix->forward;
	*up = matrix->up;
	*point = matrix->origin;
}

real_point3d *matrix4x3_transform_point(real_matrix4x3 const *matrix, real_point3d const *point, real_point3d *result)
{
	real x = point->x;
	real y = point->y;
	real z = point->z;

	if (matrix->scale != 1.0f)
	{
		x *= matrix->scale;
		y *= matrix->scale;
		z *= matrix->scale;
	}

	result->x = x * matrix->n[0][0] + y * matrix->n[1][0] + z * matrix->n[2][0] + matrix->position.x;
	result->y = x * matrix->n[0][1] + y * matrix->n[1][1] + z * matrix->n[2][1] + matrix->position.y;
	result->z = x * matrix->n[0][2] + y * matrix->n[1][2] + z * matrix->n[2][2] + matrix->position.z;

	return result;
}

real_vector3d *matrix4x3_transform_vector(real_matrix4x3 const *matrix, real_vector3d const *vector, real_vector3d *result)
{
	real i = vector->i;
	real j = vector->j;
	real k = vector->k;

	if (matrix->scale != 1.0f)
	{
		i *= matrix->scale;
		j *= matrix->scale;
		k *= matrix->scale;
	}

	result->i = i * matrix->n[0][0] + j * matrix->n[1][0] + k * matrix->n[2][0];
	result->j = i * matrix->n[0][1] + j * matrix->n[1][1] + k * matrix->n[2][1];
	result->k = i * matrix->n[0][2] + j * matrix->n[1][2] + k * matrix->n[2][2];

	return result;
}

real_vector3d *matrix4x3_transform_normal(real_matrix4x3 const *matrix, real_vector3d const *normal, real_vector3d *result)
{
	real i = normal->i;
	real j = normal->j;
	real k = normal->k;

	result->i = i * matrix->n[0][0] + j * matrix->n[1][0] + k * matrix->n[2][0];
	result->j = i * matrix->n[0][1] + j * matrix->n[1][1] + k * matrix->n[2][1];
	result->k = i * matrix->n[0][2] + j * matrix->n[1][2] + k * matrix->n[2][2];

	return result;
}

real_plane3d *matrix4x3_transform_plane(real_matrix4x3 const *matrix, real_plane3d const *plane, real_plane3d *result)
{
	matrix4x3_transform_normal(matrix, &plane->n, &result->n);
	result->d = matrix->scale * plane->d + dot_product3d((real_vector3d const *)&matrix->position, &result->n);

	return result;
}

real_point3d *matrix4x3_inverse_transform_point(real_matrix4x3 const *matrix, real_point3d const *point, real_point3d *result)
{
	if (matrix->scale != 0.0f)
	{
		real x = point->x - matrix->position.x;
		real y = point->y - matrix->position.y;
		real z = point->z - matrix->position.z;

		if (matrix->scale != 1.0f)
		{
			real one_over_scale = 1.0f / matrix->scale;

			x *= one_over_scale;
			y *= one_over_scale;
			z *= one_over_scale;
		}

		result->x = x * matrix->n[0][0] + y * matrix->n[0][1] + z * matrix->n[0][2];
		result->y = x * matrix->n[1][0] + y * matrix->n[1][1] + z * matrix->n[1][2];
		result->z = x * matrix->n[2][0] + y * matrix->n[2][1] + z * matrix->n[2][2];
	}
	else
	{
		result->x = 0.0f;
		result->y = 0.0f;
		result->z = 0.0f;
	}

	return result;
}

real_vector3d *matrix4x3_inverse_transform_vector(real_matrix4x3 const *matrix, real_vector3d const *vector, real_vector3d *result)
{
	real i = vector->i;
	real j = vector->j;
	real k = vector->k;

	if (matrix->scale != 1.0f)
	{
		real one_over_scale = 1.0f / matrix->scale;

		i *= one_over_scale;
		j *= one_over_scale;
		k *= one_over_scale;
	}

	result->i = i * matrix->n[0][0] + j * matrix->n[0][1] + k * matrix->n[0][2];
	result->j = i * matrix->n[1][0] + j * matrix->n[1][1] + k * matrix->n[1][2];
	result->k = i * matrix->n[2][0] + j * matrix->n[2][1] + k * matrix->n[2][2];

	return result;
}

real_vector3d *matrix4x3_inverse_transform_normal(real_matrix4x3 const *matrix, real_vector3d const *normal, real_vector3d *result)
{
	real i = normal->i;
	real j = normal->j;
	real k = normal->k;

	result->i = i * matrix->n[0][0] + j * matrix->n[0][1] + k * matrix->n[0][2];
	result->j = i * matrix->n[1][0] + j * matrix->n[1][1] + k * matrix->n[1][2];
	result->k = i * matrix->n[2][0] + j * matrix->n[2][1] + k * matrix->n[2][2];

	return result;
}

real_plane3d *matrix4x3_inverse_transform_plane(real_matrix4x3 const *matrix, real_plane3d const *plane, real_plane3d *result)
{
	if (matrix->scale != 0.0f)
	{
		result->d = plane->d - dot_product3d((real_vector3d const *)&matrix->position, &plane->n);

		if (matrix->scale != 1.0f)
		{
			result->d /= matrix->scale;
		}
	}
	else
	{
		result->d = 0.0f;
	}

	matrix4x3_inverse_transform_vector(matrix, &plane->n, &result->n);

	return result;
}

void matrix4x3_transform_points(real_matrix4x3 const *matrix, long point_count, real_point3d const *const points, real_point3d *const results)
{
	for (long point_index = 0; point_index < point_count; point_index++)
	{
		matrix4x3_transform_point(matrix, &points[point_index], &results[point_index]);
	}
}

void matrix4x3_inverse_transform_points(real_matrix4x3 const *matrix, long point_count, real_point3d const *const points, real_point3d *const results)
{
	for (long point_index = 0; point_index < point_count; point_index++)
	{
		matrix4x3_inverse_transform_point(matrix, &points[point_index], &results[point_index]);
	}
}

real matrix3x3_determinant(real_matrix3x3 const *matrix)
{
	return matrix->n[0][0] * matrix->n[1][1] * matrix->n[2][2]
		+ matrix->n[0][1] * matrix->n[1][2] * matrix->n[2][0]
		+ matrix->n[0][2] * matrix->n[1][0] * matrix->n[2][1]
		- matrix->n[0][0] * matrix->n[1][2] * matrix->n[2][1]
		- matrix->n[0][1] * matrix->n[1][0] * matrix->n[2][2]
		- matrix->n[0][2] * matrix->n[1][1] * matrix->n[2][0];
}

real_matrix3x3 *matrix3x3_transpose(real_matrix3x3 const *matrix, real_matrix3x3 *result)
{
	if (matrix == result)
	{
		real swap;

		swap = matrix->n[0][1];
		result->n[0][1] = matrix->n[1][0];
		result->n[1][0] = swap;
		swap = matrix->n[0][2];
		result->n[0][2] = matrix->n[2][0];
		result->n[2][0] = swap;
		swap = matrix->n[1][2];
		result->n[1][2] = matrix->n[2][1];
		result->n[2][1] = swap;
	}
	else
	{
		result->n[0][0] = matrix->n[0][0];
		result->n[0][1] = matrix->n[1][0];
		result->n[0][2] = matrix->n[2][0];
		result->n[1][0] = matrix->n[0][1];
		result->n[1][1] = matrix->n[1][1];
		result->n[1][2] = matrix->n[2][1];
		result->n[2][0] = matrix->n[0][2];
		result->n[2][1] = matrix->n[1][2];
		result->n[2][2] = matrix->n[2][2];
	}

	return result;
}

real_matrix3x3 *matrix3x3_from_forward_and_up(real_matrix3x3 *matrix, real_vector3d const *forward, real_vector3d const *up)
{
	matrix->forward = *forward;
	cross_product3d(up, forward, &matrix->left);
	matrix->up = *up;

	return matrix;
}

real_matrix3x3 *matrix3x3_from_axis_and_angle(real_matrix3x3 *matrix, real_vector3d const *axis, real sine, real cosine)
{
	real_vector3d axis_squared;
	real_vector3d axis_sine;

	axis_squared.i = axis->i * axis->i;
	axis_squared.j = axis->j * axis->j;
	axis_squared.k = axis->k * axis->k;
	axis_sine.i = sine * axis->i;
	axis_sine.j = sine * axis->j;
	axis_sine.k = sine * axis->k;

	matrix->n[0][0] = axis_squared.i + cosine * (1.0f - axis_squared.i);
	matrix->n[1][0] = matrix->n[0][1] = axis->i * axis->j * (1.0f - cosine);
	matrix->n[1][0] -= axis_sine.k;
	matrix->n[0][1] += axis_sine.k;
	matrix->n[1][1] = axis_squared.j + cosine * (1.0f - axis_squared.j);
	matrix->n[2][0] = matrix->n[0][2] = axis->k * axis->i * (1.0f - cosine);
	matrix->n[2][0] += axis_sine.j;
	matrix->n[0][2] -= axis_sine.j;
	matrix->n[2][2] = axis_squared.k + cosine * (1.0f - axis_squared.k);
	matrix->n[2][1] = matrix->n[1][2] = axis->j * axis->k * (1.0f - cosine);
	matrix->n[2][1] -= axis_sine.i;
	matrix->n[1][2] += axis_sine.i;

	return matrix;
}

real_matrix3x3 *matrix3x3_multiply(real_matrix3x3 const *a, real_matrix3x3 const *b, real_matrix3x3 *result)
{
	real_matrix3x3 copy;

	if (a == result)
	{
		copy = *a;
		a = &copy;
	}

	if (b == result)
	{
		copy = *b;
		b = &copy;
	}

	result->n[0][0] = a->n[0][0] * b->n[0][0] + a->n[1][0] * b->n[0][1] + a->n[2][0] * b->n[0][2];
	result->n[0][1] = a->n[0][1] * b->n[0][0] + a->n[1][1] * b->n[0][1] + a->n[2][1] * b->n[0][2];
	result->n[0][2] = a->n[0][2] * b->n[0][0] + a->n[1][2] * b->n[0][1] + a->n[2][2] * b->n[0][2];
	result->n[1][0] = a->n[0][0] * b->n[1][0] + a->n[1][0] * b->n[1][1] + a->n[2][0] * b->n[1][2];
	result->n[1][1] = a->n[0][1] * b->n[1][0] + a->n[1][1] * b->n[1][1] + a->n[2][1] * b->n[1][2];
	result->n[1][2] = a->n[0][2] * b->n[1][0] + a->n[1][2] * b->n[1][1] + a->n[2][2] * b->n[1][2];
	result->n[2][0] = a->n[0][0] * b->n[2][0] + a->n[1][0] * b->n[2][1] + a->n[2][0] * b->n[2][2];
	result->n[2][1] = a->n[0][1] * b->n[2][0] + a->n[1][1] * b->n[2][1] + a->n[2][1] * b->n[2][2];
	result->n[2][2] = a->n[0][2] * b->n[2][0] + a->n[1][2] * b->n[2][1] + a->n[2][2] * b->n[2][2];

	return result;
}

real_vector3d *matrix3x3_transform_vector(real_matrix3x3 const *matrix, real_vector3d const *vector, real_vector3d *result)
{
	real_vector3d copy;

	if (vector == result)
	{
		copy = *vector;
		vector = &copy;
	}

	result->i = vector->i * matrix->n[0][0] + vector->j * matrix->n[1][0] + vector->k * matrix->n[2][0];
	result->j = vector->i * matrix->n[0][1] + vector->j * matrix->n[1][1] + vector->k * matrix->n[2][1];
	result->k = vector->i * matrix->n[0][2] + vector->j * matrix->n[1][2] + vector->k * matrix->n[2][2];

	return result;
}

real_vector3d *matrix3x3_inverse_transform_vector(real_matrix3x3 const *matrix, real_vector3d const *vector, real_vector3d *result)
{
	real_vector3d copy;

	if (vector == result)
	{
		copy = *vector;
		vector = &copy;
	}

	result->i = vector->i * matrix->n[0][0] + vector->j * matrix->n[0][1] + vector->k * matrix->n[0][2];
	result->j = vector->i * matrix->n[1][0] + vector->j * matrix->n[1][1] + vector->k * matrix->n[1][2];
	result->k = vector->i * matrix->n[2][0] + vector->j * matrix->n[2][1] + vector->k * matrix->n[2][2];

	return result;
}
