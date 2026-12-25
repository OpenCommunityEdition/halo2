#ifndef __LIGHTMAP_DATUM_H__
#define __LIGHTMAP_DATUM_H__
#pragma once

/* ---------- types */

class c_world_proxy;
struct geometry_section;
struct real_matrix4x3;
struct tag_block;

/* ---------- prototypes */

void add_structure_to_world_proxy(c_world_proxy *world_proxy);
void add_scenery_object_to_world_proxy(long scenery_object_index, c_world_proxy *world_proxy);
void build_glowing_surface_lights(geometry_section const *section, tag_block const *materials, real_matrix4x3 const *transform, bool checkerboard);
void build_structure_lights();
void build_scenery_object_lights(long scenery_object_index);

#endif // __LIGHTMAP_DATUM_H__
