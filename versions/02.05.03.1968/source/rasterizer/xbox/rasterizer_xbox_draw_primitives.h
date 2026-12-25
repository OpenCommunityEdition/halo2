#ifndef __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
#define __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
#pragma once

/* ---------- constants */

/* The vertex registers that a fullscreen quad asks its callback for. */
enum
{
	_fullscreen_quad_position_register = 0,
	_fullscreen_quad_texture0_register = 9,
	_fullscreen_quad_texture1_register,
	_fullscreen_quad_texture2_register,
	_fullscreen_quad_texture3_register
};

/* ---------- types */

union real_point2d;
union real_rectangle2d;
union real_vector4d;

typedef bool (*fullscreen_quad_callback)(void *data);
typedef bool (*fullscreen_quad_get_register_callback)(long register_index, real_rectangle2d const *bounds, real_point2d const *location, real_vector4d *output, void *data);

/* ---------- prototypes/RASTERIZER_XBOX_DRAW_PRIMITIVES.CPP */

void rasterizer_draw_fullscreen_quad(real_rectangle2d const *bounds, fullscreen_quad_callback setup, fullscreen_quad_get_register_callback get_register, fullscreen_quad_callback cleanup, void *data);
void rasterizer_fullscreen_quad_set_position(real_rectangle2d const *bounds, real_point2d const *location, real z, real_vector4d *output);
void rasterizer_fullscreen_quad_set_fullscreen_texture(real_rectangle2d const *bounds, real_point2d const *location, real_vector4d *output);

#endif // __RASTERIZER_XBOX_DRAW_PRIMITIVES_H__
