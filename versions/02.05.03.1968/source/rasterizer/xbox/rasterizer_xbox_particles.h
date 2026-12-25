#ifndef __RASTERIZER_XBOX_PARTICLES_H__
#define __RASTERIZER_XBOX_PARTICLES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct real_matrix4x3;
union real_point3d;
union real_vector3d;
union real_vector4d;

/* ---------- prototypes */

bool rasterizer_particle_group_begin(long billboard_type, long level_of_detail, long shader_index, long layer_index, long pass_index, real_matrix4x3 const *local_to_world_xform);
// does not compile yet: void rasterizer_particle_group_add_directed(real_point3d const *, real_vector3d const *, real, real, unsigned long, real, unsigned long, real_rectangle2d const *, real_rectangle2d const *, unsigned char, unsigned char);
void rasterizer_particle_group_end(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_rectangle2d;

void rasterizer_particle_group_add_directionless(real_point3d const *position, real scale, real rotation, unsigned long color, real_rectangle2d const *texcoords);

#endif // __RASTERIZER_XBOX_PARTICLES_H__
