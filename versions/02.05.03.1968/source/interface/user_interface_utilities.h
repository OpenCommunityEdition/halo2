#ifndef __USER_INTERFACE_UTILITIES_H__
#define __USER_INTERFACE_UTILITIES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface.h"
#include "math/color_math.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"
#include "text/font_group.h"

/* ---------- constants */

enum e_default_error_button
{
	_default_error_button_none = 0,
	_default_error_button_ok,
	_default_error_button_cancel,
	k_default_error_button_count
};

enum e_error_display_data_reason
{
	_error_display_data_reason_ok = 0,
	_error_display_data_reason_ok_cancel
};

/* ---------- forward declarations */

enum e_player_character_type;
struct bitmap_data;
struct rasterizer_dynamic_screen_geometry_parameters;
struct s_machine_identifier;
struct game_player_options;
union real_point2d;
union real_point3d;
union real_rectangle2d;
union rectangle2d;

/* ---------- types */

struct s_displayed_error
{
	e_ui_error error;
	short unknown4;
	c_enum<e_default_error_button, byte, _default_error_button_none, k_default_error_button_count> default_button;
	long string_list_index;
	string_id title;
	string_id message;
	string_id ok;
	string_id cancel;
	short screen_id;
};

/* ---------- prototypes */

void draw_bitmap(bitmap_data *, real_rectangle2d *, real_rectangle2d *, unsigned long, bool);
void draw_bitmap_in_rect_halo1(bitmap_data *bitmap, rectangle2d *rect, rectangle2d *bitmap_rect, rectangle2d *clip_rect, dword argb, rasterizer_dynamic_screen_geometry_parameters *multitexture_params, bool no_plasma_unused);
void frame_rectangle2d(rectangle2d const *rect, real z, real_argb_color const *color, rectangle2d const *viewport_bounds);
real_rectangle2d *user_interface_transform_real_rectangle2d(real_rectangle2d *rect, real z, rectangle2d const *viewport_bounds);
void draw_bitmap_with_animated_uvs(bitmap_data *, real_rectangle2d *, real_rectangle2d *, unsigned long, real_point2d *);
void user_interface_transform_real_point3d(real_point3d *point, rectangle2d const *viewport_bounds);
unsigned short const *user_interface_global_string_get(unsigned short);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void center_rectangle2d_horizontal(rectangle2d *a, rectangle2d const *b);
void center_rectangle2d_vertical(rectangle2d *a, rectangle2d const *b);
void center_rectangle2d(rectangle2d *a, rectangle2d const *b);
rectangle2d *user_interface_transform_rectangle2d(rectangle2d *rect, real z, rectangle2d const *viewport_bounds);
bitmap_data *user_interface_global_bitmap_get(short, short);

#endif // __USER_INTERFACE_UTILITIES_H__
