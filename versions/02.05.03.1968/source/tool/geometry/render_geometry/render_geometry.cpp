/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/progress.h"
#include "errors/error_report.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "tag_files/tag_group_tags.h"
#include "tool/geometry/connected_geometry/connected_geometry.h"
#include "tool/geometry/render_geometry/render_geometry.h"
#include "tool/geometry/structure_geometry/structure_builder.h"

/* ---------- constants */

#define THIS_FILE "geometry\\render_geometry\\render_geometry.cpp"

long const render_triangle_vertex_table[NUMBER_OF_RENDER_SIDES][3] =
{
	{ 0, 1, 2 },
	{ 0, 2, 1 }
};

long const render_triangle_edge_table[NUMBER_OF_RENDER_SIDES][3] =
{
	{ 0, 1, 2 },
	{ 2, 1, 0 }
};

char const *const error_name_open_edge = "open edge";
char const *const error_name_open_edge_multiple_regions = "open edge - adjacent to multiple regions";
char const *const error_name_open_edge_multiple_sections = "open edge - adjacent to two or more triangles from the same section";
char const *const error_name_open_edge_inconsistent_windings = "open edge - inconsistent windings";

/* ---------- code */

// Each function that is still missing has a line below, in the order of the original source (by the lines of its assertions).
// The agent of the part (43: part 1, 44: part 2, 45: part 3, 46: part 4) replaces the line by the function.

render_geometry::render_geometry()
{
	csmemset(name, 0, sizeof(name));
	geometry = NULL;
	builder = NULL;
	error_state = NULL;
	status_flags = 0;
	optimizations.build_compound_nodes = true;
	optimizations.sort_points_by_node = true;
	optimizations.optimize_triangle_strips = true;
	optimizations.section_node_maps_include_split_node_indices = true;
	optimizations.node_weight_denominator = 10;
	optimizations.strip_cache_size = 16;
}

render_geometry::~render_geometry()
{
}

// part 1: void render_geometry::setup(connected_geometry const *geometry, structure_builder const *builder, error_report_state *error_state)

bool render_geometry::process(unsigned long tag_group)
{
	long section_count = 0;

	match_assert(THIS_FILE, 217, geometry);
	match_assert(THIS_FILE, 218, status_flags==0);
	assert_connected_geometry_is_valid();

	node_relative = false;

	switch (tag_group)
	{
	case STRUCTURE_BSP_TAG:
		match_assert(THIS_FILE, 226, builder);
		match_assert(THIS_FILE, 227, builder->not_in_world_section_index==(geometry->sections.count - 1));
		match_assert(THIS_FILE, 228, builder->sky_section_index==(geometry->sections.count - 2));
		match_assert(THIS_FILE, 229, builder->clusters.count==(geometry->sections.count - 2));
		match_assert(THIS_FILE, 230, geometry->regions.count==geometry->sections.count);
		match_assert(THIS_FILE, 231, geometry->nodes.count==0);
		match_vassert(THIS_FILE, 232, geometry->forced_geometry_classification == _geometry_classification_worldspace, "geometry->forced_geometry_classification==_geometry_classification_world");
		match_assert(THIS_FILE, 233, TEST_FLAG(geometry->parameter_flags, _connected_geometry_parameter_ignore_LODs_bit));

		has_shadow_manifolds = false;
		has_permutations = false;
		has_skinning = false;
		has_levels_of_detail = false;
		has_points = false;
		has_subclusters = true;
		has_dsq_info = false;
		has_open_edges = true;
		sky_section_index = builder->sky_section_index;
		section_count = geometry->sections.count - 2;
		break;

	case RENDER_MODEL_DEFINITION_TAG:
		match_assert(THIS_FILE, 246, builder==NULL);
		match_assert(THIS_FILE, 247, geometry->regions.count<=geometry->sections.count);
		match_assert(THIS_FILE, 248, geometry->nodes.count>0);
		match_assert(THIS_FILE, 249, geometry->forced_geometry_classification==NONE);
		match_assert(THIS_FILE, 250, !TEST_FLAG(geometry->parameter_flags, _connected_geometry_parameter_ignore_LODs_bit));

		has_shadow_manifolds = true;
		has_permutations = true;
		has_skinning = true;
		has_levels_of_detail = true;
		has_points = true;
		has_subclusters = false;
		has_dsq_info = true;
		has_open_edges = false;
		sky_section_index = NONE;
		section_count = geometry->sections.count;
		break;

	default:
		match_unreachable(THIS_FILE, 263);
	}

	if (!connected_geometry_valid_for_tag(tag_group))
	{
		return false;
	}

	build_geometry(section_count);
	build_section_groups();
	build_node_maps(MAXIMUM_NODES_PER_RENDER_MODEL, MAXIMUM_NODES_PER_RENDER_SECTION);
	build_vertex_info();
	status_update(_render_geometry_status_assigned_software_transform_flags_bit, false);
	build_triangle_strips();
	build_centroids_and_bounds();
	build_marker_groups();
	build_edges();
	build_region_adjacencies();
	build_geometry_classifications();
	clean_shadow_manifolds();
	clean_region_adjacencies();
	build_shared_edge_groups();
	merge_section_geometry();
	build_points();
	build_rigid_plane_groups();
	build_dsq_info();
	build_strip_segments_and_subclusters();

	if (!valid_for_tag(tag_group))
	{
		return false;
	}

	if (TEST_FLAG(geometry->parameter_flags, _connected_geometry_parameter_verbose_bit))
	{
		print_section_diagnostics();
	}

	return true;
}

// part 1: void render_geometry::report_summary(render_geometry_summary *out_summary) const

void render_geometry::build_geometry(long section_count)
{
	match_assert(THIS_FILE, 415, status_flags==0);
	match_assert(THIS_FILE, 416, geometry);

	build_sections(section_count);
	build_regions();
	build_materials();
	assign_subclusters_to_triangles();

	status_update(_render_geometry_status_built_geometry_bit, true);
}

void render_geometry::build_sections(long section_count)
{
	progress_new("building render sections");

	connected_vertex_mappings.resize_fill(geometry->vertices.count, NONE);
	connected_triangle_mappings.resize_fill(geometry->triangles.count, NONE);
	connected_edge_mappings.resize_fill(geometry->edges.count, NONE);
	sections.resize_fill(section_count, NONE);

	for (long section_index = 0; section_index < sections.count; section_index++)
	{
		connected_section const *c_section = geometry->sections.get_element(section_index);
		render_section *section = sections.get_element(section_index);
		array_template<long> connected_triangle_indices;
		long index;
		long part_index;

		progress_update(section_index, section_count);

		section->geometry_classification = NONE;
		section->flags = FLAG(_render_section_valid_shadow_manifold_bit);
		section->dsq_info.valid = false;
		section->unknown_4c = NONE;
		section->connected_material_part_indices.resize_fill(geometry->materials.count, NONE);

		connected_triangle_indices.resize_fill(c_section->triangle_count, NONE);
		for (index = 0; index < c_section->triangle_count; index++)
		{
			connected_triangle_indices.element(index) = c_section->first_triangle_index + index;
		}
		connected_triangle_indices.sort(compare_connected_triangle_indices_by_material, this);

		part_index = NONE;
		for (index = 0; index < c_section->triangle_count; index++)
		{
			part_index = process_connected_triangle(section_index, part_index, connected_triangle_indices.element(index));
		}

		sort_section_parts_by_type(section_index);

		long first_vertex_index = 0;
		long first_triangle_index = 0;

		for (part_index = 0; part_index < section->parts.count; part_index++)
		{
			render_part *part = section->parts.get_element(part_index);

			part->section_first_vertex_index = first_vertex_index;
			part->section_first_triangle_index = first_triangle_index;
			part->vertex_count = part->vertices.count;
			part->triangle_count = part->triangles.count;
			first_vertex_index += part->vertex_count;
			first_triangle_index += part->triangle_count;
		}

		for (part_index = 0; part_index < section->parts.count; part_index++)
		{
			assign_part_triangle_rigid_node_indices(section_index, part_index);
		}
	}

	progress_done();
}

