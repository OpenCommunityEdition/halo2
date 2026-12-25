#ifndef __RASTERIZER_DEBUG_H__
#define __RASTERIZER_DEBUG_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"
#include "math/integer_math.h"
#include "math/real_math.h"

/* ---------- constants */

/* What the cache of debug primitives is sorted by. */
enum
{
	_rasterizer_debug_line = 0,
	_rasterizer_debug_triangle,
	_rasterizer_debug_string
};

/* ---------- forward declarations */

struct geometry_compression_info;
struct geometry_section;
struct structure_cluster;
struct structure_cluster_data;
union real_point3d;

/* ---------- prototypes */

void rasterizer_debug_begin(void);
void rasterizer_debug_end(void);
bool rasterizer_debug_get_cluster_vertex_position(structure_cluster const *cluster, structure_cluster_data const *cluster_data, long vertex_index, real_point3d *position);
void rasterizer_debug_line(real_point3d const *p0, real_point3d const *p1, real_argb_color const *color);
void rasterizer_debug_triangle(real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, real_argb_color const *color);
void rasterizer_debug_display_bitmap(char const *name);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_argb_color;
union real_point2d;
union real_rgb_color;
union real_vector3d;

long rasterizer_debug_new_primitive(long *count);
void rasterizer_debug_line_shaded(real_point3d const *p0, real_point3d const *p1, real_argb_color const *color0, real_argb_color const *color1);
void rasterizer_debug_triangle_shaded(real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, real_argb_color const *color0, real_argb_color const *color1, real_argb_color const *color2);
void rasterizer_debug_immediate_point(real_point3d const *p, real size, real_rgb_color const *color);
void rasterizer_debug_immediate_vector(real_point3d const *p, real_vector3d const *v, real size, real_rgb_color const *color);
bool rasterizer_debug_copy_vertices(void *, unsigned long, void *);
void rasterizer_debug_draw(void);
// does not compile yet: bool rasterizer_debug_get_cluster_vertex_normal(structure_cluster const *, structure_cluster_data const *, long, real_vector3d *);
// does not compile yet: bool rasterizer_debug_get_cluster_texture_coordinate(structure_cluster const *, structure_cluster_data const *, long, real_point2d *);
// does not compile yet: bool rasterizer_debug_get_cluster_lightmap_texture_coordinate(structure_cluster const *lightmap_section, structure_cluster_data const *lightmap_section_data, long vertex_index, real_point2d *texcoord);
// does not compile yet: bool rasterizer_debug_get_cluster_incident_radiosity(structure_cluster const *, structure_cluster_data const *, long, long *);
// does not compile yet: bool rasterizer_debug_get_cluster_fake_direct_illumination(structure_cluster const *, structure_cluster_data const *, long, unsigned long *);

#endif // __RASTERIZER_DEBUG_H__
