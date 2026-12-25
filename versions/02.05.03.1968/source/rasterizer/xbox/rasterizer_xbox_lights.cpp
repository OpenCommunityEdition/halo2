/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/xbox/rasterizer_xbox_lights.h"
#include <xtl.h>

/* ---------- globals */

real_vector3d global_plasma_matrix[3]=
{
	{ 1.0f, 0.0f, 0.0f },
	{ 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 1.0f }
};

/* ---------- public code */

void rasterizer_plasma_lights_update(real dt)
{
	real angular_speed1 = 0.5f * rasterizer_debug_options.pad3_scale;
	real angular_speed2 = 0.3f * rasterizer_debug_options.pad3_scale;
	real delta_rotation_roll = dt * angular_speed1;
	real delta_rotation_yaw = dt * angular_speed2;
	real sin_theta1 = sine(delta_rotation_roll);
	real cos_theta1 = cosine(delta_rotation_roll);
	real sin_theta2 = sine(delta_rotation_yaw);
	real cos_theta2 = cosine(delta_rotation_yaw);
	real_vector3d const *axis1 = &global_window_parameters.camera.forward;
	real_vector3d const *axis2 = &global_window_parameters.camera.up;
	real_matrix4x3 matrix_1;
	real_matrix4x3 matrix_2;

	matrix4x3_rotation_from_axis_and_angle(&matrix_1, axis1, sin_theta1, cos_theta1);
	matrix4x3_rotation_from_axis_and_angle(&matrix_2, axis2, sin_theta2, cos_theta2);
	matrix4x3_transform_normal(&matrix_1, &global_plasma_matrix[0], &global_plasma_matrix[0]);
	matrix4x3_transform_normal(&matrix_1, &global_plasma_matrix[1], &global_plasma_matrix[1]);
	matrix4x3_transform_normal(&matrix_1, &global_plasma_matrix[2], &global_plasma_matrix[2]);
	matrix4x3_transform_normal(&matrix_2, &global_plasma_matrix[0], &global_plasma_matrix[0]);
	matrix4x3_transform_normal(&matrix_2, &global_plasma_matrix[1], &global_plasma_matrix[1]);
	matrix4x3_transform_normal(&matrix_2, &global_plasma_matrix[2], &global_plasma_matrix[2]);
}
