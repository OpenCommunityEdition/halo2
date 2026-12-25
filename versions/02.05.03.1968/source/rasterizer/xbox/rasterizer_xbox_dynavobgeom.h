#ifndef __RASTERIZER_XBOX_DYNAVOBGEOM_H__
#define __RASTERIZER_XBOX_DYNAVOBGEOM_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct shader;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct bitmap_data;
struct rasterizer_dynamic_screen_geometry_parameters;
union real_point3d;
struct render_animation;

void rasterizer_dynamic_unlit_geometry_draw(shader const *shader, bitmap_data const *primary_map, render_animation const *animation, long dynamic_triangle_buffer_index, long dynamic_vertex_buffer_index, long triangle_count, real_point3d const *centroid, unsigned long geometry_flags);
void rasterizer_dynamic_unlit_geometry_draw_stopgate(shader const *, bitmap_data const *, render_animation const *, long, long, real_point3d const *, unsigned long, short);
void rasterizer_dynamic_screen_geometry_add_multitexture_params_to_base(rasterizer_dynamic_screen_geometry_parameters *base, rasterizer_dynamic_screen_geometry_parameters const *multitext_params);
bool screen_quad_build_vertices(void *data, unsigned long size, void *context);

#endif // __RASTERIZER_XBOX_DYNAVOBGEOM_H__
