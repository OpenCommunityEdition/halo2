#ifndef __ACTOR_MOVING_VEHICLE_NONDIRECTIONAL_GROUND_H__
#define __ACTOR_MOVING_VEHICLE_NONDIRECTIONAL_GROUND_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_vector3d;

/* ---------- prototypes */

void actor_move_calculate_nondirectional_ground_movement(long, real_vector3d const *, real_vector3d *, short *, real_vector3d *, bool *, bool *);
void debug_nondirectional_ground_turn_info(long actor_index);

#endif // __ACTOR_MOVING_VEHICLE_NONDIRECTIONAL_GROUND_H__
