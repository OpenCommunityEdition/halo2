#ifndef __UNIT_ANIMATION_H__
#define __UNIT_ANIMATION_H__
#pragma once

#include "tag_files/string_ids.h"
#include "cseries/cseries.h"
#include "animations/animation_channel.h"
#include "animations/animation_id.h"
#include "animations/animation_interpolation.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "units/emotion_animation.h"
#include "units/lipsync_animation.h"

/* ---------- constants */

enum e_unit_animation_flags
{
	_unit_animation_postpone_weapon_ik_until_interpolation_ends_bit = 0,
	_unit_animation_showing_acceleration_bit,
	_unit_animation_ignore_translation_bit,
	_unit_animation_fallen_on_front_bit,
	_unit_animation_custom_bit,
	_unit_animation_aiming_with_euler_screen_bit,
	_unit_animation_looking_with_euler_screen_bit,
	_unit_animation_playing_soft_ping_bit,
	_unit_animation_reattach_after_custom_animation_bit,
	k_unit_animation_flags_count
};

enum e_unit_animation_key_frame_status
{
	_unit_animation_key_frame_status_none = 0,
	_unit_animation_key_frame_status_past,
	_unit_animation_key_frame_status_future,
	k_unit_animation_key_frame_status_count
};

enum e_unit_weapon_config
{
	k_unit_animation_current_weapon_config = 0,
	k_unit_animation_dual_weapon_only,
	k_unit_animation_primary_weapon_only,
	k_unit_animation_secondary_weapon_only
};

/* s_unit_animation.auxilary_animation_ids */
enum
{
	_unit_auxilary_animation_aim_weapon_up = 0,
	_unit_auxilary_animation_aim_weapon_down,
	_unit_auxilary_animation_primary_arm_offsets,
	_unit_auxilary_animation_secondary_arm_offsets,
	_unit_auxilary_animation_primary_grip,
	_unit_auxilary_animation_secondary_grip,
	_unit_auxilary_animation_look,
	k_unit_auxilary_animation_count
};

/* ---------- forward declarations */

enum string_id;
class c_model_animation_graph;
struct real_matrix4x3;
struct real_orientation;

/* ---------- types */

/* What the unit's animation_storage holds. */
struct s_unit_animation
{
	c_flags_no_init<e_unit_animation_flags, word, k_unit_animation_flags_count> flags;
	byte blink_countdown;
	char seat_change_cache_delay;
	real_rectangle2d aiming_screen_bounds;
	real_rectangle2d looking_screen_bounds;
	long external_animation_graph_index;
	long animation_relative_object_index;
	string_id forced_animation_mode_name;
	s_lipsync_packed_data lipsync_data;
	s_emotion_animation_data emotional_data;
	short left_eye_bone_index;
	short right_eye_bone_index;
	c_interpolator_control weapon_ik_interpolator;
	c_interpolator_control mode_ik_interpolator;
	c_interpolator_control lower_weapon_interpolator;
	c_interpolator_control look_screen_interpolator;
	c_interpolator_control aim_screen_interpolator;
	string_id cached_primary_weapon_class;
	string_id cached_secondary_weapon_name;
	c_animation_channel primary_impulse_channel;
	c_animation_channel secondary_impulse_channel;
	c_animation_channel overlay_channel;
	c_animation_id auxilary_animation_ids[k_unit_auxilary_animation_count];
	c_animation_id acceleration_animation_ids[k_total_acceleration_impulses];
};

struct unit_animation_control_data
{
	string_id mode_desired;
	string_id state_desired;
	bool state_is_urgent;
	bool crouching;
	word pad;
};

/* ---------- prototypes */

bool unit_animation_set_seat_and_state(long, string_id, string_id, bool);
bool unit_animation_state_interruptable(long animation, long new_state);
bool unit_animation_action_loops(long unit_index);
bool unit_animation_state_loops(long unit_index);

/* ---------- globals */

extern bool enable_eye_tracking;
extern bool enable_player_transitions;
extern bool unit_animation_report_missing_animations;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

class c_animation2_impulse_navigator;

bool unit_animation_reset_aiming_screen(long);
bool unit_animation_reset_looking_screen(long);
void unit_animation_update_impulses_on_weapon_change(long);
void unit_animation_update_impulses_on_graph_change(long);
bool unit_animation_find_parallel_impulse(long, c_animation2_impulse_navigator *, string_id);
void unit_animation_set_impulse(long, c_animation2_impulse_navigator *, long);
bool unit_animation_next_impulse(long, string_id);
bool unit_animation_default_impulse(long, string_id);
bool unit_animation_callback_impulse(long, c_animation2_impulse_navigator *);
bool unit_animation_callback_transition(long, bool, bool);
short unit_animation_compute_interpolation_frame_count(long old_state, long new_state);
bool unit_animation_set_seat(long, string_id, bool);
bool unit_animation_validate_impulse(long);
bool unit_animation_set_state(long unit_index, string_id new_state);
bool unit_animation_busy(long animation);
long unit_animation_get_aiming_screen_index(long);

#endif // __UNIT_ANIMATION_H__
