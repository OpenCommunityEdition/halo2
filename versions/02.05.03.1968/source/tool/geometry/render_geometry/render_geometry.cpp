/* ---------- headers */

#include "cseries/cseries.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "tool/geometry/render_geometry/render_geometry.h"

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

// part 4: bool render_geometry::process(unsigned long tag_group)

// part 1: void render_geometry::report_summary(render_geometry_summary *out_summary) const

// part 4: void render_geometry::build_geometry(long section_count)

// part 4: void render_geometry::build_sections(long section_count)

// part 3: long render_geometry::process_connected_triangle(long section_index, long part_index, long connected_triangle_index)

// part 2: void render_geometry::build_node_influences(long const *node_indices, real const *node_weights, long count, array_template<render_compound_node_influence> *out_influences) const

// part 2: long render_geometry::smash_node_influences(long *node_indices, real *node_weights, long count)

// part 2: void render_geometry::sort_section_parts_by_type(long section_index)

// part 2: void render_geometry::assign_part_triangle_rigid_node_indices(long section_index, long part_index)

// part 3: void render_geometry::build_regions()

// part 3: void render_geometry::build_materials()

// part 1: void render_geometry::assign_subclusters_to_triangles()

// part 4: void render_geometry::build_section_groups()

// part 4: void render_geometry::build_node_maps(long maximum_node_count, long maximum_section_node_count)

// part 4: void render_geometry::build_compound_nodes(long section_group_index)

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

// part 4: void render_geometry::build_edges()

// part 4: void render_geometry::process_connected_edge(long connected_edge_index)

// part 2: bool render_geometry::collect_triangle_references_from_connected_edge(long connected_edge_index, array_template<render_triangle_reference> *out_triangle_references) const

// part 1: void render_geometry::update_section_adjacent_section_indices(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, bool shadow_casting)

// part 2: void render_geometry::build_manifold_edges_and_delete_references(long connected_edge_index, array_template<render_triangle_reference> *triangle_references)

// part 4: void render_geometry::add_triangle_references_to_region_adjacency(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, bool ignore_open_edges)

// part 3: void render_geometry::find_adjacent_regions_from_triangle_references(long connected_edge_index, array_template<render_triangle_reference> *triangle_references, array_template<long> *out_adjacent_region_indices, array_template<render_triangle_reference> *out_open_triangle_references) const

// part 3: void render_geometry::add_open_triangle_reference_to_section(long connected_edge_index, render_triangle_reference const *open_triangle_reference)

// part 2: void render_geometry::sort_manifold_edges()

// part 3: void render_geometry::build_implicit_and_explicit_edges()

// part 2: void render_geometry::add_explicit_edge_to_section(long section_index, long manifold_edge_index)

// part 4: void render_geometry::build_region_adjacencies()

// part 2: void render_geometry::presort_region_adjacencies()

// part 2: void render_geometry::mark_invalid_section_pairs()

// part 2: void render_geometry::build_region_adjacency_invalid_permutation_pairs(long region_adjacency_index)

// part 4: void render_geometry::build_region_adjacency_shared_edge_section_sets(long region_adjacency_index, array_template<unsigned long> *processed_section_pairs, array_template<unsigned long> const *adjacent_section_pairs)

// part 2: void render_geometry::build_geometry_classifications()

// part 4: void render_geometry::clean_shadow_manifolds()

// part 4: void render_geometry::clean_section_shadow_manifold(long section_index)

// part 3: void render_geometry::delete_shadow_only_part(long section_index, long part_index)

// part 1: bool render_geometry::section_shadow_manifold_is_closed(long section_index)

// part 1: void render_geometry::build_connected_edge_mappings()

// part 1: void render_geometry::report_invalid_shadow_manifolds()

// part 4: void render_geometry::clean_region_adjacencies()

// part 4: void render_geometry::build_shared_edge_groups()

// part 3: long render_geometry::add_shared_edge_group_to_section(long section_index, long region_adjacency_index, long shared_edge_section_set_index, long section_reference_index)

// part 3: void render_geometry::split_shared_edge_groups_by_subcluster()

// part 3: void render_geometry::split_shared_edge_group_by_subcluster(array_template<render_shared_edge_group> *shared_edge_groups, long shared_edge_group_index, long triangle_reference_index, array_template<render_shared_edge> const *shared_edges, array_template<render_shared_edge_reference> *out_shared_edge_references)

// part 4: void render_geometry::merge_open_edge_groups_into_shared_edge_groups()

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

// part 4: long render_geometry::get_or_add_new_region_adjacency_index(long lower_region_index, long upper_region_index)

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

// part 4: bool render_geometry::compare_long_indices(long const *index1, long const *index2, void const *data)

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
