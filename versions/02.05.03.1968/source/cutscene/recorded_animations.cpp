/* ---------- headers */

#include "cseries/cseries.h"
#include "cutscene/recorded_animation_definitions.h"
#include "cutscene/recorded_animations.h"
#include "memory/data.h"
#include "units/unit_control.h"

/* ---------- constants */

enum
{
	_recording_thread_finished_bit = 0,
	_recording_thread_killed_bit,
	_recording_thread_unit_was_controlled_bit,
	_recording_thread_delete_unit_on_complete_bit,
	_recording_thread_hover_vehicle_on_complete_bit,
	NUMBER_OF_RECORDING_THREAD_FLAGS
};

/* ---------- structures */

typedef void (*initialize_event_stream_proc)(animation_playback_controller *animation_state, unit_control_data *control, char const **playback_stream, unsigned char unit_control_version);
typedef bool (*apply_event_stream_proc)(animation_playback_controller *animation_state, unit_control_data *control, long *ticks, char const **playback_stream);

struct animation_thread
{
	short identifier;
	long unit_index;
	word ticks_left;
	word flags;
	long relative_ticks;
	char const *event_stream;
	unit_control_data controller;
	animation_playback_controller animation_state;
	short version;
};

/* ---------- prototypes */

bool recorded_animation_play_internal(long unit_index, short animation_index, word extra_flags); // static, not matched yet
animation_thread *get_controlling_thread(long unit_index, long *thread_index_reference); // static, not matched yet

/* ---------- globals */

static s_data_array *animation_threads = NULL;

/* ---------- code */

void recorded_animations_dispose_from_old_map(void)
{
	data_make_invalid(animation_threads);
}

void recorded_animation_kill(long unit_index)
{
	animation_thread *thread = get_controlling_thread(unit_index, NULL);

	if (thread)
	{
		SET_FLAG(thread->flags, _recording_thread_finished_bit, true);
		SET_FLAG(thread->flags, _recording_thread_killed_bit, true);
	}
}

bool recorded_animation_play(long unit_index, short animation_index)
{
	return recorded_animation_play_internal(unit_index, animation_index, 0);
}

bool recorded_animation_play_and_delete(long unit_index, short animation_index)
{
	return recorded_animation_play_internal(unit_index, animation_index, FLAG(_recording_thread_delete_unit_on_complete_bit));
}

bool recorded_animation_play_and_hover(long vehicle_index, short animation_index)
{
	return recorded_animation_play_internal(vehicle_index, animation_index, FLAG(_recording_thread_hover_vehicle_on_complete_bit));
}
