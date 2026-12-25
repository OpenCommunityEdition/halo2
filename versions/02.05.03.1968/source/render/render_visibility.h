#ifndef __RENDER_VISIBILITY_H__
#define __RENDER_VISIBILITY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_point3d;
struct render_camera;
struct render_projection;
struct visibility_projection;

/* ---------- prototypes */

long render_visible_clusters_iterate(void (*)(long));
long render_visible_objects_iterate(void (*)(long));
long render_lit_objects_iterate(void (*)(long, bool, bool, bool));
long render_visibility_get_visible_light_count(void);
long render_visibility_get_visible_light(long light_index);
long render_sphere_visible(real_point3d const *center, real radius);
void visibility_profile_display(char *);
long render_visible_lights_iterate(void (*)(long));

/* ---------- globals */

extern bool debug_pvs_activation;
extern bool debug_pvs_render_all;
extern bool debug_pvs;
extern bool debug_portals;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

class find_lit_or_shadow_casting_object_visitor;
struct light_definition;
struct light_geometry;
struct light_state;
struct location;
struct real_plane3d;
union real_rectangle3d;
struct visibility_region;

// does not compile yet: void debug_pvs(bool on);
bool render_triangle_visible(real_point3d const *, real_point3d const *, real_point3d const *);
long render_cube_visible(real_rectangle3d const *, bool);
bool render_location_visible(location *location);
void render_visibility_get_frustum_world_planes(long, real_plane3d *);
void render_visibility_light_begin(long, light_state const *, light_geometry const *);
void render_visibility_light_end(void);
bool render_visibility_light_is_valid(void);
void render_visibility_compute(render_camera const *, long, render_projection const *);
void render_visibility_light_entire_visible_world(light_definition const *, long, long);
void render_visibility_compute_lit_and_shadow_casting_objects_simple(light_definition const *, long);
void visibility_copy_region_from_structure_bsp(long, long *, visibility_projection *, visibility_region *);
void render_visibility_light_compute_lit_region(long);
bool render_visibility_find_visible_lit_region(bool);
void render_visibility_find_lit_objects(light_definition const *, long, long);
void render_visibility_find_shadow_casting_objects(light_definition const *, long, long);
bool render_visibility_box_should_be_carmack_reverse(real_point3d const *, real_rectangle3d const *);
void render_visibility_reset_visible_clusters_for_frame(void);
void render_visibility_add_current_visible_clusters_to_frame_visible_clusters(void);
bool render_visibility_location_visible_in_frame(location const *location);
void visibility_cluster_visit_contents(long, find_lit_or_shadow_casting_object_visitor &, bool, bool);
real_rectangle3d *real_rectangle3d_expand(real_rectangle3d const *, real, real_rectangle3d *);

#endif // __RENDER_VISIBILITY_H__
