#ifndef __RASTERIZER_DX9_SUBMIT_H__
#define __RASTERIZER_DX9_SUBMIT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/dx9/d3d9_interfaces.h"

/* ---------- prototypes */

/* rasterizer_dx9_submit.cpp */
bool rasterizer_submit_vertex_declaration(long vertex_declaration_index);
void rasterizer_submit_stream_and_declaration_flush(void);
bool rasterizer_submit_primitive_up(long type, unsigned long primitive_count, void const *vertex_data, unsigned long vertex_stride);
bool rasterizer_submit_render_target(void const *target, void const *z_stencil, bool tiled);
bool rasterizer_submit_texture(unsigned long stage, IDirect3DBaseTexture9 *texture);
void rasterizer_synchronize_textures(void);
void rasterizer_submit_refresh(void);
void rasterizer_submit_reset(void);

/* rasterizer_dx9_shader_submit_new.cpp */
void rasterizer_shader_submit_reset(void);

/* rasterizer_dx9_shader_submit.cpp */
void rasterizer_submit_renderstate(unsigned long state, unsigned long value);
unsigned long rasterizer_get_renderstate(unsigned long state);
void rasterizer_submit_stipple(real stipple_value);
void rasterizer_submit_sampler_state(unsigned long sampler_stage, unsigned long state, unsigned long value);
void rasterizer_shader_submit_refresh(void);
void rasterizer_shader_submit_initialize(void);

/* rasterizer_dx9_targets.cpp */
IDirect3DSurface9 *rasterizer_target_get_d3d_surface(long rasterizer_target);
IDirect3DSurface9 *rasterizer_target_get_d3d_surface_mipmap(long rasterizer_target, long mipmap_index);
bool rasterizer_target_get_resolution(long rasterizer_target, long *resolution_x, long *resolution_y);

#endif // __RASTERIZER_DX9_SUBMIT_H__
