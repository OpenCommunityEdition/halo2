/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include <xmmintrin.h>

/* ---------- public code */

real signed_angle_between_vectors2d(real_vector2d const *a, real_vector2d const *b)
{
	real dot_product = dot_product2d(a, b);
	real result = arccosine(PIN(dot_product, -1.0f, 1.0f));

	if (cross_product2d(a, b) < 0.0f)
	{
		result = -result;
	}

	return result;
}

real angle_between_vectors3d(real_vector3d const *a, real_vector3d const *b);

real angle_between_normals3d(real_vector3d const *a, real_vector3d const *b)
{
	real result;

	if (*(long const *)&a->i == *(long const *)&b->i
		&& *(long const *)&a->j == *(long const *)&b->j
		&& *(long const *)&a->k == *(long const *)&b->k)
	{
		result = 0.0f;
	}
	else
	{
		result = arccosine(PIN(dot_product3d(a, b), -1.0f, 1.0f));
	}

	return result;
}

real_vector2d *perpendicular2d(real_vector2d const *a, real_vector2d *result)
{
	result->i = -a->j;
	result->j = a->i;
	return result;
}

real_vector3d *perpendicular3d(real_vector3d const *a, real_vector3d *result)
{
	real i = fabs(a->i);
	real j = fabs(a->j);
	real k = fabs(a->k);

	if (i <= j && i <= k)
	{
		result->i = 0.0f;
		result->j = a->k;
		result->k = -a->j;
	}
	else if (j <= k)
	{
		result->i = -a->k;
		result->j = 0.0f;
		result->k = a->i;
	}
	else
	{
		result->i = a->j;
		result->j = -a->i;
		result->k = 0.0f;
	}

	return result;
}

real_vector4d *perpendicular4d(real_vector4d const *a, real_vector4d *result)
{
	result->i = a->k;
	result->j = a->l;
	result->k = -a->i;
	result->l = -a->j;
	return result;
}

void yaw_vectors(real_vector3d *forward, real_vector3d const *up, real sine, real cosine)
{
	real_vector3d cross;

	cross_product3d(up, forward, &cross);

	forward->i = cosine * forward->i + sine * cross.i;
	forward->j = cosine * forward->j + sine * cross.j;
	forward->k = cosine * forward->k + sine * cross.k;
}

void pitch_vectors(real_vector3d *forward, real_vector3d *up, real sine, real cosine)
{
	real_vector3d backward;

	negate_vector3d(forward, &backward);

	forward->i = cosine * forward->i + sine * up->i;
	forward->j = cosine * forward->j + sine * up->j;
	forward->k = cosine * forward->k + sine * up->k;

	up->i = cosine * up->i + sine * backward.i;
	up->j = cosine * up->j + sine * backward.j;
	up->k = cosine * up->k + sine * backward.k;
}

real_vector3d *rotate_vector_about_axis(real_vector3d *v, real_vector3d const *n, real sine, real cosine)
{
	real one_minus_cosine_times_v_dot_n = (1.0f - cosine) * (v->i * n->i + v->j * n->j + v->k * n->k);

	real v_cross_n_i = v->j * n->k - v->k * n->j;
	real v_cross_n_j = v->k * n->i - v->i * n->k;
	real v_cross_n_k = v->i * n->j - v->j * n->i;

	v->i = cosine * v->i + one_minus_cosine_times_v_dot_n * n->i - sine * v_cross_n_i;
	v->j = cosine * v->j + one_minus_cosine_times_v_dot_n * n->j - sine * v_cross_n_j;
	v->k = cosine * v->k + one_minus_cosine_times_v_dot_n * n->k - sine * v_cross_n_k;

	return v;
}

void approximate_normals_interpolate(real_vector3d const *a, real_vector3d const *b, real t, real_vector3d *result)
{
	real one_minus_t = 1.0f - t;
	result->i = one_minus_t * a->i + t * b->i;
	result->j = one_minus_t * a->j + t * b->j;
	result->k = one_minus_t * a->k + t * b->k;
	approximate_normalize3d(result);
}

