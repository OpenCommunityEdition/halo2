/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "cache/geometry_cache.h"
#include "cseries/cseries_errors.h"
#include "cseries/runtime_platform.h"
#include "geometry/geometry_block.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "models/render_model_definitions.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include "rasterizer/rasterizer_vertex_definitions.h"
#include "rasterizer/rasterizer_vertex_types.h"
#include "tag_files/tag_group_dependencies.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_import_definitions.h"

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\models\\render_model_definitions.cpp"

enum
{
	k_max_lod_to_include_in_deterministic_set = 3,
	k_geometry_classification_unsupported_reimport = 4
};

#ifdef TAG_BUILD
/* ---------- types */

struct s_prt_raw_vertex
{
	real cluster;
	real weights[4];
};

struct s_prt_compressed_vertex
{
	short cluster;
	short weights[4];
};
#endif

/* ---------- prototypes */

#ifdef TAG_BUILD
bool render_model_postprocess(long tag_index, bool for_editing);
bool render_model_postprocess_section(long tag_index, render_model_section *section, bool for_editing);
bool render_model_build_geometry_blocks(long tag_index, c_geometry_block_cache_interface *block_cache_interface);
void render_model_section_delete(tag_block *block, long section_index);
void render_model_prt_info_delete(tag_block *block, long prt_info_index);

static void render_model_postprocess_unfuck_old_model(render_model_definition *render_model);
static bool render_model_postprocess_geometry(long tag_index, c_geometry_block_cache_interface *block_cache_interface);
#endif

/* ---------- public code */

#ifdef TAG_BUILD
/* The node maps were in the regions, before the sections had their own. */
static void render_model_postprocess_unfuck_old_model(render_model_definition *render_model)
{
	match_assert(THIS_FILE, 714, render_model);

	for (long region_index = 0; region_index < render_model->regions.count; region_index++)
	{
		render_model_region *region = TAG_BLOCK_GET_ELEMENT(&render_model->regions, region_index, render_model_region);

		if (render_model->section_groups.count == 0)
		{
			for (long permutation_index = 0; permutation_index < region->permutations.count; permutation_index++)
			{
				render_model_permutation *permutation = TAG_BLOCK_GET_ELEMENT(&region->permutations, permutation_index, render_model_permutation);

				for (long detail_level = 0; detail_level < NUMBER_OF_GEOMETRY_DETAIL_LEVELS; detail_level++)
				{
					long section_index = permutation->section_indices[detail_level];

					if (section_index != NONE)
					{
						render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

						if (section->section_data.count > 0)
						{
							render_model_section_data *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);

							if ((word)region->old_node_map_bounds[1] > 0)
							{
								if (tag_block_resize(&section_data->node_map, (word)region->old_node_map_bounds[1]))
								{
									byte *node_map = TAG_BLOCK_GET_ELEMENT(&render_model->old_node_map, region->old_node_map_bounds[0], byte);

									csmemcpy(section_data->node_map.address, node_map, (word)region->old_node_map_bounds[1]);
								}
								else
								{
									error(_error_silent, "### ERROR tag_block_resize() failed on render model '%s'", render_model->name);
									match_unreachable(THIS_FILE, 755);
								}
							}
						}
					}
				}
			}
		}

		region->old_node_map_bounds[0] = NONE;
		region->old_node_map_bounds[1] = 0;
	}

	if (render_model->section_groups.count == 0)
	{
		if (tag_block_resize(&render_model->section_groups, 1))
		{
			render_model_section_group *section_group = TAG_BLOCK_GET_ELEMENT(&render_model->section_groups, 0, render_model_section_group);

			section_group->detail_level_flags = MASK(NUMBER_OF_GEOMETRY_DETAIL_LEVELS);
		}
		else
		{
			error(_error_silent, "### ERROR tag_block_resize() failed on render model '%s'", render_model->name);
			match_unreachable(THIS_FILE, 781);
		}
	}

	tag_block_delete_all_elements(&render_model->old_node_map);
}

