/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_files.h"
#include "cache/geometry_cache.h"
#include "cache/predicted_resources.h"
#include "cache/sound_cache.h"
#include "cache/texture_cache.h"
#include "models/render_model_definitions.h"
#include "rasterizer/rasterizer.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "sound/sound_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- prototypes */

static void predicted_resources_render_model_geometry_precache(long render_model_index);
static void predicted_resources_cluster_geometry_precache(long structure_bsp_index, long cluster_index);
static void predicted_resources_lightmap_cluster_geometry_precache(long structure_bsp_block_index, long cluster_index);
static void predicted_resources_lightmap_scenery_object_geometry_precache(long structure_bsp_block_index, long object_index);
static void predicted_resources_sound_precache(long sound_definition_index);

/* ---------- code */

void predicted_resources_precache(tag_block *predicted_resources)
{
	short resource_index;

	for (resource_index = 0; resource_index < predicted_resources->count; resource_index++)
	{
		predicted_resource *resource = TAG_BLOCK_GET_ELEMENT(predicted_resources, resource_index, predicted_resource);

		switch (resource->type)
		{
		case _predicted_resource_bitmap:
			texture_cache_bitmap_precache(TAG_BLOCK_GET_ELEMENT(&bitmap_group_get(resource->tag_index)->bitmaps, resource->resource_index, bitmap_data), 0.0f);
			break;
		case _predicted_resource_sound:
			predicted_resources_sound_precache(resource->tag_index);
			break;
		case _predicted_resource_render_model_geometry:
			predicted_resources_render_model_geometry_precache(resource->tag_index);
			break;
		case _predicted_resource_cluster_geometry:
			predicted_resources_cluster_geometry_precache(resource->tag_index, resource->resource_index);
			break;
		case _predicted_resource_lightmap_cluster_geometry:
			predicted_resources_lightmap_cluster_geometry_precache(resource->tag_index, resource->resource_index);
			break;
		case _predicted_resource_lightmap_scenery_object_geometry:
			predicted_resources_lightmap_scenery_object_geometry_precache(resource->tag_index, resource->resource_index);
			break;
		}
	}
}

static void predicted_resources_render_model_geometry_precache(long render_model_index)
{
	render_model_definition *render_model = (render_model_definition *)tag_get(RENDER_MODEL_DEFINITION_TAG, render_model_index);
	long section_index;

	for (section_index = 0; section_index < render_model->sections.count; section_index++)
	{
		render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

		geometry_cache_predict(&section->block_info);
	}
}

static void predicted_resources_cluster_geometry_precache(long structure_bsp_index, long cluster_index)
{
	structure_bsp *structure = (structure_bsp *)tag_get(STRUCTURE_BSP_TAG, structure_bsp_index);
	structure_cluster *cluster = TAG_BLOCK_GET_ELEMENT(&structure->clusters, cluster_index, structure_cluster);

	geometry_cache_predict(&cluster->block_info);
}

static void predicted_resources_lightmap_cluster_geometry_precache(long structure_bsp_block_index, long cluster_index)
{
	if (rasterizer_lightmaps_available())
	{
		scenario *scenario = global_scenario_get();
		scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, structure_bsp_block_index, scenario_structure_bsp_reference);
		structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, reference->structure_lightmap.index);
		structure_lightmap_group *lightmap_group = TAG_BLOCK_GET_ELEMENT(&lightmap->groups, 0, structure_lightmap_group);
		structure_lightmap_section *lightmap_cluster = TAG_BLOCK_GET_ELEMENT(&lightmap_group->sections, cluster_index, structure_lightmap_section);

		geometry_cache_predict(&lightmap_cluster->block_info);
	}
}

static void predicted_resources_lightmap_scenery_object_geometry_precache(long structure_bsp_block_index, long object_index)
{
	if (rasterizer_lightmaps_available())
	{
		scenario *scenario = global_scenario_get();
		scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, structure_bsp_block_index, scenario_structure_bsp_reference);
		structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, reference->structure_lightmap.index);
		structure_lightmap_group *lightmap_group = TAG_BLOCK_GET_ELEMENT(&lightmap->groups, 0, structure_lightmap_group);
		structure_lightmap_scenery_object *scenery_object = TAG_BLOCK_GET_ELEMENT(&lightmap_group->scenery_objects, object_index, structure_lightmap_scenery_object);
		long section_index;

		for (section_index = 0; section_index < scenery_object->sections.count; section_index++)
		{
			structure_lightmap_section *section = TAG_BLOCK_GET_ELEMENT(&scenery_object->sections, section_index, structure_lightmap_section);

			geometry_cache_block_precache(&section->block_info);
		}
	}
}

static void predicted_resources_sound_precache(long sound_definition_index)
{
	sound_definition *sound = (sound_definition *)tag_get(SOUND_DEFINITION_TAG, sound_definition_index);
	short pitch_range_index;

	for (pitch_range_index = 0; pitch_range_index < sound->pitch_ranges.count; pitch_range_index++)
	{
		sound_pitch_range *pitch_range = TAG_BLOCK_GET_ELEMENT(&sound->pitch_ranges, pitch_range_index, sound_pitch_range);
		short permutation_index;

		for (permutation_index = 0; permutation_index < pitch_range->actual_permutation_count; permutation_index++)
		{
			_sound_cache_sound_request(TAG_BLOCK_GET_ELEMENT(&pitch_range->permutations, permutation_index, sound_permutation), FLAG(_sound_cache_request_load_bit));
		}
	}
}

void predicted_resources_initialize(void)
{
}

void predicted_resources_dispose(void)
{
}

void predicted_resources_initialize_for_new_map(void)
{
}

void predicted_resources_dispose_from_old_map(void)
{
}

long predicted_resources_get_global_scenario_structure_bsp_block_index(structure_bsp *structure)
{
	long result = NONE;
	scenario *scenario = global_scenario_get();
	long block_index;

	for (block_index = 0; block_index < scenario->structure_bsp_references.count; block_index++)
	{
		scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, block_index, scenario_structure_bsp_reference);
		structure_bsp *reference_structure = (structure_bsp *)tag_get(STRUCTURE_BSP_TAG, reference->structure_bsp.index);

		if (structure == reference_structure)
		{
			result = block_index;
			break;
		}
	}

	return result;
}

void predicted_resources_initialize_for_new_structure_bsp(void)
{
}

void predicted_resources_dispose_from_old_structure_bsp(void)
{
}