void fast_normals_interpolate(real_vector3d const *a, real_vector3d const *b, real t, real_vector3d *result)
{
	real one_minus_t = 1.0f - t;
	result->i = one_minus_t * a->i + t * b->i;
	result->j = one_minus_t * a->j + t * b->j;
	result->k = one_minus_t * a->k + t * b->k;
	fast_normalize3d(result);
}

void normals_interpolate(real_vector3d const *a, real_vector3d const *b, real t, real_vector3d *result)
{
	real_vector3d c;
	real angle = angle_between_vectors3d(a, b);
	if (t <= 0.5f)
	{
		angle = angle * t;
		cross_product3d(a, b, &c);
		*result = *a;
	}
	else
	{
		angle = angle * (1.0f - t);
		cross_product3d(b, a, &c);
		*result = *b;
	}

	if (normalize3d(&c) != 0.0f)
	{
		rotate_vector_about_axis(result, &c, sine(angle), cosine(angle));
	}
}

void vectors_interpolate(real_vector3d const *a, real_vector3d const *b, real t, real_vector3d *result)
{
	real one_minus_t = 1.0f - t;
	result->i = one_minus_t * a->i + t * b->i;
	result->j = one_minus_t * a->j + t * b->j;
	result->k = one_minus_t * a->k + t * b->k;
}

void points_interpolate(real_point3d const *a, real_point3d const *b, real t, real_point3d *result)
{
	real one_minus_t = 1.0f - t;
	result->x = one_minus_t * a->x + t * b->x;
	result->y = one_minus_t * a->y + t * b->y;
	result->z = one_minus_t * a->z + t * b->z;
}

void scalars_interpolate(real a, real b, real t, real *result)
{
	*result = (1.0f - t) * a + t * b;
}

void scalars_interpolate_and_clamp_0_to_1(real a, real b, real t, real *result)
{
	*result = PIN((1.0f - t) * a + t * b, 0.0f, 1.0f);
}

real_vector3d *reflect_vector3d(real_vector3d const *incident, real_vector3d const *normal, real_vector3d *reflection)
{
	real incident_dot_normal = dot_product3d(incident, normal);
	real twice_incident_dot_normal = incident_dot_normal + incident_dot_normal;

	reflection->i = incident->i - twice_incident_dot_normal * normal->i;
	reflection->j = incident->j - twice_incident_dot_normal * normal->j;
	reflection->k = incident->k - twice_incident_dot_normal * normal->k;

	return reflection;
}

real_vector3d *refract_vector3d(real_vector3d const *incident, real_vector3d const *normal, real coefficient_of_refraction, real_vector3d *refraction)
{
	real refraction_scale;

	real incident_magnitude = magnitude3d(incident);
	real one_over_incident_magnitude = 1.0f / incident_magnitude;

	real sine_incident = cross_product_magnitude3d(incident, normal) * one_over_incident_magnitude;
	real cosine_incident = dot_product3d(incident, normal) * one_over_incident_magnitude;
	real sine_refraction = coefficient_of_refraction * sine_incident;
	real cosine_refraction = square_root(1.0f - sine_refraction * sine_refraction);

	real delta = (sine_incident * cosine_refraction + cosine_incident * sine_refraction) / sine_refraction;

	refraction->i = delta * normal->i + incident->i;
	refraction->j = delta * normal->j + incident->j;
	refraction->k = delta * normal->k + incident->k;

	refraction_scale = incident_magnitude / magnitude3d(refraction);

	refraction->i *= refraction_scale;
	refraction->j *= refraction_scale;
	refraction->k *= refraction_scale;

	return refraction;
}