static bool render_model_postprocess_geometry(long tag_index, c_geometry_block_cache_interface *block_cache_interface)
{
	bool success = true;
	render_model_definition *render_model = render_model_definition_get(tag_index);

	render_model_postprocess_unfuck_old_model(render_model);

	for (long section_index = 0; section_index < render_model->sections.count; section_index++)
	{
		render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

		if (section->section_data.count > 0)
		{
			render_model_section_data *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);

			match_assert(THIS_FILE, 850, section_data->node_map.count<=UNSIGNED_CHAR_MAX);
			section->section_info.node_map_size = (byte)section_data->node_map.count;

			for (long bounds_index = 0; bounds_index < section_data->section.visibility_bounds.count; bounds_index++)
			{
				geometry_visibility_bounds *visibility_bounds = TAG_BLOCK_GET_ELEMENT(&section_data->section.visibility_bounds, bounds_index, geometry_visibility_bounds);

				/* an original bug: a byte is never NONE */
				if (visibility_bounds->node_index != NONE)
				{
					if (section->rigid_node_index == NONE)
					{
						visibility_bounds->node_index = *TAG_BLOCK_GET_ELEMENT(&section_data->node_map, visibility_bounds->node_index, byte);
					}
					else
					{
						visibility_bounds->node_index = (byte)section->rigid_node_index;
					}
				}
			}
		}
		else
		{
			error(_error_silent, "### ERROR render model '%s' section #%d has no section data", tag_get_name(tag_index), section_index);
			success = false;
		}
	}

	render_model->runtime_import_info_checksum = NONE;
	if (render_model->import_info.count > 0)
	{
		render_model->runtime_import_info_checksum = tag_import_build_checksum(TAG_BLOCK_GET_ELEMENT(&render_model->import_info, 0, tag_import_info));
		tag_block_delete_all_elements(&render_model->import_info);
	}

	if (success)
	{
		for (long section_index = 0; success && section_index < render_model->sections.count; section_index++)
		{
			render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

			success = success && geometry_section_prepare_for_cache(tag_index, section, sizeof(render_model_section), &section->section_data, &section->block_info, 2, block_cache_interface);
		}
	}

	if (render_model->prt_info.count != 0)
	{
		geometry_vertex_buffer_interface const *vertex_buffer_interface = geometry_vertex_buffer_interface_get();

		if (!vertex_buffer_interface->geometry_is_prebuilt || !vertex_buffer_interface->geometry_is_prebuilt())
		{
			prt_info *prt = TAG_BLOCK_GET_ELEMENT(&render_model->prt_info, 0, prt_info);

			tag_block_resize(&prt->vertex_buffers, 1);

			rasterizer_vertex_buffer *vertex_buffer = TAG_BLOCK_GET_ELEMENT(&prt->vertex_buffers, 0, rasterizer_vertex_buffer);
			s_prt_raw_vertex const *pca_data = (s_prt_raw_vertex const *)TAG_BLOCK_GET_ELEMENT(&prt->raw_pca_data, 0, real);
			rasterizer_vertex_declaration const *declaration = rasterizer_vertex_get_declaration(57);

			geometry_block_info_initialize(&prt->block_info);

			long vertex_count = prt->raw_pca_data.count / 5;

			if (vertex_buffer_interface->vertex_buffer_new(vertex_buffer, declaration, vertex_count, 0, 0, false, NULL, 0, tag_index))
			{
				s_prt_compressed_vertex *data = NULL;
				long data_size;

				if (vertex_buffer_interface->vertex_buffer_lock(vertex_buffer, 0, vertex_count, (void **)&data, &data_size) && data)
				{
					for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
					{
						data[vertex_index].cluster = (short)pca_data[vertex_index].cluster;
						data[vertex_index].weights[0] = compress_real_to_int16_clamp(pca_data[vertex_index].weights[0]);
						data[vertex_index].weights[1] = compress_real_to_int16_clamp(pca_data[vertex_index].weights[1]);
						data[vertex_index].weights[2] = compress_real_to_int16_clamp(pca_data[vertex_index].weights[2]);
						data[vertex_index].weights[3] = compress_real_to_int16_clamp(pca_data[vertex_index].weights[3]);
					}
				}

				vertex_buffer_interface->vertex_buffer_unlock(vertex_buffer);
			}

			if (get_runtime_platform_type() == _runtime_platform_xbox)
			{
				geometry_section_build_block_info(tag_index, &prt->vertex_buffers, &prt->block_info);
				geometry_section_prepare_for_cache(tag_index, prt, sizeof(prt_info), &prt->vertex_buffers, &prt->block_info, 2, block_cache_interface);
			}

			tag_block_delete_all_elements(&prt->raw_pca_data);
		}
	}

	return success;
}

