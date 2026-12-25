#ifndef __RASTERIZER_SWIZZLE_H__
#define __RASTERIZER_SWIZZLE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"

/* ---------- forward declarations */

struct bitmap_data;

/* ---------- prototypes */

short rasterizer_xbox_bitmap_get_low_detail_max_mipmap_count(bitmap_data const *bitmap);
short rasterizer_xbox_bitmap_size_get_max_mipmap_count(short width, short height, short depth, short bitmap_format, bool linear, short mipmap_count);
long rasterizer_xbox_bitmap_get_pixel_data_size(bitmap_data const *bitmap);
bool rasterizer_xbox_bitmap_rebuild_hardware_format(bitmap_data *, e_texture_size);
void bitmap_swizzle_vector2d(short dim_x, short dim_y, short x, short y, long *const result);
short rasterizer_xbox_bitmap_get_max_mipmap_count(bitmap_data const *bitmap);
long rasterizer_xbox_bitmap_size_get_pixel_data_size(short width, short height, short depth, short type, short bitmap_format, bool linear, short mipmap_count);
void rasterizer_xbox_bitmap_swizzle2d_byte(void *dst, void const *src, short width, short height);
void rasterizer_xbox_bitmap_swizzle2d_word(void *dst, void const *src, short width, short height);
void rasterizer_xbox_bitmap_swizzle2d_long(void *dst, void const *src, short width, short height);
void rasterizer_xbox_bitmap_swizzle3d_byte(void *dst, void const *src, short width, short height, short depth);
void rasterizer_xbox_bitmap_swizzle3d_word(void *dst, void const *src, short width, short height, short depth);
void rasterizer_xbox_bitmap_swizzle3d_long(void *dst, void const *src, short width, short height, short depth);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void bitmap_swizzle_vector3d(short dim_x, short dim_y, short dim_z, short x, short y, short z, long *const result);
void rasterizer_xbox_bitmap_swizzle(bitmap_data *bitmap);

#endif // __RASTERIZER_SWIZZLE_H__
