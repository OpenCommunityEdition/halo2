#ifndef __VISIBILITY_H__
#define __VISIBILITY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

#define VISIBILITY_H "..\\..\\source\\visibility\\visibility.h"

enum
{
	MAXIMUM_PROJECTIONS_PER_VISIBILITY_REGION = 6,
	MAXIMUM_CLUSTERS_PER_VISIBILITY_REGION = 128,
	MAXIMUM_VOLUMES_PER_VISIBILITY_REGION = 512
};

enum
{
	_pyramid_top_left = 0,
	_pyramid_bottom_left,
	_pyramid_top_right,
	_pyramid_bottom_right,
	_pyramid_tip,
	k_vertices_per_pyramid_count
};

enum
{
	_frustum_plane_left = 0,
	_frustum_plane_right,
	_frustum_plane_top,
	_frustum_plane_bottom,
	_frustum_plane_near,
	_frustum_plane_far,
	k_planes_per_frustum_count
};

/* ---------- types */

struct visibility_volume
{
	long projection_index;
	long region_cluster_index;
	long plane_index;
	long parent_volume_index;
	real_rectangle2d frustum_bounds;
	real portal_nearest_z;
	real_point3d world_vertices[k_vertices_per_pyramid_count];
	real_rectangle3d world_bounds;
	real_plane3d world_planes[k_planes_per_frustum_count];
	real_vector3d world_edge_vectors[4];
};

struct visibility_projection
{
	bool parallel_projection_flag;
	real_matrix4x3 world_to_basis;
	real_matrix4x3 basis_to_world;
	bool near_bounded_flag;
	real near_distance;
	real_plane3d near_plane;
	bool far_bounded_flag;
	bool far_bounded_spherical_flag;
	real far_distance;
	bool volume_bounded_flag;
	visibility_volume volume;
	long convex_hull_point_count;
	real_point2d convex_hull_points[4];
};

struct visibility_cluster
{
	short cluster_index;
	short volume_counts[MAXIMUM_PROJECTIONS_PER_VISIBILITY_REGION];
	short first_volume_indices[MAXIMUM_PROJECTIONS_PER_VISIBILITY_REGION];
};

struct visibility_volume_intersection
{
	real_rectangle3d intersection_bounds;
	real_rectangle3d lit_bounds;
	real_point2d project_points_convex_hull[12];
	short projected_points_convex_hull_count;
	long light_volume_index;
	long light_projection_index;
};

struct visibility_region
{
	short projection_count;
	visibility_projection projections[MAXIMUM_PROJECTIONS_PER_VISIBILITY_REGION];
	short cluster_count;
	visibility_cluster clusters[MAXIMUM_CLUSTERS_PER_VISIBILITY_REGION];
	long cluster_remap_table[MAXIMUM_CLUSTERS_PER_VISIBILITY_REGION];
	short volume_count;
	visibility_volume volumes[MAXIMUM_VOLUMES_PER_VISIBILITY_REGION];
};

/* ---------- public code */

inline visibility_cluster const *visibility_region_get_cluster(visibility_region const *region, long region_cluster_index)
{
	match_assert(VISIBILITY_H, 105, region);
	match_assert(VISIBILITY_H, 106, region->clusters);
	match_assert(VISIBILITY_H, 107, (region_cluster_index >= 0) && (region_cluster_index < region->cluster_count));

	return &region->clusters[region_cluster_index];
}

inline visibility_volume const *visibility_region_get_volume(visibility_region const *region, long region_volume_index)
{
	match_assert(VISIBILITY_H, 113, region);
	match_assert(VISIBILITY_H, 114, region->volumes);
	match_assert(VISIBILITY_H, 115, (region_volume_index >= 0) && (region_volume_index < region->volume_count));

	return &region->volumes[region_volume_index];
}

inline visibility_volume const *visibility_region_get_cluster_volume(visibility_region const *region, visibility_cluster const *cluster, long projection_index, long cluster_volume_index)
{
	match_assert(VISIBILITY_H, 121, region);
	match_assert(VISIBILITY_H, 122, (cluster >= &region->clusters[0]) && (cluster < &region->clusters[region->cluster_count]));
	match_assert(VISIBILITY_H, 123, projection_index>=0 && projection_index<region->projection_count);

	return visibility_region_get_volume(region, cluster->first_volume_indices[projection_index] + cluster_volume_index);
}

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct cluster_working_portals_s;
union real_argb_color;
union real_point3d;
union real_rectangle2d;
union real_rectangle3d;
struct transformed_portal_cache_s;
struct visibility_region;
struct working_portal_s;

// does not compile yet: bool build_working_portal_stack_traverse_portals(long, static_stack_s<working_portal_s, 128> *, cluster_working_portals_s *, static_index_queue_s<short, 128> *, transformed_portal_cache_s *, visibility_projection const *);
// does not compile yet: short build_working_portal_stack_setup_seed_working_portal(static_stack_s<working_portal_s, 128> *working_portal_stack, long initial_cluster_index, visibility_projection const *projection, long projection_index);
// does not compile yet: void build_working_portal_stack_merge_working_portals(cluster_working_portals_s *cluster_working_portals, static_stack_s<working_portal_s, 128> *working_portal_stack);
// does not compile yet: void build_working_portal_stack_build_region(cluster_working_portals_s *cluster_working_portals, static_stack_s<working_portal_s, 128> *working_portal_stack, long *const clusters_to_region_clusters, visibility_projection const *projections, long projection_index, visibility_region *region);
// does not compile yet: void build_working_portal_stack_build_geneology(cluster_working_portals_s *, static_stack_s<working_portal_s, 128> *, long *const, visibility_region *);
void visibility_build_region_from_projections(long projection_count, visibility_projection const *projections, long initial_cluster_index, bool ignore_portal_volumes, bool region_is_rendered_camera, visibility_region *region);
void visibility_build_region_from_projection(visibility_projection const *, long, bool, bool, visibility_region *);
bool visibility_volume_build(visibility_projection const *projection, long projection_index, real_rectangle2d const *frustum_bounds, visibility_volume *volume);
bool visibility_volumes_intersect(visibility_projection const *light_projection, visibility_volume const *light_volume, visibility_projection const *camera_projection, visibility_volume const *camera_volume, visibility_volume_intersection *output_intersection, bool create_convex_hull);
void visibility_build_region_from_pvs(visibility_projection const *projection, long initial_cluster_reference, visibility_region *region);
bool visibility_region_test_sphere(visibility_region const *, long, real_point3d const *, real);
bool visibility_region_test_box(visibility_region const *region, long region_cluster_index, real_rectangle3d const *bounding_box, bool test_frustum_against_cube);
bool visibility_project_sphere(visibility_projection const *projection, real_point3d const *center, real radius, real_rectangle3d *projected_bounds);
bool visibility_project_box(visibility_projection const *projection, real_rectangle3d const *bound, real_rectangle3d *projected_bounds);
bool visibility_project_connected_points_clipped(visibility_projection const *projection, real k_near_plane_offset, real_point3d const *k_world_volume_points, long k_world_volume_points_count, real_point3d *clipped_projected_point_cloud_out, short *clipped_projected_point_cloud_out_count, long k_max_clipped_points_out, real_rectangle3d *projected_bounds, bool clip_near_plane, bool clip_far_plane, bool clip_output_points_to_projection);
bool visibility_draw_projected_box(visibility_projection const *projection, real_rectangle3d const *projected_bounds, real_argb_color const *color);

#endif // __VISIBILITY_H__