// part 3: long render_geometry::process_connected_triangle(long section_index, long part_index, long connected_triangle_index)

// part 2: void render_geometry::build_node_influences(long const *node_indices, real const *node_weights, long count, array_template<render_compound_node_influence> *out_influences) const

// part 2: long render_geometry::smash_node_influences(long *node_indices, real *node_weights, long count)

// part 2: void render_geometry::sort_section_parts_by_type(long section_index)

// part 2: void render_geometry::assign_part_triangle_rigid_node_indices(long section_index, long part_index)

// part 3: void render_geometry::build_regions()

// part 3: void render_geometry::build_materials()

// part 1: void render_geometry::assign_subclusters_to_triangles()

void render_geometry::build_section_groups()
{
	unsigned long processed_LOD_flags = 0;

	progress_new("building section/LOD groups");

	for (long LOD_index = 0; LOD_index < MAXIMUM_LOD_SECTIONS_PER_CONNECTED_PERMUTATION; LOD_index++)
	{
		progress_update(LOD_index, MAXIMUM_LOD_SECTIONS_PER_CONNECTED_PERMUTATION);

		if (!TEST_FLAG(processed_LOD_flags, LOD_index))
		{
			long section_group_index = section_groups.new_element_index();
			render_section_group *section_group = section_groups.get_element(section_group_index);
			long section_index;

			if (has_levels_of_detail)
			{
				for (section_index = 0; section_index < sections.count; section_index++)
				{
					connected_section const *c_section = geometry->sections.get_element(section_index);

					if (TEST_FLAG(c_section->valid_LOD_flags, LOD_index))
					{
						for (long bit = 0; bit < MAXIMUM_LOD_SECTIONS_PER_CONNECTED_PERMUTATION; bit++)
						{
							if (TEST_FLAG(c_section->valid_LOD_flags, bit))
							{
								SET_FLAG(section_group->level_of_detail_flags, bit, true);
							}
						}
					}
				}
			}

			for (section_index = 0; section_index < sections.count; section_index++)
			{
				connected_section const *c_section = geometry->sections.get_element(section_index);

				if (!has_levels_of_detail || (section_group->level_of_detail_flags & c_section->valid_LOD_flags))
				{
					render_section *section = sections.get_element(section_index);

					section_group->section_indices.new_element() = section_index;
					match_assert(THIS_FILE, 1156, section->section_group_index==NONE);
					section->section_group_index = section_group_index;
				}
			}

			processed_LOD_flags |= section_group->level_of_detail_flags;
		}

		if (!has_levels_of_detail)
		{
			break;
		}
	}

	progress_done();

	status_update(_render_geometry_status_built_section_groups_bit, has_levels_of_detail);
}

void render_geometry::build_node_maps(long maximum_nodes_per_model, long maximum_nodes_per_section)
{
	long invalid_section_index = NONE;

	if (has_skinning)
	{
		progress_new("building node maps");

		match_assert(THIS_FILE, 1190, geometry->nodes.count<=maximum_nodes_per_model);

		for (long section_group_index = 0; section_group_index < section_groups.count && !node_relative; section_group_index++)
		{
			render_section_group *section_group = section_groups.get_element(section_group_index);

			progress_update(section_group_index, section_groups.count);

			build_compound_nodes(section_group_index);
			prioritize_and_sort_compound_nodes(section_group_index);

			if (geometry->nodes.count + section_group->compound_nodes.count > maximum_nodes_per_section)
			{
				long iteration = 0;
				long index;
				bool dirty;

				for (index = 0; index < section_group->section_indices.count; index++)
				{
					build_section_node_map(section_group_index, section_group->section_indices.element(index));
				}

				long compound_node_limit = split_compound_nodes(section_group_index, FLOOR(maximum_nodes_per_model - geometry->nodes.count, 0));

				do
				{
					dirty = false;

					for (index = 0; index < section_group->section_indices.count; index++)
					{
						long section_index = section_group->section_indices.element(index);
						render_section *section = sections.get_element(section_index);

						sort_section_node_map(section_group_index, section_index);

						if (section->node_map.count > 0)
						{
							long last_node_index = section->node_map.element(section->node_map.count - 1);

							if (last_node_index < maximum_nodes_per_section)
							{
								// all nodes of the section fit without a map
								section->unknown_4c = last_node_index + 1;
								section->node_map.clear();
								section->inverse_node_map.clear();
							}
							else
							{
								section->unknown_4c = section->node_map.count;

								if (section->node_map.count > maximum_nodes_per_section)
								{
									long node_index = section->node_map.element(maximum_nodes_per_section);

									if (node_index >= geometry->nodes.count)
									{
										long compound_node_index = node_index - geometry->nodes.count;

										match_assert(THIS_FILE, 1273, compound_node_index<section_group->compound_nodes.count);
										compound_node_limit = MIN(compound_node_limit, compound_node_index);
										dirty = true;
									}
									else
									{
										node_relative = true;
										invalid_section_index = section_index;
										break;
									}
								}
							}
						}
					}

					if (!node_relative)
					{
						assert_compound_nodes_are_valid(section_group_index);

						if (dirty)
						{
							match_assert(THIS_FILE, 1295, compound_node_limit>=0 && compound_node_limit<section_group->compound_nodes.count);
							compound_node_limit = split_compound_nodes(section_group_index, compound_node_limit);
						}

						iteration++;
						match_vassert(THIS_FILE, 1303, iteration < maximum_nodes_per_model, "failed to build node maps - infinite loop encountered");

						if (optimizations.section_node_maps_include_split_node_indices)
						{
							match_assert(THIS_FILE, 1308, iteration<=2);
							match_assert(THIS_FILE, 1309, iteration<=1 || !dirty);
						}
					}
				}
				while (!node_relative && dirty);
			}
		}

		progress_done();
	}

	if (node_relative)
	{
		render_section const *invalid_section = sections.get_element(invalid_section_index);
		connected_section const *c_section = geometry->sections.get_element(invalid_section_index);
		char message[4096];
		long index;

		csnzprintf(message, sizeof(message), "%s has too many non-splittable nodes - model will not animate:", c_section->name);

		for (index = 0; index < invalid_section->node_map.count; index++)
		{
			long node_index = invalid_section->node_map.element(index);

			if (node_index >= geometry->nodes.count)
			{
				break;
			}

			csnzappendf(message, sizeof(message), "\r\n\t'%s'", geometry->nodes.get_element(node_index)->name);
		}

		match_report_warning(THIS_FILE, 1352)(error_state, message, "");

		// all vertices follow the first node
		for (long section_index = 0; section_index < sections.count; section_index++)
		{
			render_section *section = sections.get_element(section_index);

			section->unknown_4c = 0;
			section->inverse_node_map.clear();
			section->node_map.clear();

			for (long part_index = 0; part_index < section->parts.count; part_index++)
			{
				render_part *part = section->parts.get_element(part_index);

				csmemset(part->centroid_node_indices, NONE, sizeof(part->centroid_node_indices));
				csmemset(part->centroid_node_weights, 0, sizeof(part->centroid_node_weights));
				part->centroid_node_indices[0] = 0;
				part->centroid_node_weights[0] = 1.0f;

				for (long vertex_index = 0; vertex_index < part->vertices.count; vertex_index++)
				{
					render_vertex *vertex = part->vertices.get_element(vertex_index);

					csmemset(vertex->node_indices, NONE, sizeof(vertex->node_indices));
					csmemset(vertex->node_weights, 0, sizeof(vertex->node_weights));
					vertex->node_indices[0] = 0;
					vertex->node_weights[0] = 1.0f;
					vertex->compound_node_index = NONE;
				}

				for (long triangle_index = 0; triangle_index < part->triangles.count; triangle_index++)
				{
					part->triangles.element(triangle_index).rigid_node_index = 0;
				}
			}
		}

		for (long section_group_index = 0; section_group_index < section_groups.count; section_group_index++)
		{
			section_groups.element(section_group_index).compound_nodes.clear();
		}
	}

	status_update(_render_geometry_status_built_node_maps_bit, has_skinning);
}

