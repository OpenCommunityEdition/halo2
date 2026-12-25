#ifndef __RENDER_H__
#define __RENDER_H__
#pragma once

/* ---------- headers */

#include "rasterizer/xbox/rasterizer_xbox_autoexposure.h"
#include "render/render_cameras.h"
#include "math/real_math.h"
#include "render/render_screen_flash.h"
#include "scenario/scenario_fog.h"

/* ---------- constants */

enum
{
	_render_pass_all = 0,
	_render_pass_first,
	_render_pass_second
};

enum
{
	_render_frame_none = 0,
	_render_frame_pregame,
	_render_frame_blank,
	_render_frame_normal,
	_render_frame_screenshot,
	_render_frame_screenshot_page,
	_render_frame_screenshot_page_bloom,
	_render_frame_screenshot_page_no_bloom,
	NUMBER_OF_RENDER_FRAME_TYPES = 8
};

enum
{
	_render_window_type_player = 0,
	_render_window_type_console
};

enum
{
	_render_scene_type_untextured = 0,
	_render_scene_type_normal,
	_render_scene_type_ui,
	_render_scene_type_stencil_shadows = 4,
	_render_scene_type_debug_view
};

/* Which part of the depth range a scene covers when the depth of field needs two of them. */
enum
{
	_render_scene_depth_range_all = 0,
	_render_scene_depth_range_far,
	_render_scene_depth_range_near
};

enum
{
	MAXIMUM_PLAYER_WINDOWS = 4,
	MAXIMUM_CINEMATIC_SHADOWS = 16
};

/* ---------- forward declarations */

enum string_id;
struct bitmap_data;
union point2d;
union real_point3d;
union real_rgb_color;
union real_vector3d;

/* ---------- types */

/* What render_compute_split_screen_lod_parameters sets for the number of windows on the screen. */
struct render_split_screen_lod_parameters
{
	long maximum_level_of_detail;
	bool light_shadows_enabled;
	bool splitscreen_lights_only;
	bool draw_environment_maps;
	bool draw_overlays;
	bool draw_selfibloomination;
	bool draw_decorators;
	real object_screen_pixels_scale;
	real window_scale;
};

struct render_parameters
{
	render_camera camera;
	render_projection projection;
	long player_window_index;
	long user_index;
	long controller_index;
	long leaf_index;
	long camera_cluster_index;
	bool lost_camera;
	bool visible_sky_model;
	long visible_sky_index;
	render_fog fog;
	bool is_ui_view;
	unsigned long __render_light_flags;
	bool __render_light_flags_are_enabled;
	bool force_highest_level_of_detail;
	render_split_screen_lod_parameters split_screen_lod;
	real time_delta_since_tick_sec;
};

struct render_radiosity
{
	real_vector3d incident_radiosity_vector;
	pixel32 diffuse_color;
	pixel32 lightmap_color;
};

struct render_window
{
	long window_type;
	long player_window_index;
	long user_index;
	::render_camera render_camera;
	::render_camera rasterizer_camera;
	c_rasterizer_autoexposure_settings autoexposure_settings;
};

struct render_distant_light
{
	real_rgb_color color;
	real_vector3d direction;
};

struct render_animation
{
	real_rgb_color const *colors;
	real const *values;
};

/* What an object is lit with. */
struct render_lighting
{
	real_rgb_color ambient_color;
	real_vector3d shadow_vector;
	real radiosity_accuracy;
	real shadow_opacity;
	render_distant_light distant_lights[2];
	short cinematic_light_index;
	word pad;
};

struct s_render_cinematic_shadow
{
	long object_index;
	string_id marker_id;
	real radius;
};

struct render_globals
{
	long frame_type;
	long frame_index;
	long view_index;
	long scene_index;
	long player_window_count;
	long player_window_index;

	/* where the camera of each window was last inside of the structure */
	long camera_cluster_indices[MAXIMUM_PLAYER_WINDOWS];
	long camera_leaf_indices[MAXIMUM_PLAYER_WINDOWS];

	s_render_cinematic_shadow cinematic_shadows[MAXIMUM_CINEMATIC_SHADOWS];
	long cinematic_shadow_count;
};

struct s_render_fullscreen_text_context
{
	char const *text;
	real_rgb_color const *text_color;
	real_rgb_color const *shadow_color;
};

/* ---------- prototypes */

void render_initialize(void);
void render_initialize_for_new_map(void);
void render_dispose_from_old_map(void);
void render_dispose(void);
bool render_structure_find_camera(render_camera const *camera, long *out_cluster_index, long *out_leaf_index);
void render_scene(long, bool, bool, bool, long, real);
void render_effects(bool enable);
void render_frame_present(bitmap_data *screenshot_bitmap);
void render_scene_geometry(long, long);
void render_frame(long frame_type, long window_count, long player_window_count, render_window const *player_window_arrangement, real windows);
void render_frame_pregame(render_window const *window);
void render_blank_frame(char const *, real_rgb_color const *, real_rgb_color const *, real_rgb_color const *, long, long);

/* ---------- globals */

extern render_parameters render;
extern long global_profile_lights_total;
extern long global_profile_lights_active;
extern long global_profile_objects_lit;
extern long global_profile_objects_shadow_casting;
extern bool render_environment_enabled;
extern bool render_objects_enabled;
extern bool render_instanced_geometry_enabled;
extern struct render_globals render_globals;
extern bool render_colonies_enabled;
extern bool render_particle_systems_enabled;
extern bool render_contrails_enabled;
extern bool render_sky_enabled;
extern bool render_fog_enabled;
extern bool render_patchy_fog_enabled;
extern bool render_lens_flares_enabled;
extern bool render_decals_enabled;
extern bool render_particles_enabled;
extern bool render_weather_particle_systems_enabled;
extern bool render_old_dof;
extern bool render_disable_screen_effects_not_first_person;
extern bool shader_submit_record_globals_active;
extern bool shader_submit_record_globals_active_verbose;
extern real g_shader_and_mipmap_lod_scale;

#endif // __RENDER_H__
