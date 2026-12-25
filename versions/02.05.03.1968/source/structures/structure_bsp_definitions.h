#ifndef __STRUCTURE_BSP_DEFINITIONS_H__
#define __STRUCTURE_BSP_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cache/geometry_cache.h"
#include "game/materials.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "physics/collision_bsp_definitions.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum e_cluster_portal_bit
{
	_cluster_portal_ai_deafening_bit = 0,
	_cluster_portal_one_way_bit,
	_cluster_portal_door_bit,
	_cluster_portal_no_way_bit,
	_cluster_portal_one_way_reversed_bit,
	_cluster_portal_blocks_sound_bit,
	NUMBER_OF_CLUSTER_PORTAL_FLAGS
};

enum
{
	_structure_cluster_pvs_affected_by_one_way_portal_bit = 0,
	_structure_cluster_pvs_affected_by_door_portal_bit,
	_structure_cluster_postprocessed_geometry_bit,
	_structure_cluster_is_the_sky_bit,
	k_number_of_structure_cluster_flags
};

enum
{
	_structure_cluster_debug_info_error_multiple_fog_plane_bit = 0,
	_structure_cluster_debug_info_error_fog_zone_collision_bit,
	_structure_cluster_debug_info_error_fog_zone_immersion_bit,
	k_structure_cluster_debug_info_error_flag_count
};

enum
{
	_structure_cluster_debug_info_warning_multiple_visible_fog_plane_bit = 0,
	_structure_cluster_debug_info_warning_visible_fog_plane_omission_bit,
	_structure_cluster_debug_info_warning_fog_plane_missed_bit,
	k_structure_cluster_debug_info_warning_flag_count
};

enum
{
	MAXIMUM_CLUSTERS_PER_STRUCTURE = 512,
	MAXIMUM_LENS_FLARE_MARKERS_PER_STRUCTURE = 65536,
	MAXIMUM_CLUSTER_PORTALS_PER_STRUCTURE = 512,
	MAXIMUM_VERTICES_PER_CLUSTER_PORTAL = 128
};

/* A cluster's fog_designator is a fog region, or a fog plane if this is set. */
enum
{
	_cluster_fog_designator_plane_bit = 15
};

/* The portal designators of a sound cluster. The flag is the side of the portal that is outside. */
enum
{
	k_sound_portal_designator_index_mask = 0x7FFF,
	k_sound_portal_designator_exterior_flag = 0x8000
};

enum
{
	MAXIMUM_WEATHER_PALETTE_ENTRIES_PER_STRUCTURE = 32
};

enum
{
	k_maximum_instance_geometry_instances_per_structure_bsp = 1024
};

enum e_structure_background_sound_scale_flags
{
	_structure_background_sound_override_scale_bit = 0,
	_structure_background_sound_use_adjacent_cluster_as_portal_scale_bit,
	_structure_background_sound_use_adjacent_cluster_as_external_scale_bit,
	_structure_background_sound_scale_with_weather_intensity_bit,
	k_number_of_structure_background_sound_scale_flags
};

/* structure_instanced_geometry_instance.lightmapping_policy */
enum
{
	_instanced_geometry_lightmapping_policy_per_pixel = 0,
	_instanced_geometry_lightmapping_policy_per_vertex
};

enum
{
	_structure_debug_info_render_line_type_fog_plane_boundary_edge = 0,
	_structure_debug_info_render_line_type_fog_plane_internal_edge,
	_structure_debug_info_render_line_type_fog_zone_floodfill,
	_structure_debug_info_render_line_type_fog_zone_cluster_centroid,
	_structure_debug_info_render_line_type_fog_zone_cluster_geometry,
	_structure_debug_info_render_line_type_fog_zone_portal_centroid,
	_structure_debug_info_render_line_type_fog_zone_portal_geometry,
	k_structure_debug_info_render_line_type_count
};

enum
{
	MAXIMUM_FOG_PLANES_PER_STRUCTURE = 127
};

/* ---------- types */

struct s_structure_physics
{
	tag_data mopp_code;
	real pad;
	real_point3d structure_bounds_min;
	real_point3d structure_bounds_max;
	tag_data breakable_surface_mopp_code;
	tag_block breakable_surface_key_table;
};

struct leaf_map
{
	long unused;
	tag_block leaves;
	tag_block connections;
};