void component_vectors_from_normal3d(real_vector3d const *vector, real_vector3d const *normal, real_vector3d *parallel, real_vector3d *perpendicular)
{
	real_vector3d storage;
	real vn = vector->i * normal->i + vector->j * normal->j + vector->k * normal->k;

	if (parallel == NULL)
	{
		parallel = &storage;
	}

	parallel->i = vn * normal->i;
	parallel->j = vn * normal->j;
	parallel->k = vn * normal->k;

	if (perpendicular != NULL)
	{
		perpendicular->i = vector->i - parallel->i;
		perpendicular->j = vector->j - parallel->j;
		perpendicular->k = vector->k - parallel->k;
	}
}

void component_vectors_from_direction3d(real_vector3d const *vector, real_vector3d const *direction, real_vector3d *parallel, real_vector3d *perpendicular)
{
	real dd = direction->i * direction->i + direction->j * direction->j + direction->k * direction->k;

	if (dd != 0.0f)
	{
		real vd_dd = (vector->i * direction->i + vector->j * direction->j + vector->k * direction->k) / dd;

		parallel->i = vd_dd * direction->i;
		parallel->j = vd_dd * direction->j;
		parallel->k = vd_dd * direction->k;
		perpendicular->i = vector->i - parallel->i;
		perpendicular->j = vector->j - parallel->j;
		perpendicular->k = vector->k - parallel->k;
	}
	else
	{
		parallel->i = 0.0f;
		parallel->j = 0.0f;
		parallel->k = 0.0f;
		*perpendicular = *vector;
	}
}

void quaternion_inverse(real_quaternion *q)
{
	q->w = q->w * -1.0f;
}

void quaternion_normalize(real_quaternion *q)
{
	real magnitude_squared = q->v.i * q->v.i + q->v.j * q->v.j + q->v.k * q->v.k + q->w * q->w;

	if (magnitude_squared > 0.0f)
	{
		real one_over_magnitude = reciprocal_square_root(magnitude_squared);

		q->v.i *= one_over_magnitude;
		q->v.j *= one_over_magnitude;
		q->v.k *= one_over_magnitude;
		q->w *= one_over_magnitude;
	}
	else
	{
		q->v.i = 0.0f;
		q->v.j = 0.0f;
		q->v.k = 0.0f;
		q->w = 1.0f;
	}
}

void approximate_quaternion_normalize(real_quaternion *q)
{
	real magnitude_squared = q->v.i * q->v.i + q->v.j * q->v.j + q->v.k * q->v.k + q->w * q->w;

	if (magnitude_squared > 0.0f)
	{
		real one_over_magnitude = approximate_reciprocal_square_root(magnitude_squared);

		q->v.i *= one_over_magnitude;
		q->v.j *= one_over_magnitude;
		q->v.k *= one_over_magnitude;
		q->w *= one_over_magnitude;
	}
	else
	{
		q->v.i = 0.0f;
		q->v.j = 0.0f;
		q->v.k = 0.0f;
		q->w = 1.0f;
	}
}

void quaternion_from_angle_and_vector(real_quaternion *q, real a, real_vector3d const *v)
{
	real half_angle = 0.5f * a;
	real sine_half_angle = sine(half_angle);

	q->w = cosine(half_angle);
	q->v.i = sine_half_angle * v->i;
	q->v.j = sine_half_angle * v->j;
	q->v.k = sine_half_angle * v->k;
}

void quaternions_multiply(real_quaternion const *q0, real_quaternion const *q1, real_quaternion *result)
{
	real_quaternion temporary;
	if (q0 == result)
	{
		temporary = *q0;
		q0 = &temporary;
	}
	if (q1 == result)
	{
		temporary = *q1;
		q1 = &temporary;
	}

	result->v.i = q0->w * q1->v.i + q0->v.i * q1->w + q0->v.j * q1->v.k - q0->v.k * q1->v.j;
	result->v.j = q0->w * q1->v.j + q0->v.j * q1->w + q0->v.k * q1->v.i - q0->v.i * q1->v.k;
	result->v.k = q0->w * q1->v.k + q0->v.k * q1->w + q0->v.i * q1->v.j - q0->v.j * q1->v.i;
	result->w = q0->w * q1->w - q0->v.i * q1->v.i - q0->v.j * q1->v.j - q0->v.k * q1->v.k;
}