bool render_model_postprocess(long tag_index, bool for_editing)
{
	render_model_definition *render_model = render_model_definition_get(tag_index);
	bool success = true;

	if (!for_editing)
	{
		geometry_postprocess_materials(tag_index, &render_model->materials);

		{
			c_tag_group_dependencies_tracking_suspender tracking_suspender;

			for (long section_index = 0; section_index < render_model->sections.count; section_index++)
			{
				render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

				if (section->section_data.count > 0)
				{
					render_model_section_data *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);

					geometry_postprocess_check_material_transparency(tag_index, &section_data->section, &render_model->materials);
				}
			}
		}

		if (!TEST_BIT(render_model->flags, _render_model_geometry_postprocessed_bit))
		{
			success = render_model_postprocess_geometry(tag_index, NULL);
			if (success)
			{
				render_model->flags |= FLAG(_render_model_geometry_postprocessed_bit);
			}
		}
		else if (render_model->prt_info.count != 0)
		{
			prt_info *prt = TAG_BLOCK_GET_ELEMENT(&render_model->prt_info, 0, prt_info);

			success = success && geometry_section_verify_block_info(tag_index, &prt->vertex_buffers, &prt->block_info);
		}
	}

	return success;
}

void render_model_section_delete(tag_block *block, long section_index)
{
	render_model_section *section = TAG_BLOCK_GET_ELEMENT(block, section_index, render_model_section);

	geometry_cache_block_delete(&section->block_info);
	if (section->section_data.count > 0)
	{
		geometry_delete(&TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data)->section);
	}
}

void render_model_prt_info_delete(tag_block *block, long prt_info_index)
{
	if (block->count > 0)
	{
		prt_info *prt = TAG_BLOCK_GET_ELEMENT(block, 0, prt_info);

		geometry_cache_block_delete(&prt->block_info);
		if (prt->vertex_buffers.count > 0)
		{
			rasterizer_vertex_buffer *vertex_buffer = TAG_BLOCK_GET_ELEMENT(&prt->vertex_buffers, 0, rasterizer_vertex_buffer);

			geometry_vertex_buffer_interface_get()->vertex_buffer_delete(vertex_buffer);
		}
	}
}