struct structure_bsp
{
	tag_block import_info;
	long import_info_checksum;
	tag_block collision_materials;
	tag_block collision_bsp;
	real vehicle_floor;
	real vehicle_ceiling;
	tag_block nodes;
	tag_block leaves;
	real_rectangle3d world_bounds;
	tag_block surface_references;
	tag_data cluster_data;
	tag_block cluster_portals;
	tag_block fog_planes;
	tag_block fog_regions;                        /* structure_fog_region */
	tag_block fog_palette;                        /* structure_fog_palette_entry */
	tag_block weather_palette;
	tag_block weather_polyhedra;
	tag_block detail_object_data;
	tag_block clusters;
	tag_block materials;
	tag_block lens_flares;                        /* structure_lens_flare */
	tag_block lens_flare_markers;                 /* structure_lens_flare_marker */
	tag_block breakable_surfaces;
	tag_block pathfinding_data;
	tag_block pathfinding_edges;
	tag_block background_sound_palette;
	tag_block sound_environment_palette;
	tag_data sound_cluster_data;
	tag_block markers;
	tag_block runtime_decals;
	tag_block environment_object_palette;
	tag_block environment_objects;
	tag_block lightmaps;
	struct leaf_map leaf_map;
	tag_block errors;
	tag_block precomputed_lighting;
	tag_block instanced_geometry_definitions;
	tag_block instanced_geometry_instances;
	tag_block ambience_sound_clusters;
	tag_block reverb_sound_clusters;
	tag_block transparent_planes;
	byte unknown160[96];
	real vehicle_spherical_limit_radius;
	real_point3d vehicle_spherical_limit_center;
	tag_block debug_info;
	tag_reference decorators;
	s_structure_physics structure_physics;
	tag_block water_definitions;
	tag_block portal_device_mapping;
	tag_block audibility;
	tag_block object_fake_lightprobes;
	tag_block decorator_placement;
};

struct structure_collision_material
{
	tag_reference old_shader;
	s_global_material_index runtime_global_material_type;
	tag_reference shader;
};

struct structure_leaf
{
	short cluster_index;
	short surface_reference_count;
	long first_surface_reference_index;
};

struct structure_surface_reference
{
	word strip_index;
	word lightmap_triangle_index;
	long bsp3d_node_index;
};

struct cluster_portal
{
	short cluster_indices[2];
	long plane_index;
	real_point3d centroid;
	real bounding_radius;
	unsigned long flags;
	tag_block vertices;
};

struct structure_fog_plane
{
	short region_index;
	short runtime_material_type;
	real_plane3d plane;
	tag_block vertices;                           /* real_point3d */
};

struct structure_fog_region
{
	short fog_palette_index;
	short weather_palette_index;
};

struct structure_fog_palette_entry
{
	char name[32];
	tag_reference fog;                            /* fog_definition */
	word pad;
	short runtime_global_function_index;
	char global_function_name[32];
};

struct structure_lens_flare
{
	tag_reference lens_flare;
};

struct structure_lens_flare_marker
{
	real_point3d position;
	char direction[3];                            /* in 127ths */
	byte lens_flare_index;
};

struct structure_weather_palette_entry
{
	char name[32];
	tag_reference weather_system;
	byte unknown28[36];
	tag_reference wind;
	real_vector3d wind_direction;
	real wind_magnitude;
	byte unknown64[4];
	char wind_scale_function_name[32];
};

struct structure_conveyor_surface
{
	real_vector3d u;
	real_vector3d v;
};

struct structure_background_sound_palette_entry
{
	char name[32];
	tag_reference background_sound;
	tag_reference active_cluster_sound;
	long unused1[5];
	real cutoff_distance;
	unsigned long scale_flags;
	real interior_scale;
	real portal_scale;
	real exterior_scale;
	real interpolation_time;
	long unused2[2];
};

struct structure_sound_environment_palette_entry
{
	char name[32];
	tag_reference sound_environment;
	real cutoff_distance;
	real interpolation_time;
	byte unknown30[24];
};

/* The clusters that share a background sound or a sound environment, and the portals around them. */
struct s_structure_sound_cluster
{
	short palette_index;
	word pad;
	tag_block portal_designators;
	tag_block interior_cluster_indices;
};

struct structure_runtime_decal
{
	real_point3d position;
	byte palette_index;
	byte unused;
	char yaw;
	char pitch;
};

/* precomputed_light_type */
enum
{
	_precomputed_light_type_free_standing = 0,
	_precomputed_light_type_attached_to_editor_object,
	_precomputed_light_type_attached_to_structure_object,
	NUMBER_OF_PRECOMPUTED_LIGHT_TYPES
};

/* An element of structure_bsp.precomputed_lighting. */
struct structure_precomputed_light
{
	long scenario_datum_index;
	word light_type;
	byte attachment_index;
	byte object_type;
	byte unknown08[0x58];
};

struct s_transparent_plane
{
	short section_index;
	short instanced_geometry:1;
	short part_index:15;
	real_plane3d plane;
};

struct structure_cluster
{
	geometry_section_info section_info;
	geometry_block_info block_info;
	tag_block cluster_data;
	real_rectangle3d bounds;
	short sky_index;
	short visible_sky_index;
	short fog_designator;
	short background_sound_palette_index;
	short sound_environment_palette_index;
	short weather_palette_index;
	short transitions_to_structure_bsp_index;
	byte unknown82[0x2];
	short first_runtime_decal_index;
	word runtime_decal_count;
	word first_lens_flare_marker_index;
	word lens_flare_marker_count;

	/* structure_subcluster */
	tag_block subclusters;