void render_geometry::build_compound_nodes(long section_group_index)
{
	if (optimizations.build_compound_nodes)
	{
		render_section_group *section_group = section_groups.get_element(section_group_index);
		array_template<render_compound_node> compound_nodes;
		array_template<long> inverse_map_table;
		array_template<long> forward_map_table;
		long index;

		for (index = 0; index < section_group->section_indices.count; index++)
		{
			render_section *section = sections.get_element(section_group->section_indices.element(index));

			for (long part_index = 0; part_index < section->parts.count; part_index++)
			{
				render_part *part = section->parts.get_element(part_index);

				for (long vertex_index = 0; vertex_index < part->vertices.count; vertex_index++)
				{
					render_vertex *vertex = part->vertices.get_element(vertex_index);

					if (vertex->node_indices[1] != NONE)
					{
						long compound_node_index = compound_nodes.new_element_index();

						vertex->compound_node_index = compound_node_index;

						render_compound_node *compound_node = compound_nodes.get_element(compound_node_index);

						compound_node->priority = 0.0f;

						for (long influence_index = 0; influence_index < NUMBEROF(vertex->node_indices) && vertex->node_indices[influence_index] != NONE; influence_index++)
						{
							render_compound_node_influence &influence = compound_node->influences.new_element();

							influence.node_index = vertex->node_indices[influence_index];
							influence.node_weight = vertex->node_weights[influence_index];
						}

						compound_node->influences.sort(compare_compound_node_influences_by_node_index, this);
					}
				}
			}
		}

		compound_nodes.map_sort(compare_compound_nodes_by_priority_and_influences, this, &inverse_map_table, &forward_map_table);

		render_compound_node *previous_compound_node = NULL;
		long new_compound_node_index = NONE;

		for (index = 0; index < compound_nodes.count; index++)
		{
			render_compound_node const *compound_node = compound_nodes.get_element(index);
			bool duplicate = false;

			if (previous_compound_node && compound_node->influences.count == previous_compound_node->influences.count)
			{
				duplicate = true;

				for (long influence_index = 0; influence_index < compound_node->influences.count; influence_index++)
				{
					render_compound_node_influence const *influence = compound_node->influences.get_element(influence_index);
					render_compound_node_influence const *previous_influence = previous_compound_node->influences.get_element(influence_index);

					if (influence->node_index != previous_influence->node_index || influence->node_weight != previous_influence->node_weight)
					{
						duplicate = false;
						break;
					}
				}
			}

			if (!duplicate)
			{
				new_compound_node_index = section_group->compound_nodes.new_element_index();
				previous_compound_node = section_group->compound_nodes.get_element(new_compound_node_index);
				previous_compound_node->priority = 0.0f;
				previous_compound_node->influences.copy_from(&compound_node->influences);
			}

			forward_map_table.element(inverse_map_table.element(index)) = new_compound_node_index;
		}

		compound_nodes.clear();

		inverse_map_table.clear();
		inverse_map_table.resize_fill(section_group->compound_nodes.count, NONE);

		for (index = 0; index < forward_map_table.count; index++)
		{
			long compound_node_index = forward_map_table.element(index);

			if (compound_node_index != NONE)
			{
				inverse_map_table.element(compound_node_index) = index;
			}
		}

		remap_vertex_compound_node_indices(section_group_index, &forward_map_table);
	}
}

// part 1: void render_geometry::remap_vertex_compound_node_indices(long section_group_index, array_template<long> const *forward_map_table)

// part 2: void render_geometry::prioritize_and_sort_compound_nodes(long section_group_index)

// part 3: long render_geometry::split_compound_nodes(long section_group_index, long maximum_compound_node_count)

// part 1: void render_geometry::build_section_node_map(long section_group_index, long section_index)

// part 2: void render_geometry::sort_section_node_map(long section_group_index, long section_index)

// part 2: void render_geometry::build_vertex_info()

// part 1: void render_geometry::build_section_vertex_info(long section_index)

// part 1: void render_geometry::build_part_vertex_info(long section_index, long part_index)

// part 2: void render_geometry::assign_software_transform_flags()

// part 3: void render_geometry::build_triangle_strips()

// part 2: void render_geometry::build_part_triangle_strip(long section_index, long part_index)

// part 1: long render_geometry::find_triangle_in_strip(long section_index, long part_index, long strip_index) const

// part 3: void render_geometry::sort_part_vertices_in_strip_order(long section_index, long part_index)

// part 2: void render_geometry::sort_part_triangles_in_strip_order(long section_index, long part_index)

// part 1: void render_geometry::remap_connected_triangle_mappings(long section_index, long part_index, array_template<long> const *forward_map_table)

// part 1: void render_geometry::build_part_strip_triangle_designators(long section_index, long part_index)

// part 2: void render_geometry::build_centroids_and_bounds()

// part 3: void render_geometry::build_marker_groups()

void render_geometry::build_edges()
{
	progress_new("processing connected edges");

	for (long connected_edge_index = 0; connected_edge_index < geometry->edges.count; connected_edge_index++)
	{
		progress_update(connected_edge_index, geometry->edges.count);
		process_connected_edge(connected_edge_index);
	}

	progress_done();

	sort_manifold_edges();
	build_implicit_and_explicit_edges();

	status_update(_render_geometry_status_built_edges_bit, true);
}

void render_geometry::process_connected_edge(long connected_edge_index)
{
	array_template<render_triangle_reference> triangle_references;
	bool ignore_open_edges = collect_triangle_references_from_connected_edge(connected_edge_index, &triangle_references);

	update_section_adjacent_section_indices(connected_edge_index, &triangle_references, false);
	build_manifold_edges_and_delete_references(connected_edge_index, &triangle_references);
	update_section_adjacent_section_indices(connected_edge_index, &triangle_references, true);
	add_triangle_references_to_region_adjacency(connected_edge_index, &triangle_references, ignore_open_edges);
}

