#ifndef __GAME_TIME_H__
#define __GAME_TIME_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	TICKS_PER_SECOND = 30
};

/* ---------- prototypes */

long game_time_get(void);
bool game_time_get_paused(void);
long game_tick_rate(void);
real game_time_get_speed(void);
void game_time_set_paused(bool paused);
void game_time_set_speed(real speed);
real game_time_update(real time_delta_sec);
void game_time_initialize(void);
void game_time_dispose(void);
void game_time_initialize_for_new_map(void);
void game_time_dispose_from_old_map(void);

/* ---------- globals */

extern real debug_game_speed;
extern bool debug_game_time_lock;
extern bool debug_game_time_statistics;
extern bool debug_pause_game;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

bool game_time_initialized(void);
void game_time_reset(void);
void game_time_start(long);
void game_time_end(void);
short game_time_get_elapsed(void);
bool game_connection_is_networked(long);
long game_connection_get(void);

#endif // __GAME_TIME_H__
