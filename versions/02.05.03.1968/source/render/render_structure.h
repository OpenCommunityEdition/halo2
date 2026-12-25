#ifndef __RENDER_STRUCTURE_H__
#define __RENDER_STRUCTURE_H__
#pragma once

/* ---------- types */

struct geometry_part;
struct render_camera;
struct render_mirror;
struct render_projection;
struct s_render_structure_built_geometry;
struct structure_cluster;
struct structure_cluster_data;

/* ---------- prototypes/RENDER_STRUCTURE.CPP */

s_render_structure_built_geometry *render_structure_get_built_geometry(long);
bool render_structure_find_mirror(render_camera const *, render_projection const *, long, render_mirror *);
void render_structure_build_visible_geometry(void);
void render_structure_build_lit_geometry(void);
void render_structure(long, void (*)(void), bool (*)(structure_cluster const *, structure_cluster_data const *), bool (*)(structure_cluster const *, structure_cluster_data const *, geometry_part const *), void (*)(structure_cluster const *, structure_cluster_data const *, geometry_part const *, long, unsigned short const *, long), void (*)(structure_cluster const *, structure_cluster_data const *, geometry_part const *), void (*)(structure_cluster const *, structure_cluster_data const *), void (*)(void));
long render_structure_get_clusters(long, long, long *, long *, unsigned long const **, unsigned long const **);
void structure_material_enumerate_strip_sections(structure_cluster const *, structure_cluster_data const *, geometry_part const *, long const *, void (*)(structure_cluster const *, structure_cluster_data const *, geometry_part const *, long, long, long, void *), void *);

#endif // __RENDER_STRUCTURE_H__