// part 2: bool render_geometry::collect_triangle_references_from_connected_edge(long connected_edge_index, array_template<render_triangle_reference> *out_triangle_references) const

// part 1: void render_geometry::update_section_adjacent_section_indices(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, bool shadow_casting)

// part 2: void render_geometry::build_manifold_edges_and_delete_references(long connected_edge_index, array_template<render_triangle_reference> *triangle_references)

void render_geometry::add_triangle_references_to_region_adjacency(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, bool ignore_open_edges)
{
	match_assert(THIS_FILE, 3310, triangle_references);

	if (triangle_references->count > 0)
	{
		array_template<long> adjacent_region_indices;
		array_template<render_triangle_reference> open_triangle_references;
		bool inconsistent_windings = false;
		long report_index = NONE;
		long index;

		find_adjacent_regions_from_triangle_references(connected_edge_index, triangle_references, &adjacent_region_indices, &open_triangle_references);

		if (open_triangle_references.count > 0)
		{
			for (index = 0; index < open_triangle_references.count; index++)
			{
				render_triangle_reference const *triangle_reference = open_triangle_references.get_element(index);

				if (has_open_edges)
				{
					add_open_triangle_reference_to_section(connected_edge_index, triangle_reference);
				}
				else
				{
					connected_triangle const *c_triangle = geometry->triangles.get_element(triangle_reference->connected_triangle_index);
					render_section *section = sections.get_element(c_triangle->section_index);

					SET_FLAG(section->flags, _render_section_valid_shadow_manifold_bit, false);
					SET_FLAG(section->flags, _render_section_open_edges_bit, true);
				}
			}

			render_triangle_reference const *open_triangle_reference = open_triangle_references.get_element(0);
			connected_triangle const *open_c_triangle = geometry->triangles.get_element(open_triangle_reference->connected_triangle_index);
			connected_section const *open_c_section = geometry->sections.get_element(open_c_triangle->section_index);

			error_state->set_category_generation_flags(error_name_open_edge_multiple_sections, FLAG(_error_report_generation_silent_bit));
			report_index = match_report_warning(THIS_FILE, 3356)(error_state, error_name_open_edge_multiple_sections, "edge #%d is adjacent to two or more triangles from section '%s'", connected_edge_index, open_c_section->name);
		}

		if (adjacent_region_indices.count > 1)
		{
			long lower_region_index = adjacent_region_indices.element(0);
			long upper_region_index = adjacent_region_indices.element(1);
			bool lower_region_reversed = false;
			bool upper_region_reversed = false;
			bool lower_region_found = false;
			bool upper_region_found = false;

			for (index = 0; index < triangle_references->count; index++)
			{
				render_triangle_reference const *triangle_reference = triangle_references->get_element(index);
				connected_triangle const *c_triangle = geometry->triangles.get_element(triangle_reference->connected_triangle_index);
				connected_section const *c_section = geometry->sections.get_element(c_triangle->section_index);
				long region_index = c_section->region_index;
				bool reversed = TRIANGLE_DESIGNATOR_REVERSED(triangle_reference->triangle_designator);

				if (region_index == lower_region_index)
				{
					if (!lower_region_found)
					{
						lower_region_reversed = reversed;
						lower_region_found = true;
					}
					else if (lower_region_reversed != reversed)
					{
						inconsistent_windings = true;
						break;
					}
				}

				if (region_index == upper_region_index)
				{
					if (!upper_region_found)
					{
						upper_region_reversed = reversed;
						upper_region_found = true;
					}
					else if (upper_region_reversed != reversed)
					{
						inconsistent_windings = true;
						break;
					}
				}
			}

			match_assert(THIS_FILE, 3413, lower_region_found && upper_region_found);

			if (lower_region_reversed == upper_region_reversed)
			{
				inconsistent_windings = true;
			}
		}

		if (adjacent_region_indices.count == 1 || adjacent_region_indices.count > 2 || inconsistent_windings)
		{
			for (index = 0; index < triangle_references->count; index++)
			{
				render_triangle_reference const *triangle_reference = triangle_references->get_element(index);

				if (has_open_edges)
				{
					add_open_triangle_reference_to_section(connected_edge_index, triangle_reference);
				}
				else
				{
					connected_triangle const *c_triangle = geometry->triangles.get_element(triangle_reference->connected_triangle_index);
					render_section *section = sections.get_element(c_triangle->section_index);

					SET_FLAG(section->flags, _render_section_valid_shadow_manifold_bit, false);
					SET_FLAG(section->flags, _render_section_open_edges_bit, true);
				}
			}

			if (adjacent_region_indices.count == 1)
			{
				if (!ignore_open_edges)
				{
					connected_region const *c_region = geometry->regions.get_element(adjacent_region_indices.element(0));

					error_state->set_category_generation_flags(error_name_open_edge, FLAG(_error_report_generation_silent_bit));
					report_index = match_report_warning(THIS_FILE, 3457)(error_state, error_name_open_edge, "edge #%d is open and adjacent to region '%s'", connected_edge_index, c_region->name);
				}
			}
			else if (adjacent_region_indices.count > 2)
			{
				long region_index0 = adjacent_region_indices.element(0);
				long region_index1 = adjacent_region_indices.element(1);
				long region_index2 = adjacent_region_indices.element(2);
				connected_region const *c_region0 = geometry->regions.get_element(region_index0);
				connected_region const *c_region1 = geometry->regions.get_element(region_index1);
				connected_region const *c_region2 = geometry->regions.get_element(region_index2);

				error_state->set_category_generation_flags(error_name_open_edge_multiple_regions, FLAG(_error_report_generation_silent_bit));
				report_index = match_report_warning(THIS_FILE, 3478)(error_state, error_name_open_edge_multiple_regions, "edge #%d is adjacent to %d regions ('%s', '%s', '%s', ...)", connected_edge_index, adjacent_region_indices.count, c_region0->name, c_region1->name, c_region2->name);
			}
			else if (inconsistent_windings)
			{
				error_state->set_category_generation_flags(error_name_open_edge_inconsistent_windings, FLAG(_error_report_generation_silent_bit));
				report_index = match_report_warning(THIS_FILE, 3490)(error_state, error_name_open_edge_inconsistent_windings, "edge #%d is open because triangles have inconsistent winding order", connected_edge_index);
			}
			else
			{
				match_unreachable(THIS_FILE, 3497);
			}

			triangle_references->clear();
		}
		else if (adjacent_region_indices.count == 2)
		{
			long lower_region_index = adjacent_region_indices.element(0);
			long upper_region_index = adjacent_region_indices.element(1);
			long region_adjacency_index = get_or_add_new_region_adjacency_index(lower_region_index, upper_region_index);
			render_region_adjacency *region_adjacency = region_adjacencies.get_element(region_adjacency_index);
			render_shared_edge *shared_edge = region_adjacency->shared_edges.get_new_element();

			match_assert(THIS_FILE, 3511, triangle_references->count>1);

			shared_edge->connected_edge_index = connected_edge_index;
			shared_edge->adjacent_triangle_references.copy_from(triangle_references);
			shared_edge->backward_shared_edge_index = NONE;
			shared_edge->forward_shared_edge_index = NONE;
		}
		else
		{
			match_assert(THIS_FILE, 3520, triangle_references->count==0);
		}

		if (report_index != NONE)
		{
			geometry->error_add_edge(report_index, error_state, connected_edge_index, global_real_argb_red);
		}
	}
}

