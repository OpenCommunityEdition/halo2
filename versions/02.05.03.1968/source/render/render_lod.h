#ifndef __RENDER_LOD_H__
#define __RENDER_LOD_H__
#pragma once

/* ---------- types */

struct s_rasterizer_model;
struct s_render_submission_parameters;
struct s_rendered_model_storage;

/* ---------- prototypes/RENDER_LOD.CPP */

void render_lod_initialize(void);
void render_lod_frame_begin(long);
void render_lod_frame_end(void);
void render_lod_player_window_begin(long);
void render_lod_player_window_end(void);
void render_lod_view_begin(void);
void render_lod_view_end(void);
void render_lod_visible_models_begin(void);
void render_lod_visible_models_end(void);
void render_lod_lit_models_begin(void);
void render_lod_lit_models_end(void);
void render_lod_submit_model(void (*)(long, unsigned long, s_render_submission_parameters *), long, unsigned long);
void rendered_model_storage_initialize(s_rendered_model_storage *);
long rendered_models_draw(long);
s_rasterizer_model *rendered_model_get_rasterizer_model(long);
bool render_lod_distances_valid(real const *max_distances);
void render_lod_set_default_distances(real *);
long render_lod_rendered_models_iterate(long, void (*)(long, long));
void render_lod_profile_display(char *);

#endif // __RENDER_LOD_H__