void quaternions_interpolate(real_quaternion const *q0, real_quaternion const *q1, real t, real_quaternion *result);

void quaternions_interpolate_and_normalize(real_quaternion const *q0, real_quaternion const *q1, real t, real_quaternion *result)
{
	quaternions_interpolate(q0, q1, t, result);
	quaternion_normalize(result);
}

void approximate_quaternions_interpolate_and_normalize(real_quaternion const *q0, real_quaternion const *q1, real t, real_quaternion *result)
{
	quaternions_interpolate(q0, q1, t, result);
	approximate_quaternion_normalize(result);
}

void quaternions_slerp_interpolate(real_quaternion const *q0, real_quaternion const *q1, real t, real_quaternion *result);

void quaternions_slerp_interpolate_and_normalize(real_quaternion const *q0, real_quaternion const *q1, real t, real_quaternion *result)
{
	quaternions_slerp_interpolate(q0, q1, t, result);
	quaternion_normalize(result);
}

void quaternion_transform_point(real_quaternion const *q, real_point3d const *p, real_point3d *result)
{
	real w_squared = q->w * q->w;
	real two_w_squared_minus_one = w_squared + w_squared - 1.0f;
	real v_dot_p = q->v.i * p->x + q->v.j * p->y + q->v.k * p->z;
	real two_v_dot_p = v_dot_p + v_dot_p;
	real two_w = q->w + q->w;
	real v_cross_r_i = q->v.j * p->z - q->v.k * p->y;
	real v_cross_r_j = q->v.k * p->x - q->v.i * p->z;
	real v_cross_r_k = q->v.i * p->y - q->v.j * p->x;

	result->x = two_w_squared_minus_one * p->x + two_v_dot_p * q->v.i + two_w * v_cross_r_i;
	result->y = two_w_squared_minus_one * p->y + two_v_dot_p * q->v.j + two_w * v_cross_r_j;
	result->z = two_w_squared_minus_one * p->z + two_v_dot_p * q->v.k + two_w * v_cross_r_k;
}

real_euler_angles2d *euler_angles2d_from_vector3d(real_euler_angles2d *angles, real_vector3d const *vector)
{
	angles->yaw = arctangent(vector->j, vector->i);
	angles->pitch = arctangent(vector->k, square_root(vector->i * vector->i + vector->j * vector->j));
	return angles;
}

real_vector3d *vector3d_from_euler_angles2d(real_vector3d *vector, real_euler_angles2d const *angles)
{
	real cosine_pitch = cosine(angles->pitch);
	vector->i = cosine(angles->yaw) * cosine_pitch;
	vector->j = sine(angles->yaw) * cosine_pitch;
	vector->k = sine(angles->pitch);
	return vector;
}

real_vector3d *vector3d_from_angle(real_vector3d *vector, real angle)
{
	set_real_vector3d(vector, cosine(angle), sine(angle), 0.0f);

	return vector;
}

bool point_in_pill2d(real_point2d const *point, real_point2d const *base, real_vector2d const *height, real width)
{
	real_vector2d v;
	real t;

	vector_from_points2d(base, point, &v);
	t = dot_product2d(&v, height) / magnitude_squared2d(height);
	point_from_line2d((real_point2d const *)&v, height, -PIN(t, 0.0f, 1.0f), (real_point2d *)&v);

	return magnitude_squared2d(&v) <= width * width;
}

