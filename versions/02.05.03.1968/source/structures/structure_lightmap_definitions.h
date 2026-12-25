#ifndef __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
#define __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cache/geometry_cache.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	k_structure_lightmap_section_palette_color_count = 256
};

/* ---------- macros */

#define structure_lightmap_definition_get(index) ((structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, index))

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
	long unknown0;
	long structure_checksum;
	byte unknown8[0x7C];
	tag_reference bitmap_group;
	tag_block scenery_objects;
	tag_block sections;
	byte unknownAC[0x80]; /* 0xAC */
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

	/* structure_lightmap_section_palette */
	tag_block section_palette;

	long hack_palette_index;
	geometry_block_info block_info;
	tag_block section_data;
};

/* Instead of true colors. */
struct structure_lightmap_section_palette
{
	pixel32 colors[k_structure_lightmap_section_palette_color_count];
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

	/* word: a1r5g5b5 */
	tag_block raw_fake_direct_illumination;

	/* pixel32 */
	tag_block raw_vertex_colors;

	rasterizer_vertex_buffer texcoord_vertex_buffer;
	rasterizer_vertex_buffer incident_radiosity_vertex_buffer;
};

/* ---------- prototypes */

bool structure_lightmap_section_data_available(structure_lightmap_section const *section);
structure_lightmap_section_data const *structure_lightmap_section_get_cached_data(structure_lightmap_section const *section);

#endif // __STRUCTURE_LIGHTMAP_DEFINITIONS_H__
