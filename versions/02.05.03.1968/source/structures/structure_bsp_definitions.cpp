/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/geometry_cache.h"
#include "geometry/geometry_definitions_new.h"
#include "structures/structure_bsp_definitions.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\structures\\structure_bsp_definitions.cpp"

/* ---------- public code */

unsigned char *structure_bsp_get_cluster_encoded_sound_data(structure_bsp *structure_bsp, short row_index, short column_index)
{
	short offset = structure_bsp->clusters.count * row_index - row_index * (row_index + 1) / 2 + column_index - row_index - 1;

	match_assert(THIS_FILE, 2135, row_index<column_index);
	match_assert(THIS_FILE, 2136, offset>=0 && offset<structure_bsp->sound_cluster_data.size);

	return &((byte *)structure_bsp->sound_cluster_data.address)[offset];
}

unsigned char structure_bsp_get_cluster_encoded_sound_distance(structure_bsp *structure_bsp, short from_cluster_index, short to_cluster_index)
{
	byte result;

	match_assert(THIS_FILE, 2148, from_cluster_index>=0 && from_cluster_index<structure_bsp->clusters.count);
	match_assert(THIS_FILE, 2149, to_cluster_index>=0 && to_cluster_index<structure_bsp->clusters.count);

	if (from_cluster_index != to_cluster_index)
	{
		if (from_cluster_index > to_cluster_index)
		{
			short temp = from_cluster_index;

			from_cluster_index = to_cluster_index;
			to_cluster_index = temp;
		}

		result = *structure_bsp_get_cluster_encoded_sound_data(structure_bsp, from_cluster_index, to_cluster_index);
	}
	else
	{
		result = 0;
	}

	return result;
}

unsigned long *structure_bsp_get_cluster_pvs(structure_bsp const *structure_bsp, short cluster_index)
{
	match_assert(THIS_FILE, 2174, cluster_index>=0 && cluster_index<structure_bsp->clusters.count);
	match_assert(THIS_FILE, 2175, (cluster_index+1)*BIT_VECTOR_SIZE_IN_LONGS(structure_bsp->clusters.count)<=structure_bsp->cluster_data.size);

	return (unsigned long *)structure_bsp->cluster_data.address + cluster_index * BIT_VECTOR_SIZE_IN_LONGS(structure_bsp->clusters.count);
}

void structure_bsp_find_material_for_strip_index(structure_bsp *structure_bsp, long cluster_index, long section_strip_index, long *lightmap_group_index, long *part_index, long *part_strip_index)
{
	structure_cluster const *cluster = TAG_BLOCK_GET_ELEMENT(&structure_bsp->clusters, cluster_index, structure_cluster);
	structure_cluster_data const *section_data = structure_bsp_cluster_get_cached_data(cluster);
	long index;

	*lightmap_group_index = 0;

	for (index = 0; index < section_data->section.parts.count; index++)
	{
		geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&section_data->section.parts, index, geometry_part);

		if (part->strip_start_index <= section_strip_index && part->strip_length + part->strip_start_index > section_strip_index)
		{
			*part_strip_index = section_strip_index - part->strip_start_index;
			break;
		}
	}

	if (index == section_data->section.parts.count)
	{
		*part_index = NONE;
	}
	else
	{
		*part_index = index;
	}
}

bool structure_bsp_cluster_data_available(structure_cluster const *cluster)
{
	match_assert(THIS_FILE, 2225, cluster);

	return !geometry_cache_in_use() || geometry_cache_block_loaded(&cluster->block_info);
}

structure_cluster_data const *structure_bsp_cluster_get_cached_data(structure_cluster const *cluster)
{
	structure_cluster_data const *cluster_data = NULL;

	if (structure_bsp_cluster_data_available(cluster))
	{
		cluster_data = TAG_BLOCK_GET_ELEMENT(&cluster->cluster_data, 0, structure_cluster_data);
	}

	match_vassert(THIS_FILE, 2240, cluster_data, "structure_bsp_cluster_data is unavailable (you must load it using geometry_cache_block_load!)");

	return cluster_data;
}
