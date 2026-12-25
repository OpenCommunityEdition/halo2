#ifndef __DECORATOR_BRUSH_OPTIONS_H__
#define __DECORATOR_BRUSH_OPTIONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

/* What the mouse does in the game view. The original names are not known. */
enum e_decorator_paint_mode
{
	_decorator_paint_mode_none = 0,
	_decorator_paint_mode_projected_decals = 4
};

/* ---------- types */

/* What one button of the mouse does while decorators are painted. */
struct s_decorator_brush_options
{
	long brush_type;
	real inner_radius;
	real outer_radius;
	real painting_rate;
	real desired_density;
	real minimum_scale;
	real maximum_scale;
	real noise;
	real minimum_noise_scale;
	real maximum_noise_scale;
};

/* Which decorator is painted, and how. */
struct s_decorator_paint_options
{
	long mode;
	long decorator_set_index;
	long decorator_class_index;
	long decorator_permutation_index;
	unsigned long decal_flags;
	s_decorator_brush_options left_button_brush;
	s_decorator_brush_options right_button_brush;
};

/* ---------- prototypes */

bool decorator_placements_can_be_edited(void);
bool decorator_paint_option_can_be_displayed(tag_field const *field);

/* ---------- globals */

extern tag_field const g_decorator_paint_options_fields[];
extern s_decorator_paint_options g_decorator_paint_options;

#endif // __DECORATOR_BRUSH_OPTIONS_H__