bool sphere_test_vector3d(real_point3d const *center, real radius, real_point3d const *point, real_vector3d const *vector, real *t, real_vector3d *normal)
{
	real_vector3d x;
	vector_from_points3d(center, point, &x);

	real xv = dot_product3d(&x, vector);
	if (xv < 0.0f)
	{
		real xx = magnitude_squared3d(&x);
		real xx_rr = xx - radius * radius;

		if (xx_rr <= 0.0f)
		{
			*t = 0.0f;
			scale_vector3d(&x, reciprocal_square_root(xx), normal);
			return true;
		}
		else
		{
			real vv = magnitude_squared3d(vector);
			real d = xv * xv - vv * xx_rr;

			if (d >= 0.0f)
			{
				real n = -(square_root(d) + xv);

				if (n <= vv)
				{
					*t = n / vv;
					fast_normalize3d((real_vector3d *)point_from_line3d((real_point3d const *)&x, vector, *t, (real_point3d *)normal));
					return true;
				}
			}
		}
	}

	return false;
}

bool pill_test_vector3d(real_point3d const *base, real height, real width, real_point3d const *point, real_vector3d const *vector, real *t_reference, real_vector3d *normal)
{
	real t;
	real xv;
	bool hit = false;
	real xx_rr;
	real_vector2d x;

	vector_from_points2d((real_point2d const *)base, (real_point2d const *)point, &x);
	xv = dot_product2d(&x, (real_vector2d const *)vector);
	xx_rr = magnitude_squared2d(&x) - width * width;

	if (xx_rr <= 0.0f)
	{
		t = 0.0f;
		hit = true;
	}
	else
	{
		real vv = magnitude_squared2d((real_vector2d const *)vector);
		real d = xv * xv - vv * xx_rr;
		if (d >= 0.0f)
		{
			real n = -(square_root(d) + xv);
			if (n <= vv)
			{
				t = n / vv;
				hit = true;
			}
		}
	}

	if (hit)
	{
		/* An original bug: this should be divided by the height only once. */
		real u = ((point->z - base->z) + vector->k * t) / (height * height);
		if (u < 0.0f)
		{
			hit = sphere_test_vector3d(base, width, point, vector, t_reference, normal);
		}
		else if (u > 1.0f)
		{
			real_point3d p;
			set_real_point3d(&p, base->x, base->y, base->z + height);
			hit = sphere_test_vector3d(&p, width, point, vector, t_reference, normal);
		}
		else if (xv < 0.0f)
		{
			*t_reference = t;
			normal->i = vector->i * t + x.i;
			normal->j = vector->j * t + x.j;
			fast_normalize2d((real_vector2d *)normal);
			normal->k = 0.0f;
		}
		else
		{
			hit = false;
		}

		if (hit && dot_product3d(vector, normal) > 0.0f)
		{
			hit = false;
		}
	}

	return hit;
}

bool fast_vector_intersects_sphere(real_point3d const *point, real_vector3d const *vector, real_point3d const *center, real radius)
{
	real_point3d p;
	p.x = point->x - center->x;
	p.y = point->y - center->y;
	p.z = point->z - center->z;

	real c = p.x * p.x + p.y * p.y + p.z * p.z - radius * radius;
	if (c < 0.0f)
	{
		return true;
	}
	else
	{
		real_vector3d v = *vector;
		real b_over_2 = p.x * v.i + p.y * v.j + p.z * v.k;
		if (b_over_2 >= 0.0f)
		{
			return false;
		}
		else
		{
			real a = v.i * v.i + v.j * v.j + v.k * v.k;
			real disc_over_4 = b_over_2 * b_over_2 - a * c;
			if (disc_over_4 <= 0.0f)
			{
				return false;
			}
			else
			{
				real neg_a_minus_b_over_2 = -a - b_over_2;
				if (neg_a_minus_b_over_2 < 0.0f)
				{
					return true;
				}

				return disc_over_4 > neg_a_minus_b_over_2 * neg_a_minus_b_over_2;
			}
		}
	}
}

bool point_in_rectangle2d(real_point2d const *point, real_rectangle2d const *bounds)
{
	return point->n[0] >= bounds->n[0] && point->n[0] <= bounds->n[1]
		&& point->n[1] >= bounds->n[2] && point->n[1] <= bounds->n[3];
}

