#ifndef __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
#define __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
#pragma once

/* ---------- types */

union real_point2d;
union real_rectangle2d;
union real_vector4d;

/* ---------- prototypes/RASTERIZER_XBOX_DRAW_PRIMITIVES.CPP */

void rasterizer_draw_fullscreen_quad(real_rectangle2d const *, bool (*)(void *), bool (*)(long, real_rectangle2d const *, real_point2d const *, real_vector4d *, void *), bool (*)(void *), void *);
void rasterizer_fullscreen_quad_set_position(real_rectangle2d const *bounds, real_point2d const *location, real z, real_vector4d *output);
void rasterizer_fullscreen_quad_set_fullscreen_texture(real_rectangle2d const *bounds, real_point2d const *location, real_vector4d *output);

#endif // __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
