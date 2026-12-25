#ifndef __RASTERIZER_XBOX_TRANSPARENT_GEOMETRY_H__
#define __RASTERIZER_XBOX_TRANSPARENT_GEOMETRY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct geometry_part;
struct geometry_section;
struct geometry_section_info;
struct render_animation;
struct structure_cluster;
struct structure_cluster_data;

bool rasterizer_transparent_geometry_BAGEL_DOG(geometry_section const *, geometry_section_info const *, geometry_part const *, render_animation const *, long, long);
void rasterizer_transparent_geometry_TIMBITS(geometry_section const *, geometry_section_info const *, geometry_part const *, render_animation const *, long, long);
bool rasterizer_transparent_geometry_TACO_SALAD(geometry_section const *, geometry_section_info const *, geometry_part const *, render_animation const *, long, long);
bool rasterizer_structure_transparent_geometry_draw(structure_cluster const *, structure_cluster_data const *, long, long);

#endif // __RASTERIZER_XBOX_TRANSPARENT_GEOMETRY_H__
