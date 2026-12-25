#ifndef __RASTERIZER_XBOX_SHADERS_H__
#define __RASTERIZER_XBOX_SHADERS_H__
#pragma once

/* ---------- types */

union real_vector2d;
struct tag_block;

/* ---------- prototypes/RASTERIZER_XBOX_SHADERS.CPP */

bool rasterizer_shader_draw_geometry(long, long, bool, long, long, real_vector2d const *, unsigned short const *, long);
bool rasterizer_shader_draw(long, tag_block const *, long, long, bool, long, long, real_vector2d const *, unsigned short const *, long);

#endif // __RASTERIZER_XBOX_SHADERS_H__
