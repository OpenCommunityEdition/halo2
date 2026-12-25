#ifndef __RASTERIZER_XBOX_WIDGETS_H__
#define __RASTERIZER_XBOX_WIDGETS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_point3d;
union real_vector2d;
union real_vector4d;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_point2d;

void rasterizer_widget_draw_sprite2d(real_point2d const *point, real radius, real_vector2d const *scale, real_vector2d const *texture_size, real rotation, unsigned long color);
void rasterizer_widget_draw_sprite3d(real_point3d const *point, real radius, real_vector2d const *scale, real rotation, unsigned long color);

#endif // __RASTERIZER_XBOX_WIDGETS_H__
