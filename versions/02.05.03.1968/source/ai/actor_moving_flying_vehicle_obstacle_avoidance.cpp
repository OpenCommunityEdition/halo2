/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actor_moving_flying_vehicle_obstacle_avoidance.h"
#include "math/real_math.h"

/* ---------- constants */

static real const k_degrees_to_radians = _pi / 180.0f;

/* ---------- types */

struct vector_avoidance_ray
{
	real length;
	real_vector3d offset;
	real_vector3d divergence;
};

/* ---------- globals */

vector_avoidance_ray sense_rays[VECTOR_AVOIDANCE_NUMBER_OF_SENSE_RAYS];
real_vector3d avoidance_directions[VECTOR_AVOIDANCE_NUMBER_OF_DIRECTIONS];
vector_avoidance_ray avoidance_rays[VECTOR_AVOIDANCE_NUMBER_OF_DIRECTIONS][VECTOR_AVOIDANCE_NUMBER_OF_AVOID_RAYS];
static real const sense_ray_length = 1.0f;
static real const sense_ray_offset = 0.7f;
static real const sense_ray_offsets[VECTOR_AVOIDANCE_NUMBER_OF_SENSE_RAYS] = { 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f };
static real const sense_ray_divergences[VECTOR_AVOIDANCE_NUMBER_OF_SENSE_RAYS] = { 0.0f, 0.3f, 0.3f, 0.3f, 0.3f, 1.0f, 1.0f, 1.0f, 1.0f };
static real const sense_ray_angles[VECTOR_AVOIDANCE_NUMBER_OF_SENSE_RAYS] = { 0.0f, 0.0f, 0.5f * _pi, _pi, 1.5f * _pi, 0.0f, 0.5f * _pi, _pi, 1.5f * _pi };
static real const avoidance_ray_length = 0.7f;
static real const avoidance_ray_angles[VECTOR_AVOIDANCE_NUMBER_OF_DIRECTIONS] = { 0.0f, 0.25f * _pi, 0.5f * _pi, 0.75f * _pi, _pi, 1.25f * _pi, 1.5f * _pi, 1.75f * _pi };
static real const avoidance_ray_offsets[VECTOR_AVOIDANCE_NUMBER_OF_AVOID_RAYS] = { 0.7f, 1.0f };
static real sense_ray_divergence = 3.0f * k_degrees_to_radians;
static real avoidance_ray_divergence[VECTOR_AVOIDANCE_NUMBER_OF_AVOID_RAYS] = { 30.0f * k_degrees_to_radians, 55.0f * k_degrees_to_radians };

/* ---------- public code */

void actor_move_transform_avoidance_vector(
	vector_avoidance_data *data,
	real_vector3d const *in_vector,
	real_vector3d *out_vector)
{
	*out_vector = *global_zero_vector3d;
	/* the parentheses are needed for the match */
	point_from_line3d((real_point3d const *)out_vector, &data->forward, in_vector->i, (real_point3d *)out_vector);
	point_from_line3d((real_point3d const *)out_vector, &data->left, (in_vector->j), (real_point3d *)out_vector);
	point_from_line3d((real_point3d const *)out_vector, &data->up, (in_vector->k), (real_point3d *)out_vector);
}

void actor_move_initialize(void)
{
	for (short index = 0; index < (short)NUMBEROF(sense_rays); index++)
	{
		real sine_angle = sine(sense_ray_angles[index]);
		real cosine_angle = cosine(sense_ray_angles[index]);
		real sine_divergence = sine(sense_ray_divergence * sense_ray_divergences[index]);
		real cosine_divergence = cosine(sense_ray_divergence * sense_ray_divergences[index]);

		sense_rays[index].length = sense_ray_length;
		sense_rays[index].offset.i = 0.0f;
		sense_rays[index].offset.j = sense_ray_offset * sense_ray_offsets[index] * cosine_angle;
		sense_rays[index].offset.k = sense_ray_offset * sense_ray_offsets[index] * sine_angle;
		sense_rays[index].divergence.i = cosine_divergence;
		sense_rays[index].divergence.j = sine_divergence * cosine_angle;
		sense_rays[index].divergence.k = sine_divergence * sine_angle;
	}

	for (short ring_index = 0; ring_index < (short)NUMBEROF(avoidance_ray_offsets); ring_index++)
	{
		real sine_divergence = sine(avoidance_ray_divergence[ring_index]);
		real cosine_divergence = cosine(avoidance_ray_divergence[ring_index]);

		for (short index = 0; index < (short)NUMBEROF(avoidance_directions); index++)
		{
			real sine_angle = sine(avoidance_ray_angles[index]);
			real cosine_angle = cosine(avoidance_ray_angles[index]);

			avoidance_directions[index].i = 0.0f;
			avoidance_directions[index].j = cosine_angle;
			avoidance_directions[index].k = sine_angle;

			avoidance_rays[index][ring_index].length = avoidance_ray_length;
			scale_vector3d(&avoidance_directions[index], avoidance_ray_offsets[ring_index], &avoidance_rays[index][ring_index].offset);
			scale_vector3d(&avoidance_directions[index], sine_divergence, &avoidance_rays[index][ring_index].divergence);
			avoidance_rays[index][ring_index].divergence.i = cosine_divergence;
		}
	}
}
