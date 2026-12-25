#ifndef __UNIT_ANIMATION_H__
#define __UNIT_ANIMATION_H__
#pragma once

#include "tag_files/string_ids.h"
#include "cseries/cseries.h"

/* ---------- forward declarations */

enum string_id;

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