// part 3: void render_geometry::find_adjacent_regions_from_triangle_references(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, array_template<long> *out_adjacent_region_indices, array_template<render_triangle_reference> *out_open_triangle_references) const

// part 3: void render_geometry::add_open_triangle_reference_to_section(long connected_edge_index, render_triangle_reference const *open_triangle_reference)

// part 2: void render_geometry::sort_manifold_edges()

// part 3: void render_geometry::build_implicit_and_explicit_edges()

// part 2: void render_geometry::add_explicit_edge_to_section(long section_index, long manifold_edge_index)

void render_geometry::build_region_adjacencies()
{
	presort_region_adjacencies();

	if (has_permutations)
	{
		array_template<unsigned long> processed_section_pairs;
		array_template<unsigned long> adjacent_section_pairs;

		mark_invalid_section_pairs();

		adjacent_section_pairs.resize_fill(sections.count * (sections.count - 1) / 2, 0);

		for (long section_index = 0; section_index < sections.count; section_index++)
		{
			render_section const *section = sections.get_element(section_index);

			for (long index = 0; index < section->adjacent_shadow_casting_section_indices.count; index++)
			{
				long adjacent_section_index = section->adjacent_shadow_casting_section_indices.element(index);
				render_section const *adjacent_section = sections.get_element(adjacent_section_index);

				section_pair_set_flag(&adjacent_section_pairs, section_index, adjacent_section_index, true);
				match_assert(THIS_FILE, 3897, geometry->check_index_reference_exists(&adjacent_section->adjacent_shadow_casting_section_indices, section_index));
			}
		}

		progress_new("building region-adjacencies");

		processed_section_pairs.copy_from(&invalid_section_pairs);

		for (long region_adjacency_index = 0; region_adjacency_index < region_adjacencies.count; region_adjacency_index++)
		{
			progress_update(region_adjacency_index, region_adjacencies.count);
			build_region_adjacency_invalid_permutation_pairs(region_adjacency_index);
			build_region_adjacency_shared_edge_section_sets(region_adjacency_index, &processed_section_pairs, &adjacent_section_pairs);
		}

		progress_done();
	}

	status_update(_render_geometry_status_built_region_adjacencies_bit, true);
}

// part 2: void render_geometry::presort_region_adjacencies()

// part 2: void render_geometry::mark_invalid_section_pairs()

// part 2: void render_geometry::build_region_adjacency_invalid_permutation_pairs(long region_adjacency_index)

void render_geometry::build_region_adjacency_shared_edge_section_sets(long region_adjacency_index, array_template<unsigned long> *processed_section_pairs, array_template<unsigned long> const *adjacent_section_pairs)
{
	render_region_adjacency *region_adjacency = region_adjacencies.get_element(region_adjacency_index);
	render_region const *lower_region = regions.get_element(region_adjacency->lower_region_index);
	render_region const *upper_region = regions.get_element(region_adjacency->upper_region_index);

	for (long first_lower_index = 0; first_lower_index < lower_region->section_indices.count; first_lower_index++)
	{
		for (long first_upper_index = 0; first_upper_index < upper_region->section_indices.count; first_upper_index++)
		{
			long first_lower_section_index = lower_region->section_indices.element(first_lower_index);
			long first_upper_section_index = upper_region->section_indices.element(first_upper_index);

			if (!section_pair_test_flag(processed_section_pairs, first_lower_section_index, first_upper_section_index) &&
				section_pair_test_flag(adjacent_section_pairs, first_lower_section_index, first_upper_section_index))
			{
				render_shared_edge_section_set *section_set = region_adjacency->shared_edge_section_sets.get_new_element();
				long lower_index;
				long upper_index;
				long index;

				// the other sections that share edges with one of these two
				for (lower_index = first_lower_index; lower_index < lower_region->section_indices.count; lower_index++)
				{
					for (upper_index = first_upper_index; upper_index < upper_region->section_indices.count; upper_index++)
					{
						long lower_section_index = lower_region->section_indices.element(lower_index);
						long upper_section_index = upper_region->section_indices.element(upper_index);

						if (upper_index == first_upper_index)
						{
							if (!section_pair_test_flag(processed_section_pairs, lower_section_index, first_upper_section_index) &&
								section_pair_test_flag(adjacent_section_pairs, lower_section_index, first_upper_section_index))
							{
								section_set->lower_section_references.get_new_element()->section_index = lower_section_index;
							}
						}

						if (lower_index == first_lower_index)
						{
							if (!section_pair_test_flag(processed_section_pairs, first_lower_section_index, upper_section_index) &&
								section_pair_test_flag(adjacent_section_pairs, first_lower_section_index, upper_section_index))
							{
								section_set->upper_section_references.get_new_element()->section_index = upper_section_index;
							}
						}
					}
				}

				for (lower_index = 0; lower_index < section_set->lower_section_references.count; lower_index++)
				{
					for (upper_index = 0; upper_index < section_set->upper_section_references.count; upper_index++)
					{
						render_shared_edge_section_reference const *lower_section_reference = section_set->lower_section_references.get_element(lower_index);
						render_shared_edge_section_reference const *upper_section_reference = section_set->upper_section_references.get_element(upper_index);

						section_pair_set_flag(processed_section_pairs, lower_section_reference->section_index, upper_section_reference->section_index, true);
					}
				}

				render_shared_edge_section_reference const *first_section_reference = section_set->lower_section_references.get_element(0);

				for (index = 0; index < region_adjacency->shared_edges.count; index++)
				{
					render_shared_edge const *shared_edge = region_adjacency->shared_edges.get_element(index);

					if (find_first_triangle_reference_index_by_section(&shared_edge->adjacent_triangle_references, first_section_reference->section_index, true) != NONE)
					{
						section_set->shared_edge_indices.new_element() = index;
					}
				}

				for (lower_index = 0; lower_index < section_set->lower_section_references.count; lower_index++)
				{
					render_shared_edge_section_reference *section_reference = section_set->lower_section_references.get_element(lower_index);

					section_reference->triangle_reference_indices.resize_fill(section_set->shared_edge_indices.count, NONE);

					for (index = 0; index < section_set->shared_edge_indices.count; index++)
					{
						render_shared_edge const *shared_edge = region_adjacency->shared_edges.get_element(section_set->shared_edge_indices.element(index));
						long triangle_reference_index = find_first_triangle_reference_index_by_section(&shared_edge->adjacent_triangle_references, section_reference->section_index, true);

						match_assert(THIS_FILE, 4210, triangle_reference_index!=NONE);
						section_reference->triangle_reference_indices.element(index) = triangle_reference_index;
					}
				}

				for (upper_index = 0; upper_index < section_set->upper_section_references.count; upper_index++)
				{
					render_shared_edge_section_reference *section_reference = section_set->upper_section_references.get_element(upper_index);

					section_reference->triangle_reference_indices.resize_fill(section_set->shared_edge_indices.count, NONE);

					for (index = 0; index < section_set->shared_edge_indices.count; index++)
					{
						render_shared_edge const *shared_edge = region_adjacency->shared_edges.get_element(section_set->shared_edge_indices.element(index));
						long triangle_reference_index = find_first_triangle_reference_index_by_section(&shared_edge->adjacent_triangle_references, section_reference->section_index, true);

						match_assert(THIS_FILE, 4229, triangle_reference_index!=NONE);
						section_reference->triangle_reference_indices.element(index) = triangle_reference_index;
					}
				}
			}
		}
	}
}

