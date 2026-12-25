#ifndef __RASTERIZER_MODELS_H__
#define __RASTERIZER_MODELS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	k_maximum_regions_per_rasterizer_model = 16
};

/* ---------- types */

union real_point3d;
union real_vector3d;
struct s_model_skinning;
struct s_rasterizer_memory_cost;
struct s_rasterizer_model;
struct s_rasterizer_model_region;
struct s_render_submission_parameters;
struct s_rendered_model_info;

struct s_rasterizer_model_region
{
	byte unknown00[8];
};

struct s_rasterizer_model
{
	long render_model_index;
	real_matrix4x3 const *object_node_matrices;
	byte unknown08[2];
	byte level_of_detail;
	byte unknown0b;
	byte model_alpha;
	byte shadow_alpha;
	byte unknown0e[0x2A];
	byte region_section_indices[k_maximum_regions_per_rasterizer_model];
	s_rasterizer_model_region regions[k_maximum_regions_per_rasterizer_model];
	long skinning_memory_index;
	byte unknowncc[8];
	real diameter_in_pixels;
	long object_index;
};

/* ---------- prototypes/RASTERIZER_MODELS.CPP */

s_rasterizer_model_region *rasterizer_model_get_region(s_rasterizer_model *, long);
s_rasterizer_model_region const *rasterizer_model_get_region_const(s_rasterizer_model const *, long);
s_model_skinning *rasterizer_model_get_skinning(s_rasterizer_model const *);
void rasterizer_model_compute_cost(s_rendered_model_info const *, bool, s_rasterizer_memory_cost *);
void rasterizer_model_degrade_level_of_detail(s_rendered_model_info *);
bool rasterizer_model_process(s_render_submission_parameters const *, s_rendered_model_info const *, bool, s_rasterizer_model *);
void rasterizer_model_draw(s_rasterizer_model const *, long);
long rasterizer_model_compute_lightmap_index_from_object(long);
long get_real_vector3d_checksum(real_vector3d const *);
long get_real_point3d_checksum(real_point3d const *);

#endif // __RASTERIZER_MODELS_H__
