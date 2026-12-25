#ifndef __STRUCTURES_H__
#define __STRUCTURES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- types */

/* The triangle a collision hit, for sampling its lightmap: of a cluster, an instance or an object, whose index is set.
   s and t are the position in the triangle. */
struct geometry_lightmap_lookup
{
	long cluster_index;
	long instance_index;
	long object_index;
	long render_model_index;
	long collision_model_index;
	long section_index;
	long lightmap_group_index;
	long region_index;
	long part_index;
	long strip_index;
	long triangle_index;
	long node_index;
	real s;
	real t;
};

/* ---------- forward declarations */

struct cluster_portal;
struct collision_result;
union real_point3d;
union real_rgb_color;
union real_vector3d;
struct structure_bsp;

/* ---------- prototypes */

void structures_initialize(void);
void structures_initialize_for_new_map(void);
void structures_dispose_from_old_map(void);
void structures_dispose(void);
bool sphere_intersects_cluster_portal(structure_bsp *structure, short portal_index, real_point3d const *point, real radius);
short structure_clusters_in_sphere(short cluster_index, real_point3d const *position, real radius, short maximum_count, short *intersected_indices);
short structure_clusters_in_cone(short position_cluster_index, real_point3d const *position, real_vector3d const *direction, real distance, real sine, real cosine, short maximum_cluster_count, short *cluster_indices);
void structure_cluster_marker_begin(void);
bool structure_cluster_unmarked(short cluster_index);
bool structure_cluster_mark(short cluster_index);
void structure_cluster_marker_end(void);
bool structure_render_surface_from_point_and_leaf(real_point3d const *, long, long, long *, long *, long *, long *, long *, real *, real *);
bool structure_test_vector(real_point3d const *, real_vector3d const *, real_point3d *, bool, long *, long *, long *, long *, long *, real *, real *);
bool structure_get_sky(long, long *);
void render_debug_fog_planes(void);

/* ---------- globals */

extern bool debug_fog_planes;
extern bool debug_structure_sampling;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct render_fog;

long structure_get_planar_fog_definition_index(structure_bsp const *structure, short cluster_index, bool get_fog_from_sky);
void structure_get_planar_fog(short cluster_index, render_fog *fog);

#endif // __STRUCTURES_H__
