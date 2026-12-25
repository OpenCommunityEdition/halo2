#ifndef __RASTERIZER_XBOX_FOG_H__
#define __RASTERIZER_XBOX_FOG_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct render_fog;
union real_point3d;
union real_vector3d;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_fog_draw(void);

#endif // __RASTERIZER_XBOX_FOG_H__
