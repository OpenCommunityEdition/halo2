#ifndef __OLD_RENDER_DEBUG_H__
#define __OLD_RENDER_DEBUG_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

/* ---------- globals */

extern bool debug_structure_automatic;
extern bool debug_instanced_geometry_bounding_spheres;
extern bool debug_instanced_geometry_names;
extern long debug_leaf0_index;
extern long debug_leaf1_index;
extern long debug_leaf_connection_index;
extern long debug_cluster_index;
extern bool debug_vector_palette;
extern bool debug_permanent_decals;
extern bool debug_input;
extern bool debug_bsp;
extern bool debug_structure_surface_references;
extern bool debug_instanced_geometry_collision_geometry;
extern bool debug_instanced_geometry_vertex_counts;
extern bool debug_instanced_geometry;
extern bool debug_structure;
extern bool debug_player;
extern bool debug_tangent_space;
extern bool debug_camera;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_argb_color;
struct real_matrix4x3;
struct real_plane3d;
union real_point2d;
union real_point3d;
struct real_quaternion;
union real_rectangle2d;
union real_rectangle3d;
union real_vector2d;
union real_vector3d;
struct structure_cluster;
struct structure_cluster_data;

void OLD_render_debug_point2d(bool, real_plane3d const *, short, bool, real_point2d const *, real, real_argb_color const *, real);
void OLD_render_debug_line2d(bool, real_plane3d const *, short, bool, real_point2d const *, real_point2d const *, real_argb_color const *, real);
void OLD_render_debug_vector2d(bool, real_plane3d const *, short, bool, real_point2d const *, real_vector2d const *, real, real_argb_color const *, real);
void OLD_render_debug_circle(bool, real_plane3d const *, short, bool, real_point2d const *, real, real_argb_color const *, real);
void OLD_render_debug_point(bool, real_point3d const *, real, real_argb_color const *);
void OLD_render_debug_line(bool, real_point3d const *, real_point3d const *, real_argb_color const *);
void OLD_render_debug_line_shaded(bool, real_point3d const *, real_point3d const *, real_argb_color const *, real_argb_color const *);
void OLD_render_debug_line_unclipped(bool, real_point3d const *, real_point3d const *, real_argb_color const *);
void OLD_render_debug_vector(bool, real_point3d const *, real_vector3d const *, real, real_argb_color const *);
void OLD_render_debug_tick(bool, real_point3d const *, real_vector3d const *, real, real_argb_color const *);
void OLD_render_debug_line_offset(bool, real_point3d const *, real_point3d const *, real_argb_color const *, real);
void OLD_render_debug_vectors(bool, real_point3d const *, real_vector3d const *, real_vector3d const *, real);
void OLD_render_debug_quaternion(bool, real_point3d const *, real_quaternion const *, real);
void OLD_render_debug_matrix(bool, real_matrix4x3 const *, real);
void OLD_render_debug_triangle(bool, real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void OLD_render_debug_quadrilateral(bool, real_point3d const *, real_point3d const *, real_point3d const *, real_point3d const *, real_argb_color const *);
void OLD_render_debug_sphere(bool, real_point3d const *, real, real_argb_color const *);
void OLD_render_debug_cylinder(bool, real_point3d const *, real_vector3d const *, real, real_argb_color const *);
void OLD_render_debug_pill(bool, real_point3d const *, real_vector3d const *, real, real_argb_color const *);
void OLD_render_debug_box2d_outline(bool, real_rectangle2d const *, real_argb_color const *);
void OLD_render_debug_box(bool, real_rectangle3d const *, real_argb_color const *);
void OLD_render_debug_box_oriented(bool, real_rectangle3d const *, real_matrix4x3 const *, real_argb_color const *);
void OLD_render_debug_box_outline(bool, real_rectangle3d const *, real_argb_color const *);
void OLD_render_debug_box_outline_oriented(bool, real_rectangle3d const *, real_matrix4x3 const *, real_argb_color const *);
void OLD_render_debug_box_outline_unclipped(bool, real_rectangle3d const *, real_argb_color const *);
void OLD_render_debug_polygon(real_point3d const *, short, real_argb_color const *);
void OLD_render_debug_polygon_edges(real_point3d const *, short, real_argb_color const *);
void OLD_render_debug_k_graph(real_point3d const *, short, real_argb_color const *);
void OLD_render_debug_string(char const *);
void OLD_render_debug_string_at_point(real_point3d const *, char const *, real_argb_color const *);
void render_debug(void);
void render_debug_draw_subcluster(structure_cluster const *, structure_cluster_data const *, long, real_argb_color const *, bool);

#endif // __OLD_RENDER_DEBUG_H__
