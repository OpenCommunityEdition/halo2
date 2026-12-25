#ifndef __RASTERIZER_MODELS_H__
#define __RASTERIZER_MODELS_H__
#pragma once

/* ---------- types */

union real_point3d;
union real_vector3d;
struct s_model_skinning;
struct s_rasterizer_memory_cost;
struct s_rasterizer_model;
struct s_rasterizer_model_region;
struct s_render_submission_parameters;
struct s_rendered_model_info;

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
