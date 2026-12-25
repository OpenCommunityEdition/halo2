#ifndef __LIGHTMAP_DATUM_H__
#define __LIGHTMAP_DATUM_H__
#pragma once

/* ---------- types */

class c_world_proxy;

/* ---------- prototypes */

void add_structure_to_world_proxy(c_world_proxy *world_proxy);
void add_scenery_object_to_world_proxy(long scenery_object_index, c_world_proxy *world_proxy);
void build_instanced_geometry_lights();
void build_scenery_object_lights(long scenery_object_index);

#endif // __LIGHTMAP_DATUM_H__
