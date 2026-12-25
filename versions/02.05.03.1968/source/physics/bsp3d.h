#ifndef __BSP3D_H__
#define __BSP3D_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "physics/collision_bsp_definitions.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_BSP3D_DEPTH = 128
};

/* Child indices with the leaf flag are indices of leaves. */
enum
{
	k_small_bsp3d_leaf_flag = FLAG(15),
	k_small_bsp3d_child_index_mask = MASK(15),
	k_large_bsp3d_leaf_flag = FLAG(31),
	k_large_bsp3d_child_index_mask = MASK(31)
};

/* A plane designator is the index of a plane and this flag for its back side. */
enum
{
	k_bsp3d_plane_designator_back_flag = FLAG(15),
	k_bsp3d_plane_designator_index_mask = MASK(15)
};

/* bsp3d_plane_test_point */
enum
{
	_bsp3d_plane_test_back = 0,
	_bsp3d_plane_test_front,
	_bsp3d_plane_test_on
};

/* ---------- forward declarations */

struct bsp3d;

/* ---------- prototypes */

long small_bsp3d_test_point(bsp3d const *bsp, long node_index, real_point3d const *point);
long large_bsp3d_test_point(bsp3d const *bsp, long node_index, real_point3d const *point);
long small_bsp3d_clip_line_to_leaves(bsp3d const *bsp, long node_index, real_point3d const *p0, real_point3d const *p1, void (*handler)(real_point3d const *, real_point3d const *, long, void *), void *user_data);
long large_bsp3d_clip_line_to_leaves(bsp3d const *bsp, long node_index, real_point3d const *p0, real_point3d const *p1, void (*handler)(real_point3d const *, real_point3d const *, long, void *), void *user_data);
long small_bsp3d_clip_polygon_to_leaves(bsp3d const *bsp, long root_node_index, real_point3d const *vertices, short vertex_count, real epsilon, void (*handler)(real_point3d const *, short, long, long, void *), void *user_data);
long large_bsp3d_clip_polygon_to_leaves(bsp3d const *bsp, long root_node_index, real_point3d const *vertices, short vertex_count, real epsilon, void (*handler)(real_point3d const *, short, long, long, void *), void *user_data);

/* ---------- inline code */

inline real_plane3d *small_bsp3d_get_plane_from_designator(bsp3d const *bsp, long plane_designator, real_plane3d *result)
{
	real_plane3d *plane = TAG_BLOCK_GET_ELEMENT(&bsp->planes, plane_designator & k_bsp3d_plane_designator_index_mask, real_plane3d);

	if (plane_designator & k_bsp3d_plane_designator_back_flag)
	{
		plane3d_negate(plane, result);
	}
	else
	{
		*result = *plane;
	}

	return result;
}

#endif // __BSP3D_H__
