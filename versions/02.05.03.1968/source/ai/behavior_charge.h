#ifndef __BEHAVIOR_CHARGE_H__
#define __BEHAVIOR_CHARGE_H__
#pragma once

/* ---------- types */

struct behavior_state;

/* ---------- prototypes/BEHAVIOR_CHARGE.CPP */

short charge_children_next(long actor_index, behavior_state *state, behavior_state *new_state_data);
void charge_movement_helper(long, real, real, bool *, bool *);
void charge_mark_unreachable_helper(long actor_index, real range, bool failed);
short behavior_melee_charge_get_desire(long actor_index);
bool behavior_melee_charge_perform(long actor_index, behavior_state *data);
void behavior_melee_charge_control(long actor_index, behavior_state *data);
bool melee_activate_helper(long actor_index, behavior_state *data, bool leaping);
bool behavior_melee_charge_activate(long actor_index, behavior_state *state_data);
short behavior_melee_leaping_charge_get_desire(long actor_index);
bool behavior_melee_leaping_charge_perform(long actor_index, behavior_state *data);
void behavior_melee_leaping_charge_update(long actor_index, behavior_state *state);
void behavior_melee_leaping_charge_control(long actor_index, behavior_state *state);
bool behavior_melee_leaping_charge_activate(long actor_index, behavior_state *state_data);
short behavior_vehicle_charge_get_desire(long actor_index);
bool behavior_vehicle_charge_perform(long actor_index, behavior_state *data);
void behavior_vehicle_charge_control(long actor_index, behavior_state *data);
bool behavior_vehicle_charge_activate(long actor_index, behavior_state *data);
short behavior_charge_next(long, behavior_state *, behavior_state *);
bool behavior_charge_activate(long, behavior_state *);
void behavior_charge_deactivate(long, behavior_state *);
short behavior_charge_get_desire(long);
short behavior_charge_decide(long, short, behavior_state *);

#endif // __BEHAVIOR_CHARGE_H__
