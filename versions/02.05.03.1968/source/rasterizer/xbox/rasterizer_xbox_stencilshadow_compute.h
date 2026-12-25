#ifndef __RASTERIZER_XBOX_STENCILSHADOW_COMPUTE_H__
#define __RASTERIZER_XBOX_STENCILSHADOW_COMPUTE_H__
#pragma once

/* ---------- types */

struct rasterizer_light;
struct s_rasterizer_model;

/* ---------- prototypes/RASTERIZER_XBOX_STENCILSHADOW_COMPUTE.CPP */

void rasterizer_stencilshadow_isq_cluster_shadow_draw(rasterizer_light const *, long, long const *, unsigned long const *, unsigned long const *, long *, long, long *, unsigned long *, unsigned long *, unsigned long *);
void rasterizer_stencilshadow_shadows_model_section_draw(void);
void rasterizer_stencilshadow_isq_object_do_skinning_work(long, long);
void rasterizer_stencilshadow_isq_object_do_skinning_work(s_rasterizer_model *);

#endif // __RASTERIZER_XBOX_STENCILSHADOW_COMPUTE_H__
