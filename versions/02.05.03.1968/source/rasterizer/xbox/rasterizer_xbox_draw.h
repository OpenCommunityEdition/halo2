#ifndef __RASTERIZER_XBOX_DRAW_H__
#define __RASTERIZER_XBOX_DRAW_H__
#pragma once

/* ---------- types */

struct render_model_definition;

/* ---------- prototypes/RASTERIZER_XBOX_DRAW.CPP */

void rasterizer_pass_begin(long);
void rasterizer_environment_draw(long);
bool rasterizer_model_begin(render_model_definition const *parameters, bool do_not_change_z_stencil_states);
void rasterizer_model_section_draw(long, long);
void rasterizer_model_end(void);
void rasterizer_pass_end(void);
bool rasterizer_pass_needs_geometry(void);

#endif // __RASTERIZER_XBOX_DRAW_H__