// part 2: void render_geometry::build_geometry_classifications()

void render_geometry::clean_shadow_manifolds()
{
	if (!has_open_edges)
	{
		array_template<unsigned long> visited_section_flags;
		long visited_section_count = 0;

		progress_new("cleaning shadow-manifolds");

		visited_section_flags.resize_fill(BIT_VECTOR_SIZE_IN_LONGS(sections.count), 0);

		for (long first_section_index = 0; first_section_index < sections.count; first_section_index++)
		{
			progress_update(first_section_index, sections.count);

			if (!visited_section_flags.bit_vector_test_flag(first_section_index))
			{
				// the sections that are connected with this one
				array_template<long> section_indices;
				long next_index = 0;
				bool valid_shadow_manifold = true;

				section_indices.new_element() = first_section_index;
				visited_section_flags.bit_vector_set_flag(first_section_index, true);
				visited_section_count++;

				while (next_index < section_indices.count)
				{
					long section_index = section_indices.element(next_index++);
					render_section const *section = sections.get_element(section_index);
					connected_section const *c_section = geometry->sections.get_element(section_index);

					progress_update(visited_section_count, sections.count);

					match_assert(THIS_FILE, 4413, visited_section_flags.bit_vector_test_flag(section_index));
					match_assert(THIS_FILE, 4414, visited_section_count<=sections.count);

					if (!TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit))
					{
						valid_shadow_manifold = false;
					}

					for (long index = 0; index < section->adjacent_shadow_casting_section_indices.count; index++)
					{
						long adjacent_section_index = section->adjacent_shadow_casting_section_indices.element(index);

						if (!visited_section_flags.bit_vector_test_flag(adjacent_section_index))
						{
							section_indices.new_element() = adjacent_section_index;
							visited_section_flags.bit_vector_set_flag(adjacent_section_index, true);
							visited_section_count++;
						}
					}
				}

				if (!valid_shadow_manifold)
				{
					for (long index = 0; index < section_indices.count; index++)
					{
						long section_index = section_indices.element(index);
						render_section *section = sections.get_element(section_index);

						if (TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit))
						{
							SET_FLAG(section->flags, _render_section_valid_shadow_manifold_bit, false);
							SET_FLAG(section->flags, _render_section_open_shadow_manifold_bit, true);
						}

						clean_section_shadow_manifold(section_index);
					}
				}
				else if (section_indices.count == 1)
				{
					if (section_shadow_manifold_is_closed(first_section_index))
					{
						SET_FLAG(sections.element(first_section_index).flags, _render_section_invalid_shadow_manifold_bit, true);
					}
				}
			}
		}

		match_assert(THIS_FILE, 4477, visited_section_count==sections.count);

		progress_done();
	}
	else
	{
		progress_new("cleaning shadow-manifolds");

		for (long section_index = 0; section_index < sections.count; section_index++)
		{
			render_section const *section = sections.get_element(section_index);

			progress_update(section_index, sections.count);

			if (!TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit))
			{
				match_vassert(THIS_FILE, 4496, false, "found structure cluster with invalid shadow-manifold");
				clean_section_shadow_manifold(section_index);
			}
		}

		progress_done();
	}

	build_connected_edge_mappings();
	report_invalid_shadow_manifolds();

	status_update(_render_geometry_status_cleaned_shadow_manifolds_bit, !has_open_edges);
}

void render_geometry::clean_section_shadow_manifold(long section_index)
{
	render_section *section = sections.get_element(section_index);

	match_assert(THIS_FILE, 4518, !status_test_flag(_render_geometry_status_merged_section_geometry_bit));
	match_assert(THIS_FILE, 4519, !TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit));

	for (long part_index = section->parts.count - 1; part_index >= 0; part_index--)
	{
		render_part *part = section->parts.get_element(part_index);

		if (geometry_part_type_is_shadow_casting(part->geometry_part_type))
		{
			switch (part->geometry_part_type)
			{
			case _geometry_part_type_opaque_shadow_only:
				delete_shadow_only_part(section_index, part_index);
				break;

			case _geometry_part_type_opaque_shadow_casting:
				part->geometry_part_type = _geometry_part_type_opaque_non_shadowing;
				break;

			default:
				match_unreachable(THIS_FILE, 4536);
			}
		}
	}

	section->manifold_edges[_render_manifold_edge_class_shadow].clear();
	section->explicit_edges.clear();
}

// part 3: void render_geometry::delete_shadow_only_part(long section_index, long part_index)

// part 1: bool render_geometry::section_shadow_manifold_is_closed(long section_index)

// part 1: void render_geometry::build_connected_edge_mappings()

// part 1: void render_geometry::report_invalid_shadow_manifolds()

void render_geometry::clean_region_adjacencies()
{
	if (has_permutations)
	{
		array_template<long> region_adjacency_remap_table;
		long new_region_adjacency_count = 0;
		long region_adjacency_index;

		region_adjacency_remap_table.resize_fill(region_adjacencies.count, NONE);

		progress_new("cleaning section sets");

		for (region_adjacency_index = 0; region_adjacency_index < region_adjacencies.count; region_adjacency_index++)
		{
			render_region_adjacency *region_adjacency = region_adjacencies.get_element(region_adjacency_index);

			progress_update(region_adjacency_index, region_adjacencies.count);

			for (long section_set_index = region_adjacency->shared_edge_section_sets.count - 1; section_set_index >= 0; section_set_index--)
			{
				render_shared_edge_section_set const *section_set = region_adjacency->shared_edge_section_sets.get_element(section_set_index);
				bool has_valid_shadow_manifold = false;
				bool has_invalid_shadow_manifold = false;
				long index;

				for (index = 0; index < section_set->lower_section_references.count; index++)
				{
					render_shared_edge_section_reference const *section_reference = section_set->lower_section_references.get_element(index);
					render_section const *section = sections.get_element(section_reference->section_index);

					if (TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit))
					{
						has_valid_shadow_manifold = true;
					}
					else
					{
						has_invalid_shadow_manifold = true;
					}
				}

				for (index = 0; index < section_set->upper_section_references.count; index++)
				{
					render_shared_edge_section_reference const *section_reference = section_set->upper_section_references.get_element(index);
					render_section const *section = sections.get_element(section_reference->section_index);

					if (TEST_FLAG(section->flags, _render_section_valid_shadow_manifold_bit))
					{
						has_valid_shadow_manifold = true;
					}
					else
					{
						has_invalid_shadow_manifold = true;
					}
				}

				if (!has_open_edges)
				{
					match_assert(THIS_FILE, 4799, has_valid_shadow_manifold!=has_invalid_shadow_manifold);
				}

				if (!has_valid_shadow_manifold)
				{
					region_adjacency->shared_edge_section_sets.delete_element(section_set_index);
				}
			}

			if (region_adjacency->shared_edge_section_sets.count == 0)
			{
				region_adjacency_remap_table.element(region_adjacency_index) = NONE;
			}
			else
			{
				region_adjacency_remap_table.element(region_adjacency_index) = new_region_adjacency_count++;
			}
		}

		progress_done();

		if (new_region_adjacency_count < region_adjacencies.count)
		{
			progress_new("cleaning empty region-adjacencies");

			for (region_adjacency_index = region_adjacencies.count - 1; region_adjacency_index >= 0; region_adjacency_index--)
			{
				if (region_adjacency_remap_table.element(region_adjacency_index) == NONE)
				{
					region_adjacencies.delete_element(region_adjacency_index);
				}
			}

			progress_done();

			progress_new("cleaning empty region-adjacencies");

			for (long region_index = 0; region_index < regions.count; region_index++)
			{
				render_region *region = regions.get_element(region_index);
				long index;

				progress_update(region_index, regions.count);

				for (index = region->lower_region_adjacency_indices.count - 1; index >= 0; index--)
				{
					if (region_adjacency_remap_table.element(region->lower_region_adjacency_indices.element(index)) == NONE)
					{
						region->lower_region_adjacency_indices.delete_element(index);
					}
				}

				for (index = region->upper_region_adjacency_indices.count - 1; index >= 0; index--)
				{
					if (region_adjacency_remap_table.element(region->upper_region_adjacency_indices.element(index)) == NONE)
					{
						region->upper_region_adjacency_indices.delete_element(index);
					}
				}
			}

			progress_done();
		}
	}

	status_update(_render_geometry_status_cleaned_region_adjacencies_bit, has_permutations);
}

