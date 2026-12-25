#ifndef __BSP2D_H__
#define __BSP2D_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* Child indices with the leaf flag are indices of surfaces. */
enum
{
	k_bsp2d_leaf_flag = FLAG(15),
	k_bsp2d_child_index_mask = MASK(15)
};

/* ---------- forward declarations */

struct bsp2d;
union real_point2d;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

long small_bsp2d_test_point_node_offset(bsp2d const *, real_point2d const *, long);
long small_bsp2d_test_point(bsp2d const *, real_point2d const *, long);
long large_bsp2d_test_point(bsp2d const *, real_point2d const *, long);

#endif // __BSP2D_H__
