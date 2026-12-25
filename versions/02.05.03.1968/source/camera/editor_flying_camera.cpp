/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/camera_scripting.h"
#include "camera/director.h"
#include "camera/editor_flying_camera.h"
#include "camera/flying_camera.h"
#include "camera/observer.h"
#include "interface/terminal.h"
#include "math/color_math.h"
#include "math/real_math.h"

/* ---------- types */

struct s_persisted_camera_data
{
	s_flying_camera camera_data;
	bool saved;
};

/* ---------- prototypes */

/* The names are the wrong way round: the first one leaves the orbiting camera, the second one enters it. */
void translate_flying_to_orbiting(s_flying_camera *camera);
void translate_orbiting_to_flying(s_flying_camera *camera);

/* ---------- globals */

static real speed = 1.0f;
static long unit_focus = NONE;
static long const speed_multiples[] = { 1, 5, 20, 40, 100 };
static s_observer_result editor_camera_result = { 0 };
static bool is_scripted = false;
static bool use_roll = false;
static s_flying_camera *editor_camera = NULL;
static real_point3d unit_offset = { 0 };
static short camera_mode = _editor_camera_flying;
static s_persisted_camera_data persisted_cameras[NUMBER_OF_EDITOR_CAMERA_MODES] = { 0 };

/* ---------- code */

void editor_camera_bump_speed(void)
{
	static unsigned long index = 0;

	index++;
	index %= NUMBEROF(speed_multiples);
	speed = (real)speed_multiples[index];
	terminal_printf(global_real_argb_white, "speed is now x%f", speed);
}

int editor_camera_get_speed(void)
{
	return (int)speed;
}

bool editor_camera_use_roll(bool new_use_roll)
{
	bool old_use_roll = use_roll;

	use_roll = new_use_roll;
	if (!use_roll && editor_camera)
	{
		editor_camera->roll = 0.0f;
	}

	return old_use_roll;
}

void editor_camera_set_unit_focus(long unit_index)
{
	unit_focus = unit_index;
	if (editor_camera)
	{
		real_matrix4x3 focus_space;

		scripted_camera_get_relative_object_space(unit_focus, &focus_space);
		if (unit_index != NONE)
		{
			matrix4x3_inverse_transform_point(&focus_space, &editor_camera->position, &unit_offset);
		}
		else
		{
			unit_offset = *global_origin3d;
		}
	}
}

long editor_camera_get_unit_focus(void)
{
	return unit_focus;
}

short editor_camera_get_mode(void)
{
	return camera_mode;
}

bool editor_camera_get_scripted(void)
{
	return is_scripted;
}

void translate_flying_to_orbiting(s_flying_camera *camera) // static, but nothing calls it yet
{
	persisted_cameras[_editor_camera_orbiting].camera_data = *camera;
	persisted_cameras[_editor_camera_orbiting].saved = true;
	camera->position = editor_camera_result.position;
	euler_angles2d_from_vector3d(&camera->orientation, &editor_camera_result.forward);
	editor_camera_set_unit_focus(unit_focus);
}

void translate_orbiting_to_flying(s_flying_camera *camera) // static, but nothing calls it yet
{
	static real const default_distance = 1.0f;

	persisted_cameras[_editor_camera_flying].camera_data = *camera;
	if (persisted_cameras[_editor_camera_orbiting].saved)
	{
		*camera = persisted_cameras[_editor_camera_orbiting].camera_data;
	}
	else
	{
		camera->position.x = 0.0f;
		camera->position.y = default_distance;
		camera->position.z = 0.0f;
		euler_angles2d_from_vector3d(&camera->orientation, &editor_camera_result.forward);
	}
}
