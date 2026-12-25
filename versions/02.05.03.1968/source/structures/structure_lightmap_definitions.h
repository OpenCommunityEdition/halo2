#ifndef __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
#define __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cache/geometry_cache.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	_structure_lightmap_geometry_bucket_incident_direction_bit = 0,
	_structure_lightmap_geometry_bucket_color_bit
};

/* ---------- types */

struct structure_lightmap
{
	byte unknown0[52];
	real light_probe_interpolation_override;
	byte unknown38[72];
	tag_block groups;
	byte unknown8c[12]; /* 0x8C */
	tag_block errors;
};

/* An element of structure_lightmap_group.scenery_objects: a section for every section of the model that has a lightmap. */
struct structure_lightmap_scenery_object
{
	long unknown0;
	long scenario_datum_index;
	tag_block sections;

	/* of the render model, the position and the orientation */
	long checksum;

	byte unknown18[124];
};

struct structure_lightmap_group
{
	byte unknown0[0x84];
	tag_reference bitmap_group;
	tag_block scenery_objects;
	tag_block sections;
	byte unknownAC[0x80]; /* 0xAC */
};

/* A light probe: incident light as spherical harmonics of order 3. */
struct structure_lightmap_lighting_environment
{
	real_point3d sample_point;
	real red_coefficients[9];
	real green_coefficients[9];
	real blue_coefficients[9];
	real_vector3d mean_incoming_light_direction;
	real_point3d incoming_light_intensity;
	long specular_bitmap_index;
	real_vector3d rotation_axis;
	real rotation_speed;
	real_vector3d bump_direction;
	real_rgb_color color_tint;
	byte procedural_override;
	byte flags;
	byte unknownbe[2];
	real procedural_parameters0[4];
	real procedural_parameters1[3];
};

/* A section is lit with triangles of its own, or with the ones of its geometry. */
enum e_structure_lightmap_section_type
{
	_structure_lightmap_section_raw = 0,
	_structure_lightmap_section_vertex_buffers
};

struct structure_lightmap_section
{
	short type;
	word pad;

	/* of the render model, when it is one of an object */
	long section_index;

	long bitmap_index;
	long palette_type;
	unsigned long *palette_data;
	byte unknown14[0x4]; /* 0x14 */
	long hack_palette_index;
	geometry_block_info block_info;
	tag_block section_data;
};

struct structure_lightmap_section_data
{
	/* word: three for each triangle; the first ones are the vertices of the geometry */
	tag_block raw_indices;

	/* real_point2d */
	tag_block raw_texcoords;

	/* long: the vertices of the geometry that the added ones are copies of */
	tag_block raw_vertex_map;

	/* unsigned long: compressed vectors */
	tag_block raw_incident_radiosity;

	/* pixel32 */
	tag_block raw_fake_direct_illumination;

	byte unknown3C[0xC]; /* 0x3C */
	rasterizer_vertex_buffer texcoord_vertex_buffer;
	rasterizer_vertex_buffer incident_radiosity_vertex_buffer;
};

struct structure_lightmap_cluster_part
{
	word strip_length;
	byte unknown2[6];
};

struct structure_lightmap_cluster_info
{
	byte unknown0[4];
	char part_count;
	byte unknown5;
	word total_vertex_count;
	real_rectangle3d bounds;
	tag_block parts;
};

/* ---------- forward declarations */

struct structure_cluster;

/* ---------- prototypes */

bool structure_lightmap_section_data_available(structure_lightmap_section const *section);
structure_lightmap_section_data const *structure_lightmap_section_get_cached_data(structure_lightmap_section const *section);

/* ---------- globals */

extern bool lightmap_pointsample;

#endif // __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
