#ifndef __RASTERIZER_TEXT_H__
#define __RASTERIZER_TEXT_H__
#pragma once

/* ---------- headers */

#include "math/integer_math.h"
#include "math/color_math.h"
#include "rasterizer/rasterizer.h"

/* ---------- forward declarations */

struct bitmap_data;
union point2d;
union real_rgb_color;
union rectangle2d;

/* ---------- prototypes */

void rasterizer_draw_string(rectangle2d const *bounds, rectangle2d const *clip_bounds, point2d *cursor, short height_adjust, char const *string);
void rasterizer_draw_string(rectangle2d const *bounds, rectangle2d const *clip_bounds, point2d *cursor, short height_adjust, char const *string, real_rgb_color const *color);
void rasterizer_text_begin(rasterizer_dynamic_screen_geometry_parameters const *parameters);
void rasterizer_text_draw_character(dynamic_screen_vertex const *vertices);
void rasterizer_text_end(void);
void rasterizer_text_cache_flush(void);
bool rasterizer_text_cache_initialize(void);
void rasterizer_text_cache_dispose(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_draw_unicode_string(rectangle2d const *bounds, rectangle2d const *clip, point2d *cursor_reference, short height_adjust, unsigned short const *string);
void rasterizer_draw_unicode_string(rectangle2d const *, rectangle2d const *, point2d *, short, unsigned short const *, real_rgb_color const *);
void rasterizer_draw_unicode_string_scaled(rectangle2d const *, rectangle2d const *, point2d *, short, unsigned short const *, real, real_rgb_color const *, real_rgb_color const *);

#endif // __RASTERIZER_TEXT_H__
