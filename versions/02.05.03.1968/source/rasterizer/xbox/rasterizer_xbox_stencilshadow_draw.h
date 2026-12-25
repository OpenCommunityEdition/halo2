#ifndef __RASTERIZER_XBOX_STENCILSHADOW_DRAW_H__
#define __RASTERIZER_XBOX_STENCILSHADOW_DRAW_H__
#pragma once

/* ---------- types */

struct render_model_section;
struct structure_cluster;
struct structure_cluster_data;

/* ---------- prototypes/RASTERIZER_XBOX_STENCILSHADOW_DRAW.CPP */

void rasterizer_xbox_stencilshadow_draw_initialize(void);
bool rasterizer_render_model_draw_shadow_caps(unsigned short *, unsigned short, unsigned short *, unsigned short, render_model_section const *, void const *);
bool rasterizer_render_model_draw_stitches(unsigned short *, unsigned short, render_model_section const *, void const *, bool);
bool rasterizer_cluster_draw_shadow_caps(structure_cluster const *, structure_cluster_data const *, unsigned short *, unsigned short);
bool rasterizer_cluster_draw_stitches(structure_cluster const *, structure_cluster_data const *, unsigned short *, unsigned short, unsigned short *, unsigned short);
void rasterizer_draw_environment_shadows(void);
void rasterizer_xbox_stencilshadow_set_shadow_pixel_shader(void);
void rasterizer_xbox_stencilshadow_do_screenspace_effects(void);

#endif // __RASTERIZER_XBOX_STENCILSHADOW_DRAW_H__
