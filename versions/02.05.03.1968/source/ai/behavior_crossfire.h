#ifndef __BEHAVIOR_CROSSFIRE_H__
#define __BEHAVIOR_CROSSFIRE_H__
#pragma once

/* ---------- types */

struct ai_information_data;
struct behavior_state;
struct joint_state_datum;

/* ---------- prototypes/BEHAVIOR_CROSSFIRE.CPP */

short behavior_crossfire_get_desire(long);
short behavior_crossfire_next(long, behavior_state *, behavior_state *);
long behavior_crossfire_activate(long, behavior_state *);
void behavior_crossfire_deactivate(long, behavior_state *, joint_state_datum *);
bool behavior_crossfire_perform(long, behavior_state *, joint_state_datum *);
void behavior_crossfire_update(long, behavior_state *, joint_state_datum *);
void behavior_crossfire_control(long, behavior_state *, joint_state_datum *);
short behavior_crossfire_select_actors(long, long, behavior_state *, ai_information_data *);

#endif // __BEHAVIOR_CROSSFIRE_H__
