#ifndef __RASTERIZER_XBOX_SHADER_SUBMIT_H__
#define __RASTERIZER_XBOX_SHADER_SUBMIT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* indices into the global_vertex_shaders of the rasterizer globals */
enum e_rasterizer_global_vertex_shader
{
	_rasterizer_global_vertex_shader_convolution = 1,
	_rasterizer_global_vertex_shader_debug,
	_rasterizer_global_vertex_shader_decal,
	_rasterizer_global_vertex_shader_effect,
	_rasterizer_global_vertex_shader_particle_camera_facing,
	_rasterizer_global_vertex_shader_particle_direction_facing,
	_rasterizer_global_vertex_shader_particle_drawprim,
	_rasterizer_global_vertex_shader_particle_axis_aligned,
	_rasterizer_global_vertex_shader_dynamic_reflect_copy,
	_rasterizer_global_vertex_shader_lens_flare,
	_rasterizer_global_vertex_shader_fog_screen,
	_rasterizer_global_vertex_shader_screen,
	_rasterizer_global_vertex_shader_screen2,
	_rasterizer_global_vertex_shader_dynamic_screen,
	_rasterizer_global_vertex_shader_light_volume_fuzzy = 16,
	_rasterizer_global_vertex_shader_hud = 20,
	_rasterizer_global_vertex_shader_weather_plates,
	_rasterizer_global_vertex_shader_weather_particles,
	_rasterizer_global_vertex_shader_simple_shadow
};

/* ---------- prototypes */

void rasterizer_shader_submit_initialize(void);
void rasterizer_submit_renderstate(unsigned long state, unsigned long value);
void rasterizer_submit_texture_stage_state(unsigned long texture_stage, unsigned long state, unsigned long value);
void rasterizer_submit_stream_and_declaration_flush(void);
void rasterizer_submit_stipple(real stipple_value);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct XBOX_D3DPixelShaderDef;
struct geometry_section;
struct geometry_section_info;
struct rasterizer_vertex_buffer;
struct s_shader_setup_data;
struct s_shader_setup_ps_constant;
struct s_shader_setup_texture;
struct structure_lightmap_section;

void rasterizer_shader_override_texture_cached_state(long, long, long);
void rasterizer_shader_set_default_texture(long, long, long);
void rasterizer_shader_set_texture(long, s_shader_setup_texture const *);
void rasterizer_shader_set_texture_stage_usage(long, long);
void rasterizer_shader_set_texture_stage_state(long, long, unsigned long);
void rasterizer_shader_submit(s_shader_setup_data const *);
void rasterizer_shader_set_render_state(long, unsigned long);
void rasterizer_shader_set_pixel_shader(long, XBOX_D3DPixelShaderDef const *, long, s_shader_setup_ps_constant const *);
void rasterizer_shader_submit_set_to_default_state(void);
void rasterizer_shader_program_frontend(long, long, long, geometry_section_info const *, geometry_section const *, rasterizer_vertex_buffer const *, structure_lightmap_section *);

#endif // __RASTERIZER_XBOX_SHADER_SUBMIT_H__