void render_geometry::build_shared_edge_groups()
{
	progress_new("clearing section forward/backward shared edge counts");

	for (long section_index = 0; section_index < sections.count; section_index++)
	{
		render_section *section = sections.get_element(section_index);

		progress_update(section_index, sections.count);

		match_assert(THIS_FILE, 4904, section->forward_shared_edge_count==NONE);
		match_assert(THIS_FILE, 4905, section->backward_shared_edge_count==NONE);
		section->forward_shared_edge_count = 0;
		section->backward_shared_edge_count = 0;
	}

	progress_done();

	if (!has_permutations)
	{
		progress_new("building region-adjacency first forward/backward edge indices");

		for (long region_index = 0; region_index < regions.count; region_index++)
		{
			render_region const *region = regions.get_element(region_index);
			long forward_shared_edge_count = 0;
			long backward_shared_edge_count = 0;
			long index;

			progress_update(region_index, regions.count);

			for (index = 0; index < region->lower_region_adjacency_indices.count; index++)
			{
				render_region_adjacency *region_adjacency = region_adjacencies.get_element(region->lower_region_adjacency_indices.element(index));

				match_assert(THIS_FILE, 4935, region_adjacency->upper_region_index==region_index);
				match_assert(THIS_FILE, 4936, region_adjacency->first_backward_shared_edge_index==NONE);
				region_adjacency->first_backward_shared_edge_index = backward_shared_edge_count;
				backward_shared_edge_count += region_adjacency->shared_edges.count;
			}

			for (index = 0; index < region->upper_region_adjacency_indices.count; index++)
			{
				render_region_adjacency *region_adjacency = region_adjacencies.get_element(region->upper_region_adjacency_indices.element(index));

				match_assert(THIS_FILE, 4947, region_adjacency->lower_region_index==region_index);
				match_assert(THIS_FILE, 4948, region_adjacency->first_forward_shared_edge_index==NONE);
				region_adjacency->first_forward_shared_edge_index = forward_shared_edge_count;
				forward_shared_edge_count += region_adjacency->shared_edges.count;
			}
		}

		progress_done();
	}

	progress_new("building shared edge groups");

	for (long region_adjacency_index = 0; region_adjacency_index < region_adjacencies.count; region_adjacency_index++)
	{
		render_region_adjacency const *region_adjacency = region_adjacencies.get_element(region_adjacency_index);
		long test;

		progress_update(region_adjacency_index, region_adjacencies.count);

		if (has_permutations)
		{
			for (long section_set_index = 0; section_set_index < region_adjacency->shared_edge_section_sets.count; section_set_index++)
			{
				render_shared_edge_section_set const *section_set = region_adjacency->shared_edge_section_sets.get_element(section_set_index);
				long index;

				for (index = 0; index < section_set->lower_section_references.count; index++)
				{
					render_shared_edge_section_reference const *section_reference = section_set->lower_section_references.get_element(index);

					test = add_shared_edge_group_to_section(section_reference->section_index, region_adjacency_index, section_set_index, index);
					match_assert(THIS_FILE, 4989, test==1);
				}

				for (index = 0; index < section_set->upper_section_references.count; index++)
				{
					render_shared_edge_section_reference const *section_reference = section_set->upper_section_references.get_element(index);

					test = add_shared_edge_group_to_section(section_reference->section_index, region_adjacency_index, section_set_index, index);
					match_assert(THIS_FILE, 5002, test==-1);
				}
			}
		}
		else
		{
			test = add_shared_edge_group_to_section(region_adjacency->lower_region_index, region_adjacency_index, NONE, NONE);
			match_assert(THIS_FILE, 5015, test==1);

			test = add_shared_edge_group_to_section(region_adjacency->upper_region_index, region_adjacency_index, NONE, NONE);
			match_assert(THIS_FILE, 5022, test==-1);
		}
	}

	progress_done();

	split_shared_edge_groups_by_subcluster();
	merge_open_edge_groups_into_shared_edge_groups();

	status_update(_render_geometry_status_built_shared_edge_groups_bit, true);
}

// part 3: long render_geometry::add_shared_edge_group_to_section(long section_index, long region_adjacency_index, long shared_edge_section_set_index, long section_reference_index)

// part 3: void render_geometry::split_shared_edge_groups_by_subcluster()

// part 3: void render_geometry::split_shared_edge_group_by_subcluster(array_template<render_shared_edge_group> *shared_edge_groups, long shared_edge_group_index, long triangle_reference_index, array_template<render_shared_edge> const *shared_edges, array_template<render_shared_edge_reference> *out_shared_edge_references)

void render_geometry::merge_open_edge_groups_into_shared_edge_groups()
{
	if (has_open_edges)
	{
		progress_new("merging open edge groups into shared edge groups");

		for (long section_index = 0; section_index < sections.count; section_index++)
		{
			render_section *section = sections.get_element(section_index);
			long shared_edge_offset = section->forward_shared_edge_count;

			progress_update(section_index, sections.count);

			for (long open_edge_group_index = 0; open_edge_group_index < section->open_edge_groups.count; open_edge_group_index++)
			{
				render_shared_edge_group const *open_edge_group = section->open_edge_groups.get_element(open_edge_group_index);
				render_shared_edge_group *shared_edge_group = section->forward_shared_edge_groups.get_new_element();

				shared_edge_group->region_adjacency_index = open_edge_group->region_adjacency_index;
				shared_edge_group->shared_edge_section_set_index = open_edge_group->shared_edge_section_set_index;
				shared_edge_group->section_reference_index = open_edge_group->section_reference_index;
				shared_edge_group->subcluster_index = open_edge_group->subcluster_index;
				shared_edge_group->first_shared_edge_offset = shared_edge_offset;
				shared_edge_group->shared_edge_indices.copy_from(&open_edge_group->shared_edge_indices);

				shared_edge_offset += open_edge_group->shared_edge_indices.count;
			}

			section->forward_shared_edge_count += section->open_edges.count;
			match_assert(THIS_FILE, 5380, section->forward_shared_edge_count==shared_edge_offset);

			section->open_edge_groups.clear();
		}

		progress_done();
	}
}