bool point_in_rectangle3d(real_point3d const *point, real_rectangle3d const *bounds)
{
	return point->n[0] >= bounds->n[0] && point->n[0] <= bounds->n[1]
		&& point->n[1] >= bounds->n[2] && point->n[1] <= bounds->n[3]
		&& point->n[2] >= bounds->n[4] && point->n[2] <= bounds->n[5];
}

bool point_in_triangle2d(real_point2d const *point, real_point2d const *p0, real_point2d const *p1, real_point2d const *p2, real *s, real *t)
{
	real_vector2d u;
	real_vector2d p;

	vector_from_points2d(p0, p1, &u);
	vector_from_points2d(p0, point, &p);

	{
		real up = cross_product2d(&u, &p);

		if (up >= 0.0f)
		{
			real_vector2d v;
			vector_from_points2d(p0, p2, &v);

			real pv = cross_product2d(&p, &v);
			if (pv >= 0.0f)
			{
				real uv = cross_product2d(&u, &v);
				if (up + pv <= uv && uv != 0.0f)
				{
					real oouv = 1.0f / uv;
					*s = pv * oouv;
					*t = up * oouv;
					return true;
				}
			}
		}
	}

	return false;
}

bool vector_intersects_pill2d(real_point2d const *point, real_vector2d const *vector, real_point2d const *base, real_vector2d const *height, real width);
bool vector_intersects_pill3d(real_point3d const *point, real_vector3d const *vector, real_point3d const *base, real_vector3d const *height, real width);

bool circle_intersects_rectangle2d(real_point2d const *center, real radius, real_rectangle2d const *bounds)
{
	real_vector2d v;

	v.i = center->x <= bounds->x1 ? (center->x < bounds->x0 ? bounds->x0 - center->x : 0.0f) : center->x - bounds->x1;
	v.j = center->y <= bounds->y1 ? (center->y < bounds->y0 ? bounds->y0 - center->y : 0.0f) : center->y - bounds->y1;

	return magnitude_squared2d(&v) <= radius * radius;
}

bool sphere_intersects_rectangle3d(real_point3d const *center, real radius, real_rectangle3d const *bounds)
{
	real_vector3d v;

	v.i = center->x <= bounds->x1 ? (center->x < bounds->x0 ? bounds->x0 - center->x : 0.0f) : center->x - bounds->x1;
	v.j = center->y <= bounds->y1 ? (center->y < bounds->y0 ? bounds->y0 - center->y : 0.0f) : center->y - bounds->y1;
	v.k = center->z <= bounds->z1 ? (center->z < bounds->z0 ? bounds->z0 - center->z : 0.0f) : center->z - bounds->z1;

	return magnitude_squared3d(&v) < radius * radius;
}

bool circle_intersects_triangle2d(real_point2d const *center, real radius, real_point2d const *p0, real_point2d const *p1, real_point2d const *p2)
{
	real_vector2d v;
	real_vector2d e;
	bool in = true;

	vector_from_points2d(p0, center, &v);
	vector_from_points2d(p0, p1, &e);

	if (cross_product2d(&v, &e) > 0.0f)
	{
		if (point_in_pill2d(center, p0, &e, radius))
		{
			return true;
		}

		in = false;
	}

	vector_from_points2d(p1, center, &v);
	vector_from_points2d(p1, p2, &e);

	/* An original bug: the other two edges are tested the other way round. */
	if (cross_product2d(&v, &e) < 0.0f)
	{
		if (point_in_pill2d(center, p1, &e, radius))
		{
			return true;
		}

		in = false;
	}

	vector_from_points2d(p2, center, &v);
	vector_from_points2d(p2, p0, &e);

	if (cross_product2d(&v, &e) > 0.0f)
	{
		if (point_in_pill2d(center, p2, &e, radius))
		{
			return true;
		}

		in = false;
	}

	return in;
}

