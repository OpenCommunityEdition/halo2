/* ---------- headers */

#include "cseries/cseries.h"
#include "cutscene/recorded_animation_definitions.h"
#include "cutscene/recorded_animation_initialize.h"
#include "cutscene/recorded_animation_playback.h"
#include "math/real_math.h"
#include "units/unit_control.h"

/* ---------- constants */

enum
{
	k_controller_half_circle = 1000
};

/* ---------- types */

typedef void (*apply_event_proc)(animation_playback_controller *animation_state, unit_control_data *control, animation_event_header const *header, char const **playback_stream);

/* ---------- prototypes */

void update_controller_char(vector_char_difference_data const *event_data, direction_playback_controller *control);
void uncompress_vector_from_controller(real_vector3d *vector, direction_playback_controller const *controller);
void update_controller_short(vector_short_difference_data const *event_data, direction_playback_controller *control);

/* ---------- code */

void update_controller_char(vector_char_difference_data const *event_data, direction_playback_controller *control) // static, but nothing calls it yet
{
	control->yaw += event_data->delta_yaw;

	if (control->yaw > k_controller_half_circle)
	{
		control->yaw -= k_controller_half_circle;
	}
	else if (control->yaw < -k_controller_half_circle)
	{
		control->yaw += k_controller_half_circle;
	}

	control->pitch += event_data->delta_pitch;
}

void uncompress_vector_from_controller(real_vector3d *vector, direction_playback_controller const *controller) // static, but nothing calls it yet
{
	real_euler_angles2d t;

	t.yaw = controller->yaw * (2.0f * _pi) / (2 * k_controller_half_circle);
	t.pitch = controller->pitch * (2.0f * _pi) / (2 * k_controller_half_circle);
	vector3d_from_euler_angles2d(vector, &t);
}

void update_controller_short(vector_short_difference_data const *event_data, direction_playback_controller *control) // static, but nothing calls it yet
{
	control->yaw += event_data->delta_yaw;

	if (control->yaw > k_controller_half_circle)
	{
		control->yaw -= k_controller_half_circle;
	}
	else if (control->yaw < -k_controller_half_circle)
	{
		control->yaw += k_controller_half_circle;
	}

	control->pitch += event_data->delta_pitch;
}

void recorded_animation_initialize_event_stream(animation_playback_controller *animation_state, unit_control_data *control, char const **playback_stream, unsigned char unit_control_version)
{
	recorded_animation_initialize_unit_control(control, playback_stream, unit_control_version);
	*animation_state = *(animation_playback_controller const *)*playback_stream;
	*playback_stream += sizeof(animation_playback_controller);
}

void byte_swap_recording_stream(void *data, long size, unsigned char unit_control_version)
{
}
