#ifndef __GEOMETRY_DEFINITIONS_NEW_H__
#define __GEOMETRY_DEFINITIONS_NEW_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	_geometry_classification_worldspace = 0,
	_geometry_classification_rigid,
	_geometry_classification_rigid_boned,
	_geometry_classification_skinned,
	NUMBER_OF_GEOMETRY_CLASSIFICATIONS
};

enum
{
	_geometry_part_type_not_drawn = 0,
	_geometry_part_type_opaque_shadow_only,
	_geometry_part_type_opaque_shadow_casting,
	_geometry_part_type_opaque_non_shadowing,
	_geometry_part_type_transparent,
	_geometry_part_type_lightmap_only,
	NUMBER_OF_GEOMETRY_PART_TYPES
};

enum
{
	_geometry_material_property_lightmap_resolution = 0,
	_geometry_material_property_lightmap_power,
	_geometry_material_property_lightmap_half_life,
	_geometry_material_property_lightmap_diffuse_scale,
	NUMBER_OF_GEOMETRY_MATERIAL_PROPERTIES
};

enum
{
	MAXIMUM_NODES_PER_GEOMETRY_VERTEX = 4
};

enum e_geometry_compression_flags
{
	_geometry_compression_position_bit = 0,
	_geometry_compression_texcoord_bit,
	_geometry_compression_secondary_texcoord_bit,
	NUMBER_OF_GEOMETRY_COMPRESSION_FLAGS
};

/* ---------- types */

struct geometry_material_property
{
	word type;
	short integer_value;
	real real_value;
};

struct geometry_material
{
	tag_reference old_shader;
	tag_reference shader;
	tag_block properties;
	real texture_coordinate_density;
};

struct geometry_compression_info
{
	real_rectangle3d position_bounds;
	real_rectangle2d texcoord_bounds;
	real_rectangle2d secondary_texcoord_bounds;
};

struct geometry_section_info
{
	word total_vertex_count;
	word total_triangle_count;
	word total_part_count;
	word shadow_casting_triangle_count;
	word shadow_casting_part_count;
	word opaque_point_count;
	word opaque_vertex_count;
	word opaque_part_count;
	byte opaque_maximum_nodes_per_vertex;
	byte transparent_maximum_nodes_per_vertex;
	word shadow_casting_rigid_triangle_count;
	word geometry_classification;
	word geometry_compression_flags;

	/* geometry_compression_info */
	tag_block compression_info;

	byte hardware_node_count;
	byte node_map_size;
	word software_plane_count;
};

struct geometry_part
{
	word type;
	word flags;
	short material_index;
	word unknown06;
	word strip_start_index;
	word strip_length;
	word first_subpart_index;
	word subpart_count;
	byte unknown10[0x6];
	word triangle_count;
	byte unknown18[0x4];
	word first_vertex_buffer_index;
	byte unknown1e[0xA];
	byte vertex_buffer_count;
	byte unknown29[3];
	real_point3d position;
	byte unknown38[0x10];
	real lod_mipmap_magic_number;
};

struct geometry_subpart
{
	word strip_start_index;
	word strip_length;
	word visibility_bounds_index;
	word part_index;
};

struct geometry_visibility_bounds
{
	real_point3d position;
	real radius;
	byte node_index;
	byte pad[3];
};

/* What the importer has before there are vertex buffers. */
struct geometry_raw_vertex
{
	real_point3d position;
	byte unknownC[0xB8];
};

struct geometry_section
{
	/* geometry_raw_vertex */
	tag_block raw_vertices;

	rasterizer_vertex_buffer position_vertex_buffer;
	rasterizer_vertex_buffer texcoord_vertex_buffer;
	rasterizer_vertex_buffer tangent_space_vertex_buffer;
	rasterizer_vertex_buffer transparent_vertex_buffer;

	/* rasterizer_vertex_buffer: what a transparent part needs besides */
	tag_block vertex_buffers;

	/* word */
	tag_block strip_indices;

	/* geometry_part */
	tag_block parts;

	rasterizer_vertex_buffer lightmap_texcoord_vertex_buffer;
	rasterizer_vertex_buffer incident_radiosity_vertex_buffer;
	rasterizer_vertex_buffer fake_direct_illumination_vertex_buffer;
};

/* ---------- forward declarations */

union real_rgb_color;

/* ---------- prototypes */

long geometry_classification_get_max_nodes_per_vertex(long classification);
bool geometry_classification_is_software_skinned(long classification);
bool geometry_classification_is_hardware_skinned(long classification);
bool geometry_part_type_is_opaque(long part_type);
bool geometry_part_type_is_shadow_casting(long part_type);
bool geometry_part_type_is_shadow_only(long part_type);
bool geometry_part_type_is_transparent(long part_type);
long geometry_material_get_diffuse_map_index(geometry_material const *material);
long geometry_material_get_lightmap_emissive_map_index(geometry_material const *material);
void geometry_material_get_lightmap_emissive_color(geometry_material const *material, real_rgb_color *color);
real geometry_material_get_lightmap_emissive_power(geometry_material const *material);
real geometry_material_get_lightmap_resolution_scale(geometry_material const *material);
geometry_material_property const *geometry_material_get_property_by_type(geometry_material const *material, word property_type);

#endif // __GEOMETRY_DEFINITIONS_NEW_H__
