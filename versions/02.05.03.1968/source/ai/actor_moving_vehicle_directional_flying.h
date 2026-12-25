#ifndef __ACTOR_MOVING_VEHICLE_DIRECTIONAL_FLYING_H__
#define __ACTOR_MOVING_VEHICLE_DIRECTIONAL_FLYING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_vector3d;

/* ---------- prototypes */

void actor_move_calculate_directional_flying_movement(long, real_vector3d const *, real_vector3d *, short *, real_vector3d *, bool *, bool *);

#endif // __ACTOR_MOVING_VEHICLE_DIRECTIONAL_FLYING_H__
