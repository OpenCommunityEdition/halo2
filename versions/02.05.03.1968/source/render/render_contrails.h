#ifndef __RENDER_CONTRAILS_H__
#define __RENDER_CONTRAILS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void render_contrails_ground_mapped(void);
void render_contrails_media_mapped(void);
void render_contrails_normal(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct contrail_definition;
union real_point3d;
union real_vector3d;

real contrail_fade(contrail_definition *contrail_definition, short fade_mode, real_point3d const *world_point, real_vector3d const *world_normal);

#endif // __RENDER_CONTRAILS_H__