bool render_model_postprocess_section(long tag_index, render_model_section *section, bool for_editing)
{
	bool success = true;

	if (!for_editing)
	{
		if (!section->flags.test(_render_model_section_geometry_postprocessed_bit))
		{
			geometry_block_info_initialize(&section->block_info);

			if (section->section_data.count > 0)
			{
				render_model_section_data *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);

				if (section->section_info.geometry_classification >= _geometry_classification_rigid_boned &&
					section_data->node_map.count == 0 &&
					section->section_info.hardware_node_count == 0)
				{
					for (long point_index = 0; point_index < section->section_info.total_vertex_count; point_index++)
					{
						geometry_raw_vertex const *point = TAG_BLOCK_GET_ELEMENT(&section_data->section.raw_vertices, point_index, geometry_raw_vertex);

						match_assert(THIS_FILE, 1074, point->use_new_node_indices);

						if (point->adjusted_compound_node_index == NONE)
						{
							for (long node_index = 0; node_index < MAXIMUM_NODES_PER_GEOMETRY_VERTEX && point->node_indices_NEW[node_index] != NONE; node_index++)
							{
								section->section_info.hardware_node_count = (byte)MAX(point->node_indices_NEW[node_index] + 1, section->section_info.hardware_node_count);
							}
						}
						else
						{
							section->section_info.hardware_node_count = (byte)MAX(point->adjusted_compound_node_index + 1, section->section_info.hardware_node_count);
						}
					}
				}

				section->section_info.geometry_classification = section->geometry_classification;
				if (section->section_info.geometry_classification == k_geometry_classification_unsupported_reimport)
				{
					section->section_info.geometry_classification = _geometry_classification_skinned;
				}

				if (!geometry_postprocess(tag_index, &section_data->section, &section->section_info))
				{
					success = false;
				}
				tag_block_delete_all_elements(&section->section_info.compression_info);

				success = success && geometry_section_build_block_info(tag_index, &section->section_data, &section->block_info);
				if (success)
				{
					section->flags.set(_render_model_section_geometry_postprocessed_bit, true);
				}
			}
			else
			{
				success = false;
			}
		}
		else
		{
			success = success && geometry_section_verify_block_info(tag_index, &section->section_data, &section->block_info);
		}
	}

	return success;
}

bool render_model_build_geometry_blocks(long tag_index, c_geometry_block_cache_interface *block_cache_interface)
{
	bool success = true;
	render_model_definition *render_model = render_model_definition_get(tag_index);

	for (long section_index = 0; section_index < render_model->sections.count; section_index++)
	{
		render_model_section *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

		success &= render_model_postprocess_section(tag_index, section, false);
	}

	success &= render_model_postprocess_geometry(tag_index, block_cache_interface);
	if (success)
	{
		render_model->flags |= FLAG(_render_model_geometry_postprocessed_bit);
	}

	return success;
}
#endif

render_model_section_data const *render_model_section_get_cached_section_data(render_model_section const *section)
{
	render_model_section_data const *section_data = NULL;

	if (!geometry_cache_in_use() || geometry_cache_block_loaded(&section->block_info))
	{
		section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);
	}

	match_vassert(THIS_FILE, 1221, section_data, "render_model_section_data is unavailable (you must load it using geometry_cache_block_load!)");

	return section_data;
}

void render_model_definition_get_node_orientation(render_model_definition const *definition, short node_index, real_orientation *output)
{
	render_model_node const *node = TAG_BLOCK_GET_ELEMENT(&definition->nodes, node_index, render_model_node);

	output->rotation = node->default_rotation;
	output->translation = node->default_translation;
	output->scale = 1.0f;
}

