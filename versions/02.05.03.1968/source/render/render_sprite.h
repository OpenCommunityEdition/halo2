#ifndef __RENDER_SPRITE_H__
#define __RENDER_SPRITE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	_build_sprites_screen_space_bit = 0,
	NUMBER_OF_BUILD_SPRITES_FLAGS
};

enum
{
	_build_sprite_viewer_space_bit = 0,
	_build_sprite_u_mirror_bit,
	_build_sprite_v_mirror_bit,
	NUMBER_OF_BUILD_SPRITE_FLAGS
};

enum
{
	_build_sprite_rotational_viewer_space_bit = 0,
	_build_sprite_rotational_sideways_rotation_animates_bit,
	NUMBER_OF_BUILD_SPRITE_ROTATIONAL_FLAGS
};

enum
{
	_build_sprite_normal = 0,
	_build_sprite_parallel,
	_build_sprite_perpendicular,
	NUMBER_OF_BUILD_SPRITE_ORIENTATIONS
};

/* ---------- forward declarations */

struct bitmap_data;
struct shader_effect;
union real_argb_color;

/* ---------- types */

struct build_sprite_group
{
	void *vertices;
	short sprite_count;
	word pad;
	bitmap_data *bitmap;
};

struct build_sprite_data
{
	long bitmap_group_index;
	short maximum_sprite_count;
	shader_effect const *shader;
	short sprite_count;
	unsigned long flags;
	real_point3d centroid;
	short group_count;
	build_sprite_group groups[8];
};

/* ---------- prototypes/RENDER_SPRITE.CPP */

void build_sprite_prepare_for_window(void);
void build_sprites_submission_begin(build_sprite_data *);
void build_sprites_begin(build_sprite_data *data, short maximum_sprite_count, long bitmap_group_index, shader_effect const *shader, unsigned long flags);
void build_sprites_end(build_sprite_data *data);
bool build_sprites_submission_get_done(build_sprite_data *);
void build_sprite(build_sprite_data *data, short mode, short sequence_index, short sprite_index, real_point3d const *untransformed_origin, real_vector3d const *untransformed_direction, real rotation, real scale, real_argb_color const *color, real fade, unsigned long flags);
real build_sprite_compute_vertex_fade(short fade_mode, real_point3d const *viewer_point, real_vector3d const *viewer_normal);
void build_sprite_rotational(build_sprite_data *data, unsigned long flags, short first_sequence_index, short sprite_index, real_point3d const *untransformed_origin, real_vector3d const *untransformed_axis_of_rotation, real rotation, real scale, real_argb_color const *color, real fade);

#endif // __RENDER_SPRITE_H__
