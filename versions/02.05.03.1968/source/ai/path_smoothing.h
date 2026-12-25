#ifndef __PATH_SMOOTHING_H__
#define __PATH_SMOOTHING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct path_state;
struct path_step;

/* ---------- prototypes */

void path_smooth(path_state *state, short raw_step_count, path_step const *raw_steps, short *smoothed_step_count, path_step *smoothed_steps, bool *steps_finish_path);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct path_collision_result;
struct pathfinding_data;
union real_point3d;

long find_sector_index(real_point3d const *, long, real_point3d const *, path_collision_result *);
long find_sector_index(pathfinding_data *, real_point3d const *, long, real_point3d const *, path_collision_result *);

#endif // __PATH_SMOOTHING_H__