	tag_block predicted_resources;
	tag_block portal_indices;
	long checksum_from_structure;
};

struct structure_subcluster
{
	real_rectangle3d bounds;
	word first_strip_section_reference_index;
	word strip_section_reference_count;
	short first_shadow_edge_index;
	word shadow_edge_count;
};

struct structure_strip_section_reference
{
	word strip_section_index;
	word unknown02;
};

/* An edge that another cluster also has. The backward one knows the index of the forward one of the other cluster. */
struct structure_shared_edge
{
	word vertex_indices[2];
	word plane_index;
	word forward_edge_index;
};

struct structure_shared_edge_group
{
	word first_shared_edge_index;
	word shared_edge_count;
	short adjacent_cluster_index;
	word subcluster_index;
};

/* The edges between two subclusters of a cluster. */
struct structure_subcluster_boundary
{
	word lower_subcluster_index;
	word upper_subcluster_index;
	word first_edge_index;
	word edge_count;
};

/* Loaded by the geometry cache. */
struct structure_cluster_data
{
	geometry_section section;

	/* word: where each section of the strips ends. A part has first_subpart_index and subpart_count of them. */
	tag_block strip_section_end_indices;

	/* structure_strip_section_reference */
	tag_block strip_section_references;

	geometry_shadow_info shadow_info;
};

struct structure_instanced_geometry_definition
{
	geometry_section_info section_info;
	geometry_block_info block_info;
	tag_block render_data;
	tag_block index_reorder_table;
	long geometry_checksum;
	real_point3d bounding_sphere_center;
	real bounding_sphere_radius;
	struct collision_bsp collision_bsp;
	tag_block bsp_physics;
	tag_block render_leaves;
	tag_block surface_references;
};

struct structure_instanced_geometry_instance
{
	real_matrix4x3 world_transform;
	short definition_block_index;
	word flags;
	short runtime_subcluster_render_first_bitvector_index;
	short runtime_magic_render_number;
	real_point3d world_bounding_sphere_center;
	real world_bounding_sphere_radius;
	long transform_checksum;
	string_id name;
	short pathfinding_policy;
	short lightmapping_policy;
};

struct structure_weather_polyhedron
{
	real_point3d bounding_sphere_center;
	real bounding_sphere_radius;
	tag_block planes;
};

struct s_structure_debug_info_render_line
{
	short type;
	short code;
	short pad_thai;
	word pad;
	c_static_array<real_point3d, 2> points;
};

struct s_structure_cluster_debug_info
{
	word error_flags;
	word warning_flags;
	long unused[7];
	tag_block render_lines;
	tag_block fog_plane_indices;
	tag_block visible_fog_plane_indices;
	tag_block visible_fog_plane_omission_cluster_indices;
	tag_block containing_fog_zone_indices;
};

struct s_structure_fog_plane_debug_info
{
	long fog_zone_index;
	long unused[6];
	long connected_plane_designator;
	tag_block render_lines;
	tag_block intersected_cluster_indices;
	tag_block infinite_extent_intersected_cluster_indices;
};

struct s_structure_fog_zone_debug_info
{
	long media_index;
	long base_fog_plane_index;
	long unused[6];
	tag_block render_lines;
	tag_block immersed_cluster_indices;
	tag_block bounding_fog_plane_indices;
	tag_block collision_fog_plane_indices;
};

struct s_structure_debug_info
{
	long unused[16];
	tag_block clusters;
	tag_block fog_planes;
	tag_block fog_zones;
};

/* An element of structure_bsp.precomputed_lighting: the visibility region of a light that does not move. */
struct s_structure_precomputed_lighting
{
	long index;
	byte unknown04[4];
	short projection_count;
	short cluster_count;
	short volume_count;
	word pad;
	tag_data projections;                         /* visibility_projection */
	tag_data clusters;                            /* visibility_cluster */
	tag_data cluster_remap_table;                 /* long */
	tag_data volumes;                             /* visibility_volume */
};

/* An element of structure_bsp.portal_device_mapping. */
struct s_structure_portal_device_map
{
	tag_block device_to_portal_map;               /* s_structure_portal_device_machine_association */
	tag_block game_portal_to_portal_map;          /* short */
};

/* ---------- prototypes */

unsigned long *structure_bsp_get_cluster_pvs(structure_bsp const *structure_bsp, short cluster_index);
void structure_bsp_find_material_for_strip_index(structure_bsp *, long, long, long *, long *, long *);
bool structure_bsp_cluster_data_available(structure_cluster const *cluster);
structure_cluster_data const *structure_bsp_cluster_get_cached_data(structure_cluster const *cluster);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

unsigned char *structure_bsp_get_cluster_encoded_sound_data(structure_bsp *structure_bsp, short row_index, short column_index);
unsigned char structure_bsp_get_cluster_encoded_sound_distance(structure_bsp *structure_bsp, short from_cluster_index, short to_cluster_index);

#endif // __STRUCTURE_BSP_DEFINITIONS_H__
