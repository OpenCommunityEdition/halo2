#ifndef __LEAF_MAP_DEBUG_H__
#define __LEAF_MAP_DEBUG_H__
#pragma once

/* ---------- types */

struct leaf_map;

/* ---------- prototypes */

void render_debug_leaf(leaf_map const *map, long leaf_index, bool draw_outline, bool draw_faces, bool draw_connection_outlines, bool draw_connection_faces);
void render_debug_leaf_connection(leaf_map const *map, long connection_index, bool draw_outline, bool draw_faces);
void render_debug_leaf_path(leaf_map const *map, long leaf0_index, long leaf1_index);

#endif // __LEAF_MAP_DEBUG_H__
