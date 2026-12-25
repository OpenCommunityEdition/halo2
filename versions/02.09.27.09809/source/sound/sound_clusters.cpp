/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "memory/static_arrays.h"
#include "sound/sound_clusters.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include <algorithm>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\sound\\sound_clusters.cpp"

enum
{
	k_maximum_sound_clusters = 512
};

/* ---------- globals */

extern tag_block_definition structure_bsp_sound_cluster_block;

/* ---------- public code */

/* A sound cluster is made of the clusters with the same entry of a palette that can be reached from each other. */
void structure_sound_clusters_build(long structure_bsp_index, short structure_cluster::*palette_index_offset, short structure_cluster::*sound_cluster_index_offset, tag_block *out_structure_sound_clusters)
{
	match_assert(THIS_FILE, 21, palette_index_offset!=NULL);
	match_assert(THIS_FILE, 22, sound_cluster_index_offset!=NULL);
	match_assert(THIS_FILE, 23, out_structure_sound_clusters);
	match_assert(THIS_FILE, 24, out_structure_sound_clusters->definition==&structure_bsp_sound_cluster_block);
	match_assert(THIS_FILE, 25, out_structure_sound_clusters->count==0);

	structure_bsp *structure = (structure_bsp *)tag_get(STRUCTURE_BSP_TAG, structure_bsp_index);
	c_static_flags<k_maximum_sound_clusters> visited_clusters;
	long cluster_index;

	visited_clusters.clear();

	for (cluster_index = 0; cluster_index < structure->clusters.count; cluster_index++)
	{
		TAG_BLOCK_GET_ELEMENT(&structure->clusters, cluster_index, structure_cluster)->*sound_cluster_index_offset = NONE;
	}

	for (cluster_index = 0; cluster_index < structure->clusters.count; cluster_index++)
	{
		if (!visited_clusters.test(cluster_index))
		{
			long sound_cluster_index = tag_block_add_element(out_structure_sound_clusters);

			if (sound_cluster_index == NONE)
			{
				error(_error_silent, "### ERROR: ran out of memory creating sound clusters");

				return;
			}

			long palette_index = TAG_BLOCK_GET_ELEMENT(&structure->clusters, cluster_index, structure_cluster)->*palette_index_offset;
			c_static_flags<k_maximum_sound_clusters> visited_portals;
			visited_portals.clear();

			c_static_stack<short, k_maximum_sound_clusters> portal_designators;
			c_static_stack<short, k_maximum_sound_clusters> interior_cluster_indices;
			c_static_stack<long, k_maximum_sound_clusters> cluster_stack;

			cluster_stack.push_back(cluster_index);

			while (!cluster_stack.empty())
			{
				long current_cluster_index = *cluster_stack.get(cluster_stack.top());

				cluster_stack.pop();

				if (!visited_clusters.test(current_cluster_index))
				{
					visited_clusters.set(current_cluster_index, true);
					interior_cluster_indices.push_back((short)current_cluster_index);

					structure_cluster *cluster = TAG_BLOCK_GET_ELEMENT(&structure->clusters, current_cluster_index, structure_cluster);

					match_assert(THIS_FILE, 69, cluster->*sound_cluster_index_offset==NONE);

					cluster->*sound_cluster_index_offset = (short)sound_cluster_index;

					for (long index = 0; index < cluster->portal_indices.count; index++)
					{
						long portal_index = *TAG_BLOCK_GET_ELEMENT(&cluster->portal_indices, index, short);
						cluster_portal const *portal = TAG_BLOCK_GET_ELEMENT(&structure->cluster_portals, portal_index, cluster_portal);
						bool exterior_side = portal->cluster_indices[0] == current_cluster_index;
						short adjacent_cluster_index = portal->cluster_indices[exterior_side];
						structure_cluster const *adjacent_cluster = TAG_BLOCK_GET_ELEMENT(&structure->clusters, adjacent_cluster_index, structure_cluster);

						if (!visited_clusters.test(adjacent_cluster_index) && adjacent_cluster->*palette_index_offset == palette_index)
						{
							cluster_stack.push_back(adjacent_cluster_index);
						}
						else if (!visited_portals.test(portal_index))
						{
							visited_portals.set(portal_index, true);
							portal_designators.push_back((short)((portal_index & k_sound_portal_designator_index_mask) | (exterior_side ? k_sound_portal_designator_exterior_flag : 0)));
						}
					}
				}
			}

			s_structure_sound_cluster *sound_cluster = TAG_BLOCK_GET_ELEMENT(out_structure_sound_clusters, sound_cluster_index, s_structure_sound_cluster);

			sound_cluster->palette_index = (short)palette_index;

			if (tag_block_resize(&sound_cluster->portal_designators, portal_designators.count()))
			{
				if (sound_cluster->portal_designators.count > 0)
				{
					short *designators = TAG_BLOCK_GET_RANGE(&sound_cluster->portal_designators, 0, sound_cluster->portal_designators.count, short);

                    std::copy(portal_designators.get_elements(), portal_designators.get_elements() + portal_designators.count(), designators);
				}

				if (tag_block_resize(&sound_cluster->interior_cluster_indices, interior_cluster_indices.count()))
				{
					/* the count of the portals, in the original too */
					if (sound_cluster->portal_designators.count > 0)
					{
						short *indices = TAG_BLOCK_GET_RANGE(&sound_cluster->interior_cluster_indices, 0, sound_cluster->interior_cluster_indices.count, short);

                    std::copy(interior_cluster_indices.get_elements(), interior_cluster_indices.get_elements() + interior_cluster_indices.count(), indices);
					}
				}
				else
				{
					error(_error_silent, "### ERROR: ran out of memory adding interior cluster indices to sound cluster");

					return;
				}
			}
			else
			{
				error(_error_silent, "### ERROR: ran out of memory adding portal designators to sound cluster");

				return;
			}
		}
	}
}
