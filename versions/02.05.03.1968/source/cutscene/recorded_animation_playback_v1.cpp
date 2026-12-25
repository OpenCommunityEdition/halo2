/* ---------- headers */

#include "cseries/cseries.h"
#include "cutscene/recorded_animation_definitions.h"
#include "cutscene/recorded_animation_initialize.h"
#include "cutscene/recorded_animation_playback_v1.h"
#include "units/unit_control.h"

/* ---------- types */

typedef void (*apply_event_v1_proc)(unit_control_data *control, animation_event_v1 const *anim_event_v1, char const **playback_stream);

/* ---------- code */

void recorded_animation_initialize_event_stream_v1(animation_playback_controller *animation_state, unit_control_data *control, char const **playback_stream, unsigned char unit_control_version)
{
	recorded_animation_initialize_unit_control(control, playback_stream, unit_control_version);
}

void byte_swap_recording_stream_v1(void *data, long size, unsigned char unit_control_version)
{
}
