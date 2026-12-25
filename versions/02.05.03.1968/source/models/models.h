#ifndef __MODELS_H__
#define __MODELS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum string_id;
struct real_matrix4x3;
struct real_orientation;
union real_point3d;
union real_vector3d;
struct render_model_definition;

/* ---------- types */

/* What an object keeps about each region of its model. */
struct object_region_information
{
	char variant_permutation_index;
	char region_state;
	byte region_state_properties;
	byte pad03;
	long looping_effect_index;
};

/* ---------- prototypes */

long model_find_variant_by_name(long model_index, string_id variant_name);
long model_find_region_by_name(long model_index, string_id region_name);
long model_find_permutation_by_name(long model_index, long region_index, string_id permutation_name);
void model_set_region_permutation_direct(long model_index, long region_index, long permutation_index, char *region_permutation_indices, char *region_information);
void model_select_initial_permutation(long, long, char *, char *);
void model_adjust_node_matrices_children_recursive(render_model_definition const *, real_matrix4x3 const *, long, real_matrix4x3 *);
void model_get_node_orientations(render_model_definition const *model, real_orientation *node_orientations);
void model_node_matrices_from_orientations(render_model_definition const *model, real_matrix4x3 *node_matrices, real_orientation const *node_orientations, real_point3d const *origin, real_vector3d const *forward, real_vector3d const *up);
real_matrix4x3 const *model_get_default_inverse_matrix(render_model_definition const *render_model, long node_index);
long model_find_node(long model_index, string_id name);
long model_find_node(long model_index, char const *name);
long model_find_node_from_list(long model_index, char const **names);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

bool model_set_state(long, long, long, long, char *, char *);
void model_get_node_matrices(render_model_definition const *model, real_matrix4x3 *node_matrices, real_point3d const *origin, real_vector3d const *forward, real_vector3d const *up);

#endif // __MODELS_H__
