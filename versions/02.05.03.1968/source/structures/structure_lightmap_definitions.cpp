/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/geometry_cache.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\structures\\structure_lightmap_definitions.cpp"

/* ---------- public code */

bool structure_lightmap_section_data_available(structure_lightmap_section const *section)
{
	match_assert(THIS_FILE, 482, section);

	return !geometry_cache_in_use() || geometry_cache_block_loaded(&section->block_info);
}

structure_lightmap_section_data const *structure_lightmap_section_get_cached_data(structure_lightmap_section const *section)
{
	structure_lightmap_section_data const *section_data = NULL;

	if (structure_lightmap_section_data_available(section))
	{
		section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, structure_lightmap_section_data);
	}

	match_vassert(THIS_FILE, 497, section_data, "structure_lightmap_section_data is unavailable (you must load it using geometry_cache_block_load!)");

	return section_data;
}
