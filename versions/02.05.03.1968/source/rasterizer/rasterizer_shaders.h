#ifndef __RASTERIZER_SHADERS_H__
#define __RASTERIZER_SHADERS_H__
#pragma once

#include "tag_files/string_ids.h"
#include "cseries/cseries.h"
#include "math/color_math.h"

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_rgb_color;

bool rasterizer_shader_get_value_override(long, string_id, real *);
bool rasterizer_shader_get_color_override(long, bool, real_rgb_color *);

#endif // __RASTERIZER_SHADERS_H__
