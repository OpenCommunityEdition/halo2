#ifndef __PLAYER_RUMBLE_H__
#define __PLAYER_RUMBLE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

struct rumble_definition;

void rumble_player_clear_scripted_effect(void);
void rumble_player_set_scripted_values(real left, real right);
void rumble_player_set_scripted_scale(real scale);
void rumble_player_impulse(long local_player_index, rumble_definition *rumble_definition, real scale, real time_scale);
void rumble_player_clear(long user_index);
void rumble_player_continuous(long user_index, real low_frequency_strength, real high_frequency_strength);
void rumble_update(real dt);
void rumble_clear_all_now(void);
void rumble_initialize(void);
void rumble_dispose(void);
void rumble_initialize_for_new_map(void);
void rumble_dispose_from_old_map(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct player_rumble_datum;

player_rumble_datum *rumble_get(long user_index);

#endif // __PLAYER_RUMBLE_H__
