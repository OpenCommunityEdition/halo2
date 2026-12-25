#ifndef __LIGHTNING_DEFINITIONS_H__
#define __LIGHTNING_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_MARKERS_PER_LIGHTNING = 16,
	MAXIMUM_LIGHTNING_MARKER_OCTAVES = 8
};

enum
{
	_lightning_marker_not_connected_to_next_marker_bit = 0,
	NUMBER_OF_LIGHTNING_MARKER_FLAGS
};

/* ---------- macros */

#define lightning_definition_get(index) ((struct lightning_definition *)tag_get(LIGHTNING_DEFINITION_TAG, index))

/* ---------- types */

struct lightning_marker_definition
{
	char attachment_marker[32];
	word flags;
	short type;
	short octaves_to_next_marker;
	word pad;
	long unused1[19];
	real_vector3d random_position_bounds;
	real random_jitter_offset;
	real thickness;
	real_argb_color tint;
	long unused2[19];
};

struct lightning_definition
{
	word flags;
	short count;
	long unused1[4];
	real near_fade_distance;
	real far_fade_distance;
	long unused2[4];
	short jitter_scale_source;
	short thickness_scale_source;
	short tint_modulation_source;
	short brightness_scale_source;
	tag_reference map;	// bitmap_group
	long unused3[21];
	tag_block markers;	// lightning_marker_definition
	tag_block shaders;	// shader_effect
	long unused4[22];
};

#endif // __LIGHTNING_DEFINITIONS_H__