// part 3: void render_geometry::merge_section_geometry()

// part 1: void render_geometry::remap_everything()

// part 3: void render_geometry::build_points()

// part 2: void render_geometry::build_rigid_plane_groups()

// part 3: void render_geometry::build_dsq_info()

// part 3: void render_geometry::build_strip_segments_and_subclusters()

// part 1: void render_geometry::build_section_strip_segments_and_assign_to_subclusters(long section_index)

// part 2: void render_geometry::build_section_strip_segment_references(long section_index)

// part 2: void render_geometry::build_section_subcluster_boundaries(long section_index)

// part 1: void render_geometry::section_pair_set_flag(array_template<unsigned long> *bitvector, long section_index1, long section_index2, bool value) const

// part 1: void render_geometry::status_update(long new_status_flag, bool performed)

// part 1: bool render_geometry::status_test_flag(long status_bit) const

long render_geometry::get_or_add_new_region_adjacency_index(long lower_region_index, long upper_region_index)
{
	render_region *lower_region = regions.get_element(lower_region_index);
	long result = NONE;

	match_assert(THIS_FILE, 6615, 0<=lower_region_index && lower_region_index<upper_region_index && upper_region_index<regions.count);

	for (long index = 0; index < lower_region->upper_region_adjacency_indices.count; index++)
	{
		long region_adjacency_index = lower_region->upper_region_adjacency_indices.element(index);
		render_region_adjacency const *region_adjacency = region_adjacencies.get_element(region_adjacency_index);

		match_assert(THIS_FILE, 6622, region_adjacency->lower_region_index==lower_region_index);

		if (region_adjacency->upper_region_index == upper_region_index)
		{
			result = region_adjacency_index;
			break;
		}
	}

	if (result == NONE)
	{
		render_region *upper_region = regions.get_element(upper_region_index);

		result = region_adjacencies.new_element_index();

		render_region_adjacency *region_adjacency = region_adjacencies.get_element(result);

		region_adjacency->lower_region_index = lower_region_index;
		region_adjacency->upper_region_index = upper_region_index;
		lower_region->upper_region_adjacency_indices.new_element() = result;
		upper_region->lower_region_adjacency_indices.new_element() = result;
		region_adjacency->first_forward_shared_edge_index = NONE;
		region_adjacency->first_backward_shared_edge_index = NONE;
	}

	return result;
}

// part 1: long render_geometry::get_section_index_from_connected_permutation(connected_permutation const *permutation, long level_of_detail) const

// part 1: long render_geometry::find_first_triangle_reference_index_by_section(array_template<render_triangle_reference> const *triangle_references, long section_index, bool assert_if_duplicate) const

// part 1: long render_geometry::get_part_type_from_connected_material_flags(unsigned long connected_material_flags) const

// part 1: render_triangle const *render_geometry::get_triangle_const(render_section const *section, render_part const *part, long triangle_index, bool part_relative) const

// part 1: render_triangle const *render_geometry::get_triangle_from_triangle_reference_const(render_triangle_reference const *triangle_reference)

// part 1: bool render_geometry::connected_geometry_valid_for_tag(unsigned long tag_group) const

// part 2: bool render_geometry::valid_for_tag(unsigned long tag_group) const

// part 1: bool render_geometry::section_valid_for_tag(long section_index, unsigned long tag_group) const

// part 1: void render_geometry::tag_set_char(char *dest, long value, long range) const

// part 1: void render_geometry::tag_set_byte(byte *dest, long value, long range) const

// part 1: void render_geometry::tag_set_word(word *dest, long value, long range) const

// part 1: void render_geometry::tag_set_short(short *dest, long value, long range) const

// part 1: void render_geometry::tag_set_long(long *dest, long value, long range, bool allow_none) const

// part 1: void render_geometry::print_section_diagnostics() const

// part 1: bool render_geometry::compare_parts_by_type_and_connected_material(render_part const *part1, render_part const *part2, void const *data)

// part 1: bool render_geometry::compare_connected_triangle_indices_by_material(long const *index1, long const *index2, void const *data)

bool render_geometry::compare_long_indices(long const *index1, long const *index2, void const *data)
{
	return *index1 > *index2;
}

// part 1: bool render_geometry::compare_triangle_references_by_region_and_section(render_triangle_reference const *triangle_reference1, render_triangle_reference const *triangle_reference2, void const *data)

// part 1: bool render_geometry::compare_triangles_by_rigid_node_index(render_triangle const *triangle1, render_triangle const *triangle2, void const *data)

// part 1: bool render_geometry::compare_triangles_by_strip_start_index(render_triangle const *triangle1, render_triangle const *triangle2, void const *data)

// part 1: bool render_geometry::compare_marker_groups_alphabetically(render_marker_group const *marker_group1, render_marker_group const *marker_group2, void const *data)

// part 1: bool render_geometry::compare_manifold_edges_by_part(render_manifold_edge const *manifold_edge1, render_manifold_edge const *manifold_edge2, void const *data)

// part 1: bool render_geometry::compare_region_adjacencies_by_upper_and_lower_region(render_region_adjacency const *region_adjacency1, render_region_adjacency const *region_adjacency2, void const *data)

// part 1: bool render_geometry::compare_shared_edge_groups_by_region_adjacency_and_subcluster(render_shared_edge_group const *shared_edge_group1, render_shared_edge_group const *shared_edge_group2, void const *data)

// part 1: bool render_geometry::compare_shared_edge_references_by_subcluster_and_index(render_shared_edge_reference const *shared_edge_reference1, render_shared_edge_reference const *shared_edge_reference2, void const *data)

// part 1: bool render_geometry::compare_points_by_opaque_flag_and_node_and_nodes_per_point_and_first_vertex(render_point const *point1, render_point const *point2, void const *data)

// part 1: bool render_geometry::compare_points_by_opaque_flag_and_first_vertex(render_point const *point1, render_point const *point2, void const *data)

// part 1: bool render_geometry::compare_explicit_edges_by_subcluster(render_explicit_edge const *explicit_edge1, render_explicit_edge const *explicit_edge2, void const *data)

// part 1: bool render_geometry::compare_compound_nodes_by_priority_and_influences(render_compound_node const *compound_node1, render_compound_node const *compound_node2, void const *data)

// part 1: bool render_geometry::compare_compound_node_influences_by_node_index(render_compound_node_influence const *compound_node_influence1, render_compound_node_influence const *compound_node_influence2, void const *data)

// part 1: bool render_geometry::compare_compound_node_influences_by_node_weight(render_compound_node_influence const *compound_node_influence1, render_compound_node_influence const *compound_node_influence2, void const *data)

// part 1: bool render_geometry::compare_compound_node_influences_by_node_weight_error(render_compound_node_influence const *compound_node_influence1, render_compound_node_influence const *compound_node_influence2, void const *data)
