#ifndef __RENDER_MODELS_H__
#define __RENDER_MODELS_H__
#pragma once

#include "tag_files/string_ids.h"
#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- forward declarations */

enum string_id;

/* ---------- types */

/* node_matrix places the marker relative to its node, matrix in the world. */
struct object_marker
{
	short node_index;
	real_matrix4x3 node_matrix;
	real_matrix4x3 matrix;
	real radius;
};

/* ---------- prototypes */

bool render_model_check_shadow_manifold_by_section_pair(long render_model_index, long lower_section_index, long upper_section_index);
bool render_model_check_shadow_manifold(long render_model_index, char const *region_permutation_indices);

/* ---------- globals */

extern bool debug_render_model_no_geometry;
extern bool debug_render_model_markers;
extern bool debug_render_model_all_costs;
extern bool debug_render_model_geometry_usage;
extern bool debug_render_model_texture_usage;
extern bool debug_render_model_collision_surface_counts;
extern bool debug_render_model_collision_vertex_counts;
extern bool debug_render_model_triangle_counts;
extern bool debug_render_model_vertex_counts;
extern bool debug_render_model_point_counts;
extern bool debug_render_model_nodes_old;
extern bool debug_render_model_nodes;
extern bool debug_render_model_names;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct real_matrix4x3;

long render_model_find_marker_group_by_string(long, char const *);
long render_model_find_marker_group_by_string_id(long, string_id);
long render_model_get_markers_by_string(long, char const *, char const *, long const *, long, real_matrix4x3 const *, bool, object_marker *, long);
long render_model_get_markers_by_string_id(long, string_id, char const *, long const *, long, real_matrix4x3 const *, bool, object_marker *, long);

#endif // __RENDER_MODELS_H__
