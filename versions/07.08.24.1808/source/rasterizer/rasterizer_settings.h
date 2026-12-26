#ifndef __RASTERIZER_SETTINGS_H__
#define __RASTERIZER_SETTINGS_H__
#pragma once

/* The video settings of the Windows version. Only the names that assertions show are the program's own: g_video_settings, g_resolution_modes_count, g_supported_resolutions and
_rasterizer_settings_display_mode_windowed. */

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	_rasterizer_settings_display_mode_fullscreen = 0,
	_rasterizer_settings_display_mode_windowed,
	_rasterizer_settings_display_mode_borderless,
	k_rasterizer_settings_display_mode_count
};

enum
{
	_rasterizer_settings_aspect_ratio_4_by_3 = 0,
	_rasterizer_settings_aspect_ratio_16_by_9,
	_rasterizer_settings_aspect_ratio_16_by_10,
	k_rasterizer_settings_aspect_ratio_count
};

/* ---------- types */

/* What the computer can do, as far as the settings depend on it. The tools never set it. */
struct s_system_capabilities
{
	long hardware_vertex_processing;
	byte unknown4[0x4]; /* 0x04 */
	unsigned long video_memory_size;
	long unknownC; /* 0x0C */
	byte unknown10[0x4]; /* 0x10 */
	long unknown14; /* 0x14 */
	long unknown18; /* 0x18 */
	byte unknown1C[0x4]; /* 0x1C */
	double performance_rating;
};

/* ---------- prototypes */

void rasterizer_settings_restore_defaults(void);
void rasterizer_settings_initialize(bool borderless);
void rasterizer_settings_dispose(void);
void rasterizer_settings_update_bounds(void);

long rasterizer_settings_get_display_mode(void);
long rasterizer_settings_get_aspect_ratio(void);
long rasterizer_settings_get_resolution(void);
long rasterizer_settings_get_brightness(void);
long rasterizer_settings_get_gamma(void);
long rasterizer_settings_get_antialiasing(void);
long rasterizer_settings_get_hud_size(void);
long rasterizer_settings_get_safe_area(void);
long rasterizer_settings_get_resolution_count(void);
long rasterizer_settings_get_resolution_width(long index);
long rasterizer_settings_get_resolution_height(long index);
long rasterizer_settings_get_screen_height(void);
long rasterizer_settings_get_screen_width(void);
long rasterizer_settings_get_screen_aspect_ratio(void);
long rasterizer_settings_get_resolution_refresh_rate(unsigned long resolution_index, unsigned long refresh_rate_index);
long rasterizer_settings_get_resolution_refresh_rate_count(unsigned long resolution_index);
long rasterizer_settings_get_level_of_detail(void);
long rasterizer_settings_get_refresh_rate(void);

void rasterizer_settings_set_display_mode(long const *value);
void rasterizer_settings_set_aspect_ratio(long const *value);
void rasterizer_settings_set_resolution(long const *value);
void rasterizer_settings_set_screen_size(long width, long height);
void rasterizer_settings_set_brightness(long const *value);
void rasterizer_settings_set_gamma(long const *value);
void rasterizer_settings_set_antialiasing(long const *value);
void rasterizer_settings_set_hud_size(long const *value);
void rasterizer_settings_set_safe_area(long const *value);
void rasterizer_settings_set_screen_width(long const *value);
void rasterizer_settings_set_screen_height(long const *value);
void rasterizer_settings_set_refresh_rate(long const *value);
void rasterizer_settings_set_level_of_detail(long const *value);
void rasterizer_settings_set_editor_screen_size(long width, long height);
void rasterizer_settings_apply(bool force, bool unused);

/* ---------- globals */

extern s_system_capabilities g_system_capabilities;

#endif // __RASTERIZER_SETTINGS_H__
