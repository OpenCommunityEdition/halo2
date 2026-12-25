#ifndef __MOTION_SENSOR_H__
#define __MOTION_SENSOR_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union point2d;

/* ---------- prototypes */

void motion_sensor_initialize(void);
void motion_sensor_dispose(void);
void motion_sensor_initialize_for_new_map(void);
void motion_sensor_dispose_from_old_map(void);
void motion_sensor_draw_screen(long user_index, bool in_multiplayer, point2d const *pt);

/* ---------- globals */

extern bool debug_motion_sensor_draw_all_units;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void motion_sensor_tick(void);

#endif // __MOTION_SENSOR_H__