bool sphere_intersects_triangle3d(real_point3d const *center, real radius, real_point3d const *p0, real_point3d const *p1, real_point3d const *p2)
{
	real_vector3d v;
	real_vector3d e0;
	real_vector3d e1;
	real_vector3d e2;
	real_vector3d n;
	real vn;
	bool in = true;

	vector_from_points3d(p0, center, &v);
	vector_from_points3d(p0, p1, &e0);
	vector_from_points3d(p1, p2, &e1);
	cross_product3d(&e0, &e1, &n);
	vn = dot_product3d(&v, &n);

	if (vn * vn > radius * radius * magnitude_squared3d(&n))
	{
		return false;
	}

	if (triple_product3d(&v, &e0, &n) > 0.0f)
	{
		if (fast_vector_intersects_sphere(p0, &e0, center, radius))
		{
			return true;
		}

		in = false;
	}

	vector_from_points3d(p1, center, &v);

	if (triple_product3d(&v, &e1, &n) > 0.0f)
	{
		if (fast_vector_intersects_sphere(p1, &e1, center, radius))
		{
			return true;
		}

		in = false;
	}

	vector_from_points3d(p2, center, &v);
	vector_from_points3d(p2, p0, &e2);

	/* An original bug: the other two edges are tested the other way round. */
	if (triple_product3d(&v, &e2, &n) < 0.0f)
	{
		if (fast_vector_intersects_sphere(p2, &e2, center, radius))
		{
			return true;
		}

		in = false;
	}

	return in;
}

