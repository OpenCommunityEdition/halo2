#ifndef __EDITOR_COLLISION_PLANES_H__
#define __EDITOR_COLLISION_PLANES_H__
#pragma once

/* ---------- headers */

#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	_editor_collision_plane_disabled_bit = 0
};

/* ---------- structures */

/* A horizontal plane of the editor on which objects can be placed where the map has no surface. */
struct s_editor_collision_plane
{
	byte flags;
	real height;
};

/* ---------- globals */

extern tag_block editor_collision_planes;

#endif // __EDITOR_COLLISION_PLANES_H__
