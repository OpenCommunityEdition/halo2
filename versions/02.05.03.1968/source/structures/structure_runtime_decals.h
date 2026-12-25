#ifndef __STRUCTURE_RUNTIME_DECALS_H__
#define __STRUCTURE_RUNTIME_DECALS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void structure_decals_initialize(void);
void structure_decals_dispose(void);
void structure_decals_initialize_for_new_map(void);
void structure_decals_dispose_from_old_map(void);
void structure_decals_initialize_for_new_structure_bsp(void);
void structure_decals_dispose_from_old_structure_bsp(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void structure_decals_update(unsigned long *old_combined_pvs, unsigned long *new_combined_pvs, short cluster_count);

#endif // __STRUCTURE_RUNTIME_DECALS_H__