bool pill_intersects_rectangle2d(real_point2d const *base, real_vector2d const *height, real width, real_rectangle2d const *bounds)
{
	real_vector2d e;
	bool in = true;
	real_point2d p;

	if (base->x < bounds->x0)
	{
		set_real_point2d(&p, bounds->x0, bounds->y0);
		set_real_vector2d(&e, 0.0f, bounds->y1 - bounds->y0);

		if (vector_intersects_pill2d(&p, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	if (base->y < bounds->y0)
	{
		set_real_point2d(&p, bounds->x0, bounds->y0);
		set_real_vector2d(&e, bounds->x1 - bounds->x0, 0.0f);

		if (vector_intersects_pill2d(&p, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	if (base->x > bounds->x1)
	{
		set_real_point2d(&p, bounds->x1, bounds->y0);
		set_real_vector2d(&e, 0.0f, bounds->y1 - bounds->y0);

		if (vector_intersects_pill2d(&p, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	if (base->y > bounds->y1)
	{
		set_real_point2d(&p, bounds->x0, bounds->y1);
		set_real_vector2d(&e, bounds->x1 - bounds->x0, 0.0f);

		if (vector_intersects_pill2d(&p, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	return in;
}

bool pill_intersects_rectangle3d(real_point3d const *base, real_vector3d const *height, real width, real_rectangle3d const *bounds)
{
	return false;
}

bool pill_intersects_triangle2d(real_point2d const *base, real_vector2d const *height, real width, real_point2d const *p0, real_point2d const *p1, real_point2d const *p2)
{
	real_vector2d e;
	bool in = true;
	real_vector2d v;

	vector_from_points2d(p0, base, &v);
	vector_from_points2d(p0, p1, &e);

	if (cross_product2d(&v, &e) > 0.0f)
	{
		if (vector_intersects_pill2d(p0, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	vector_from_points2d(p1, base, &v);
	vector_from_points2d(p1, p2, &e);

	if (cross_product2d(&v, &e) > 0.0f)
	{
		if (vector_intersects_pill2d(p1, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	vector_from_points2d(p2, base, &v);
	vector_from_points2d(p2, p0, &e);

	if (cross_product2d(&v, &e) > 0.0f)
	{
		if (vector_intersects_pill2d(p2, &e, base, height, width))
		{
			return true;
		}

		in = false;
	}

	return in;
}

bool pill_intersects_triangle3d(real_point3d const *base, real_vector3d const *height, real width, real_point3d const *p0, real_point3d const *p1, real_point3d const *p2)
{
	bool outside = false;
	real t;
	real_vector3d e1;
	real_vector3d e0;
	real_vector3d n;
	real_vector3d e2;
	real_vector3d v;
	real vn;
	real_point3d p;

	vector_from_points3d(p0, p1, &e0);
	vector_from_points3d(p1, p2, &e1);
	vector_from_points3d(base, p0, &v);
	cross_product3d(&e0, &e1, &n);

	t = dot_product3d(&v, &n) / dot_product3d(height, &n);
	point_from_line3d(base, height, PIN(t, 0.0f, 1.0f), &p);

	vector_from_points3d(p0, &p, &v);

	if (triple_product3d(&e0, &v, &n) < 0.0f)
	{
		if (vector_intersects_pill3d(p0, &e0, base, height, width))
		{
			return true;
		}

		outside = true;
	}

	vector_from_points3d(p1, &p, &v);

	if (triple_product3d(&e1, &v, &n) < 0.0f)
	{
		if (vector_intersects_pill3d(p1, &e1, base, height, width))
		{
			return true;
		}

		outside = true;
	}

	vector_from_points3d(p2, p0, &e2);
	vector_from_points3d(p2, &p, &v);

	if (triple_product3d(&e2, &v, &n) < 0.0f)
	{
		if (vector_intersects_pill3d(p2, &e2, base, height, width))
		{
			return true;
		}

		outside = true;
	}

	if (outside)
	{
		return false;
	}

	if (t > 0.0f && t < 1.0f)
	{
		return true;
	}

	vn = dot_product3d(&v, &n);

	return vn * vn <= width * width * magnitude_squared3d(&n);
}

bool accelerate_to_velocity3d(real_vector3d *velocity, real_vector3d const *velocity_desired, real acceleration_maximum)
{
	real_vector3d acceleration;

	subtract_vectors3d(velocity_desired, velocity, &acceleration);

	if (limit3d(&acceleration, acceleration_maximum))
	{
		add_vectors3d(velocity, &acceleration, velocity);

		return false;
	}

	*velocity = *velocity_desired;

	return true;
}

bool accerate_to_position3d(real_point3d *position, real_vector3d *velocity, real_point3d *position_desired, real velocity_maximum, real acceleration_maximum)
{
	real_vector3d velocity_desired;
	real distance;

	vector_from_points3d(position, position_desired, &velocity_desired);
	distance = normalize3d(&velocity_desired);

	if (distance == 0.0f)
	{
		set_real_vector3d(&velocity_desired, 0.0f, 0.0f, 0.0f);
	}
	else
	{
		scale_vector3d(&velocity_desired, square_root(2.0f * acceleration_maximum * distance), &velocity_desired);
	}

	if (accelerate_to_velocity3d(velocity, &velocity_desired, acceleration_maximum) && distance == 0.0f)
	{
		*position = *position_desired;

		return true;
	}

	add_vectors3d((real_vector3d *)position, velocity, (real_vector3d *)position);

	return false;
}

real real_rectangle2d_area(real_rectangle2d const *bounds)
{
	return (bounds->x1 - bounds->x0) * (bounds->y1 - bounds->y0);
}

real_rectangle2d *real_rectangle2d_enclose_rectangle(real_rectangle2d *bounds, real_rectangle2d const *rectangle)
{
	for (long dimension_index = 0; dimension_index < 2; dimension_index++)
	{
		bounds->m[dimension_index][0] = MIN(bounds->m[dimension_index][0], rectangle->m[dimension_index][0]);
		bounds->m[dimension_index][1] = MAX(bounds->m[dimension_index][1], rectangle->m[dimension_index][1]);
	}

	return bounds;
}

real_rectangle3d *real_rectangle3d_enclose_rectangle(real_rectangle3d *bounds, real_rectangle3d const *rectangle)
{
	for (long dimension_index = 0; dimension_index < 3; dimension_index++)
	{
		bounds->m[dimension_index][0] = MIN(bounds->m[dimension_index][0], rectangle->m[dimension_index][0]);
		bounds->m[dimension_index][1] = MAX(bounds->m[dimension_index][1], rectangle->m[dimension_index][1]);
	}

	return bounds;
}
