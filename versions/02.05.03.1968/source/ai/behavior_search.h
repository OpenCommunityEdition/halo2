#ifndef __BEHAVIOR_SEARCH_H__
#define __BEHAVIOR_SEARCH_H__
#pragma once

/* ---------- types */

struct behavior_state;
struct uncover_behavior_state_data;

/* ---------- prototypes/BEHAVIOR_SEARCH.CPP */

short behavior_find_pursuit_get_desire(long);
bool find_pursuit_position(long, long, uncover_behavior_state_data *);
short behavior_find_pursuit_next(long, behavior_state *, behavior_state *);
bool behavior_find_pursuit_perform(long, behavior_state *);
void behavior_find_pursuit_control(long, behavior_state *);
short behavior_search_get_desire(long actor_index);
short behavior_search_next(long actor_index, behavior_state *data, behavior_state *new_data);
bool behavior_search_activate(long actor_index, behavior_state *data);
short behavior_search_decide(long actor_index, short layer, behavior_state *new_state_data);

#endif // __BEHAVIOR_SEARCH_H__
