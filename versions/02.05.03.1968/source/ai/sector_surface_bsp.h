#ifndef __SECTOR_SURFACE_BSP_H__
#define __SECTOR_SURFACE_BSP_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math_types.h"
#include "memory/array.h"

/* ---------- forward declarations */

struct pathfinding_data;

/* ---------- types */

/* a node of the 2d bsps of the surfaces, while pathfinding data are generated */
struct bsp2d_node_constructor
{
	byte unknown0[0x1C];
};

/* ---------- prototypes */

bool sector_generate_bsp2ds(pathfinding_data *pf_data, long *vertex_indices, bool verbose);

/* ---------- globals */

extern dynamic_array bsp2d_node_array;
extern long *sector_valid_flags;

#endif // __SECTOR_SURFACE_BSP_H__
