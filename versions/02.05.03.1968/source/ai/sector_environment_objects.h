#ifndef __SECTOR_ENVIRONMENT_OBJECTS_H__
#define __SECTOR_ENVIRONMENT_OBJECTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "scenario/scenario.h"

/* ---------- forward declarations */

struct pathfinding_data;

/* ---------- prototypes */

bool console_intersect_sectors(long sector_index0, long sector_index1);
#ifdef TAG_BUILD
bool generate_sectors_from_environment_objects(scenario *scenario, short structure_bsp_index);
bool generate_intersection_links(scenario *scenario, short structure_bsp_index);
void mark_interior_sectors(void);
void environment_objects_fix_sector_indices(pathfinding_data *pf_data, long *sector_indices);
void test_link(pathfinding_data *pf_data, long link_index);
#endif

#endif // __SECTOR_ENVIRONMENT_OBJECTS_H__
