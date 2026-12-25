/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "objects/lights.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_precomputed_lighting.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\structures\\structure_precomputed_lighting.cpp"

/* ---------- public code */

void precomputed_lighting_initialize(void)
{
}

void precomputed_lighting_dispose(void)
{
}

void precomputed_lighting_initialize_for_new_map(void)
{
}

void precomputed_lighting_dispose_from_old_map(void)
{
}

void precomputed_lighting_initialize_for_new_structure_bsp(void)
{
	structure_bsp *structure_bsp = global_structure_bsp_get();
	long precomputed_lighting_index;

	for (precomputed_lighting_index = 0; precomputed_lighting_index < structure_bsp->precomputed_lighting.count; precomputed_lighting_index++)
	{
		structure_precomputed_light const *precomputed_light = TAG_BLOCK_GET_ELEMENT(&structure_bsp->precomputed_lighting, precomputed_lighting_index, structure_precomputed_light);

		if (precomputed_light->light_type == _precomputed_light_type_free_standing)
		{
			bool found = false;
			s_data_array *light_array = lights_get_data_array();

			for (long light_index = data_next_index(light_array, NONE); light_index != NONE; light_index = data_next_index(light_array, light_index))
			{
				light_datum *light = (light_datum *)datum_get(light_array, light_index);

				if (light->scenario_light_index == precomputed_light->scenario_datum_index)
				{
					light->precomputed_structure_visibility_block_index = precomputed_lighting_index;
					match_assert(THIS_FILE, 171, !found);
					found = true;
					break;
				}
			}
		}
		else
		{
			bool found = false;
			short absolute_index;
			object_header_datum *object_header;

			for (absolute_index = 0, object_header = (object_header_datum *)object_header_data->data; absolute_index < object_header_data->first_possibly_free_absolute_index; absolute_index++, object_header++)
			{
				if (object_header->identifier)
				{
					long object_index = absolute_index | (object_header->identifier << 16);
					object_datum *object = object_get(object_index);

					if (object->object.type == precomputed_light->object_type && object->object.scenario_datum_index == precomputed_light->scenario_datum_index && object->object.attachment_indices[precomputed_light->attachment_index] != NONE)
					{
						light_datum *light = (light_datum *)datum_get(light_data, object->object.attachment_indices[precomputed_light->attachment_index]);

						light->precomputed_structure_visibility_block_index = precomputed_lighting_index;
						match_assert(THIS_FILE, 200, !found);
						found = true;
						break;
					}
				}
			}
		}
	}
}

void precomputed_lighting_dispose_from_old_structure_bsp(void)
{
}