void render_model_flag_deterministic_nodes(long render_model_definition_index, c_static_flags<MAXIMUM_NODES_PER_MODEL> *flags)
{
	render_model_definition const *render_model = render_model_definition_get(render_model_definition_index);

	for (long marker_group_index = 0; marker_group_index < render_model->marker_groups.count; marker_group_index++)
	{
		render_model_marker_group const *marker_group = TAG_BLOCK_GET_ELEMENT(&render_model->marker_groups, marker_group_index, render_model_marker_group);

		for (long marker_index = 0; marker_index < marker_group->markers.count; marker_index++)
		{
			render_model_marker const *marker = TAG_BLOCK_GET_ELEMENT(&marker_group->markers, marker_index, render_model_marker);

			if (marker->node_index >= 0)
			{
				flags->set(marker->node_index, true);
			}
		}
	}

	for (long region_index = 0; region_index < render_model->regions.count; region_index++)
	{
		render_model_region const *region = TAG_BLOCK_GET_ELEMENT(&render_model->regions, region_index, render_model_region);
		byte node_usage_list[MAXIMUM_NODES_PER_MODEL];
		long permutation_index;
		long min_permutation_count;

		csmemset(node_usage_list, 0, sizeof(node_usage_list));

		for (permutation_index = 0; permutation_index < region->permutations.count; permutation_index++)
		{
			render_model_permutation const *permutation = TAG_BLOCK_GET_ELEMENT(&region->permutations, permutation_index, render_model_permutation);
			long lod_number;

			for (lod_number = 0; lod_number < k_max_lod_to_include_in_deterministic_set; lod_number++)
			{
				long section_index = permutation->section_indices[lod_number];

				if (section_index != NONE)
				{
					render_model_section const *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

					if (section->section_data.count > 0)
					{
						render_model_section_data const *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);
						long node_num;

						for (node_num = 0; node_num < section_data->node_map.count; node_num++)
						{
							byte const *node_index_ptr = TAG_BLOCK_GET_ELEMENT(&section_data->node_map, node_num, byte);
							long node_index = *node_index_ptr;

							if (node_index != NONE)
							{
								node_usage_list[node_index]++;
							}
						}
					}
				}
			}
		}

		min_permutation_count = region->permutations.count >> 1;

		for (long node_index = 0; node_index < MAXIMUM_NODES_PER_MODEL; node_index++)
		{
			if (node_usage_list[node_index] > min_permutation_count)
			{
				flags->set(node_index, true);
			}
		}
	}
}

void render_model_flag_sections_which_require_render_only_nodes(long render_model_definition_index, c_static_flags<MAXIMUM_NODES_PER_MODEL> const *render_only_flags, c_static_flags<MAXIMUM_NODES_PER_MODEL> *section_flags)
{
	match_assert(THIS_FILE, 1326, render_only_flags);
	match_assert(THIS_FILE, 1327, section_flags);

	render_model_definition const *render_model = render_model_definition_get(render_model_definition_index);
	long region_index;

	for (region_index = 0; region_index < render_model->regions.count; region_index++)
	{
		render_model_region const *region = TAG_BLOCK_GET_ELEMENT(&render_model->regions, region_index, render_model_region);
		long permutation_index;

		for (permutation_index = 0; permutation_index < region->permutations.count; permutation_index++)
		{
			render_model_permutation const *permutation = TAG_BLOCK_GET_ELEMENT(&region->permutations, permutation_index, render_model_permutation);
			long lod_number;

			for (lod_number = 0; lod_number < NUMBEROF(permutation->section_indices); lod_number++)
			{
				long section_index = permutation->section_indices[lod_number];

				if (section_index != NONE && !section_flags->test(section_index))
				{
					render_model_section const *section = TAG_BLOCK_GET_ELEMENT(&render_model->sections, section_index, render_model_section);

					if (section->section_data.count > 0)
					{
						render_model_section_data const *section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, render_model_section_data);
						long node_num;

						for (node_num = 0; node_num < section_data->node_map.count; node_num++)
						{
							byte const *node_index_ptr = TAG_BLOCK_GET_ELEMENT(&section_data->node_map, node_num, byte);
							long node_index = *node_index_ptr;

							if (node_index != NONE && node_index < MAXIMUM_NODES_PER_MODEL && render_only_flags->test(node_index))
							{
								if (!section_flags->test(section_index))
								{
									section_flags->set(section_index, true);

									if (lod_number < k_max_lod_to_include_in_deterministic_set)
									{
										render_model_node const *node = TAG_BLOCK_GET_ELEMENT(&render_model->nodes, node_index, render_model_node);

										error(_error_silent, "###PERF WARNING: Model:%s, Region:%s Perm:%s LOD:%i uses render-only node #%i (%s)\n",
											tag_get_name(render_model_definition_index),
											region->name.get_string(),
											permutation->name.get_string(),
											lod_number + 1,
											node_index,
											node->name.get_string());
									}
								}
							}
						}
					}
				}
			}
		}
	}
}
