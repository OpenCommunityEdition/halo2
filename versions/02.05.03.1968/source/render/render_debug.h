#ifndef __RENDER_DEBUG_H__
#define __RENDER_DEBUG_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"

/* ---------- forward declarations */

union real_argb_color;
union real_point3d;
union real_rectangle3d;
union real_vector3d;
struct real_matrix4x3;
struct collision_result;
struct real_matrix3x3;
struct real_plane3d;
union real_point2d;
struct real_quaternion;
union real_rectangle2d;
union real_vector2d;

/* ---------- prototypes */

void render_debug_initialize(void);
void render_debug_begin(void);
void render_debug_end(void);
void render_debug_group_begin(real_point3d const *centroid);
void render_debug_group_end(void);
real_argb_color const *render_debug_random_color(real_argb_color *color);
void render_debug_line_shaded(real_point3d const *, real_point3d const *, real_argb_color const *, real_argb_color const *);
void render_debug_triangle_outline(real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void render_debug_quadrilateral(real_point3d const *, real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void render_debug_triangle(real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void render_debug_line(real_point3d const *, real_point3d const *, real_argb_color const *);
void render_debug_vector(real_point3d const *, real_vector3d const *, real, real_argb_color const *);
real_argb_color const *render_debug_unique_color(long index, real_argb_color *color);
void render_debug_spray(void (*collision_proc)(collision_result *, void *), long collision_flags, long x_count, long y_count, void *context);
void render_debug_polygon(real_point3d const *points, long point_count, real_argb_color const *color);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void render_debug_vertex(real_point3d const *, real, real_argb_color const *);
void render_debug_quadrilateral_outline(real_point3d const *, real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void render_debug_polygon_outline(real_point3d const *, long, real_argb_color const *);
void render_debug_comment(char const *, real_point3d const *, real_argb_color const *);

#endif // __RENDER_DEBUG_H__
