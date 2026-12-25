#ifndef __LIGHTMAPS_UTIL_H__
#define __LIGHTMAPS_UTIL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- types */

/* A line in space: the side on which another line passes it is the sign of a product. */
struct s_plucker_coordinates
{
	real elements[6];
};

/* ---------- prototypes */

void plucker_coordinates_from_points(real_point3d const *v0, real_point3d const *v1, s_plucker_coordinates *plucker_coordinates);

/* true if a marker in the structure takes the cluster out of the lightmaps */
bool lightmap_cluster_is_culled(long cluster_index);
bool lightmap_cluster_is_unlit(long cluster_index);

#endif // __LIGHTMAPS_UTIL_H__
