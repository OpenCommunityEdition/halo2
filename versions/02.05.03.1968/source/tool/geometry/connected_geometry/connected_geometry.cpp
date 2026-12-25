/* ---------- headers */

#include "tool/geometry/connected_geometry/connected_geometry.h"
#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/progress.h"
#include "errors/error_report.h"
#include "geometry/geometry_definitions_new.h"
#include "models/render_model_definitions.h"
#include "math/color_math.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE "geometry\\connected_geometry\\connected_geometry.cpp"

/* ---------- globals */

static connected_material_tangent_space_info const global_material_tangent_space_info[NUMBER_OF_CONNECTED_MATERIAL_TEXCOORD_USAGES][MAXIMUM_TANGENT_SPACES_PER_CONNECTED_GEOMETRY] =
{
	/* default */
	{
		{ _connected_tangent_space_type_2d, 0, false },
		{ _connected_tangent_space_type_none, 0, false }
	},

	/* none */
	{
		{ _connected_tangent_space_type_none, 0, false },
		{ _connected_tangent_space_type_none, 0, false }
	},

	/* anisotropic */
	{
		{ _connected_tangent_space_type_2d, 0, false },
		{ _connected_tangent_space_type_1d, 1, true }
	}
};

/* ---------- code */

// part 1

void connected_geometry::setup(char const *name, char const *source_name, error_report_state *error_state, unsigned long parameter_flags)
{
	match_assert(THIS_FILE, 61, name && strcmp(name, "")!=0 && strcmp(this->name, "")==0);
	match_assert(THIS_FILE, 62, error_state && !this->error_state);
	match_assert(THIS_FILE, 63, VALID_FLAGS(parameter_flags, NUMBER_OF_CONNECTED_GEOMETRY_PARAMETER_FLAGS));

	this->error_state = error_state;
	this->parameter_flags = parameter_flags;
	csstrnzcpy(this->name, name, sizeof(this->name));

	if (source_name)
	{
		csstrnzcpy(this->source_name, source_name, sizeof(this->source_name));
	}
}

bool connected_geometry::check_designator_reference_exists(array_template<long> const *designators, long designator_primary_index_mask, long reference_index) const
{
	bool exists = false;
	long designator_index;

	match_assert(THIS_FILE, 107, designators);
	match_assert(THIS_FILE, 108, reference_index>=0 || designator_primary_index_mask==NONE);

	for (designator_index = 0; designator_index < designators->count; designator_index++)
	{
		if ((designators->element(designator_index) & designator_primary_index_mask) == reference_index)
		{
			exists = true;
			break;
		}
	}

	return exists;
}

bool connected_geometry::check_designators_are_valid(array_template<long> const *designators, long designator_primary_index_range, long designator_secondary_index_bits, long designator_secondary_index_range, long designator_has_flag) const
{
	bool valid = true;

	match_assert(THIS_FILE, 134, designators);
	match_assert(THIS_FILE, 135, designator_primary_index_range==NONE || designator_primary_index_range>=0);
	match_assert(THIS_FILE, 136, designator_secondary_index_range==NONE || designator_secondary_index_range>=0);
	match_assert(THIS_FILE, 139, designator_secondary_index_bits + (designator_has_flag ? 1 : 0)>0);
	match_assert(THIS_FILE, 140, designator_secondary_index_bits + (designator_has_flag ? 1 : 0)<LONG_BITS);

	if (designators->count > 0)
	{
		long designator_index;

		for (designator_index = 0; valid && designator_index < designators->count; designator_index++)
		{
			long designator = designators->element(designator_index);
			long primary_index_bits = LONG_BITS - designator_secondary_index_bits - designator_has_flag;
			long primary_index = designator & MASK(primary_index_bits);
			long secondary_index = static_cast<unsigned long>(designator & (MASK(designator_secondary_index_bits) << primary_index_bits)) >> primary_index_bits;
			long other_designator_index;

			if (primary_index < 0 || (designator_primary_index_range != NONE && primary_index >= designator_primary_index_range))
			{
				valid = false;
			}

			if (secondary_index < 0 || (designator_secondary_index_range != NONE && secondary_index > designator_secondary_index_range))
			{
				valid = false;
			}

			for (other_designator_index = designator_index + 1; valid && other_designator_index < designators->count; other_designator_index++)
			{
				long other_designator = designators->element(other_designator_index);

				if ((other_designator & MASK(LONG_BITS - designator_secondary_index_bits - designator_has_flag)) == primary_index)
				{
					valid = false;
				}
			}
		}
	}

	return valid;
}

long connected_geometry::remap_designator(long designator, long designator_primary_index_mask, array_template<long> const *remap_table) const
{
	long primary_index = designator & designator_primary_index_mask;

	match_assert(THIS_FILE, 194, remap_table);

	designator &= ~designator_primary_index_mask;
	designator |= remap_table->element(primary_index);

	return designator;
}

void connected_geometry::remap_designator_array(array_template<long> *designators, long designator_primary_index_mask, array_template<long> const *remap_table) const
{
	long designator_index;

	match_assert(THIS_FILE, 210, designators);
	match_assert(THIS_FILE, 211, remap_table);

	for (designator_index = 0; designator_index < designators->count; designator_index++)
	{
		long designator = designators->element(designator_index);

		designators->element(designator_index) = remap_designator(designator, designator_primary_index_mask, remap_table);
	}
}

bool connected_geometry::check_index_reference_exists(array_template<long> const *indices, long reference_index) const
{
	return check_designator_reference_exists(indices, NONE, reference_index);
}

bool connected_geometry::check_indices_are_valid(array_template<long> const *indices, long index_range, bool check_for_duplicates) const
{
	bool valid = true;

	match_assert(THIS_FILE, 237, indices);
	match_assert(THIS_FILE, 238, index_range==NONE || index_range>=0);

	if (indices->count > 0)
	{
		long index_index;

		for (index_index = 0; valid && index_index < indices->count; index_index++)
		{
			long index = indices->element(index_index);

			if (index < 0 || (index_range != NONE && index >= index_range))
			{
				valid = false;
			}

			if (check_for_duplicates)
			{
				long other_index_index;

				for (other_index_index = index_index + 1; valid && other_index_index < indices->count; other_index_index++)
				{
					if (indices->element(other_index_index) == index)
					{
						valid = false;
					}
				}
			}
		}
	}

	return valid;
}

void connected_geometry::reapply_geometry_classifications(void)
{
	long point_index;

	progress_new("reapplying geometry classifications");

	for (point_index = 0; point_index < points.count; point_index++)
	{
		connected_point *point = points.get_element(point_index);
		long rigid_node_index = NONE;
		long nodes_per_point = MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT;
		long vertex_index_index;

		progress_update(point_index, points.count);

		for (vertex_index_index = 0; vertex_index_index < point->associated_vertex_indices.count; vertex_index_index++)
		{
			connected_vertex const *vertex = vertices.get_element(point->associated_vertex_indices.element(vertex_index_index));
			connected_section const *section = sections.get_element(vertex->section_index);

			switch (section->geometry_classification)
			{
			case _geometry_classification_worldspace:
			{
				nodes_per_point = 0;
				break;
			}

			case _geometry_classification_rigid:
			{
				if (rigid_node_index == NONE)
				{
					match_assert(THIS_FILE, 529, section->most_influential_node_index!=NONE);
					rigid_node_index = section->most_influential_node_index;
				}

				match_assert(THIS_FILE, 535, section->most_influential_node_index==rigid_node_index);
				nodes_per_point = MIN(1, nodes_per_point);
				break;
			}

			case _geometry_classification_rigid_boned:
			{
				long triangle_designator_index;

				for (triangle_designator_index = 0; triangle_designator_index < vertex->associated_triangle_designators.count; triangle_designator_index++)
				{
					connected_triangle const *triangle = triangles.get_element(VERTEX_TRIANGLE_DESIGNATOR_INDEX(vertex->associated_triangle_designators.element(triangle_designator_index)));

					if (rigid_node_index == NONE)
					{
						match_assert(THIS_FILE, 552, triangle->most_influential_node_index!=NONE);
						rigid_node_index = triangle->most_influential_node_index;
					}

					match_assert(THIS_FILE, 558, triangle->most_influential_node_index==rigid_node_index);
				}

				nodes_per_point = MIN(1, nodes_per_point);
				break;
			}

			case _geometry_classification_skinned:
			{
				nodes_per_point = MIN(MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT, nodes_per_point);
				break;
			}

			default:
			{
				match_unreachable(THIS_FILE, 571);
				break;
			}
			}
		}

		if (nodes_per_point < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT)
		{
			point_mash_node_weighting(point, rigid_node_index, nodes_per_point);
		}
	}

	progress_done();
}

void connected_geometry::point_mash_node_weighting(connected_point *point, long rigid_node_index, long nodes_per_point) const
{
	long node_num;

	if (rigid_node_index != NONE)
	{
		match_assert(THIS_FILE, 595, rigid_node_index==point->node_indices[0]);
		match_assert(THIS_FILE, 596, rigid_node_index!=NONE);
		match_assert(THIS_FILE, 597, nodes_per_point==1);

		point->node_weights[0] = 1.0f;

		for (node_num = 1; node_num < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT; node_num++)
		{
			point->node_indices[node_num] = NONE;
			point->node_weights[node_num] = 0.0f;
		}
	}
	else if (nodes_per_point < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT)
	{
		real total_weight = 0.0f;

		for (node_num = 0; node_num < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT; node_num++)
		{
			if (node_num < nodes_per_point)
			{
				total_weight += point->node_weights[node_num];
			}
			else
			{
				point->node_indices[node_num] = NONE;
				point->node_weights[node_num] = 0.0f;
			}
		}

		if (total_weight != 0.0f)
		{
			for (node_num = 0; node_num < nodes_per_point; node_num++)
			{
				point->node_weights[node_num] *= 1.0f / total_weight;
			}
		}
	}
}

bool connected_geometry::transform_points_node_relative(void)
{
	long point_index;

	match_assert(THIS_FILE, 643, TEST_FLAG(status_flags, _connected_geometry_status_points_separated_by_section_bit));

	for (point_index = 0; point_index < points.count; point_index++)
	{
		connected_point *point = points.get_element(point_index);
		connected_section const *section = sections.get_element(point->section_index);
		connected_node const *node = nodes.get_element(section->node_index);

		match_assert(THIS_FILE, 651, point->node_indices[0]==section->node_index);
		match_assert(THIS_FILE, 652, point->node_indices[1]==NONE);
		match_assert(THIS_FILE, 653, realcmp(point->node_weights[0], 1.0f));

		matrix4x3_inverse_transform_point(&node->default_matrix, &point->position, &point->position);
	}

	SET_FLAG(status_flags, _connected_geometry_status_points_node_relative_bit, true);

	return true;
}

void connected_geometry::compute_world_bounds(void)
{
	if (points.count > 0)
	{
		long point_index;

		world_bounds = *global_null_rectangle3d;

		for (point_index = 0; point_index < points.count; point_index++)
		{
			real_rectangle3d_enclose_point(&world_bounds, &points.get_element(point_index)->position);
		}
	}
	else
	{
		world_bounds = *global_zero_rectangle3d;
	}

	SET_FLAG(status_flags, _connected_geometry_status_built_world_bounds_bit, true);
}

connected_material_tangent_space_info const *connected_geometry::material_get_tangent_space(long material_index, long tangent_space_index) const
{
	connected_material_tangent_space_info const *tangent_space_info = NULL;

	match_assert(THIS_FILE, 1026, tangent_space_index>=0 && tangent_space_index<MAXIMUM_TANGENT_SPACES_PER_CONNECTED_GEOMETRY);

	if (material_index != NONE)
	{
		connected_material const *material = materials.get_element(material_index);

		match_assert(THIS_FILE, 1032, material->texcoord_usage>=0 && material->texcoord_usage<NUMBER_OF_CONNECTED_MATERIAL_TEXCOORD_USAGES);
		tangent_space_info = &global_material_tangent_space_info[material->texcoord_usage][tangent_space_index];
	}

	return tangent_space_info;
}

long connected_geometry::section_add_jms_file(long section_index, file_reference const *file)
{
	connected_section *section = sections.get_element(section_index);
	long jms_file_index = section->jms_files.new_element_index();
	file_reference *jms_file = section->jms_files.get_element(jms_file_index);

	file_reference_copy(jms_file, file);

	return jms_file_index;
}

void connected_geometry::name_region_recursive(long region_index, char const *name)
{
	connected_region *region = regions.get_element(region_index);
	long permutation_index;

	match_assert(THIS_FILE, 1487, name);

	csstrnzcpy(region->name, name, sizeof(region->name));

	for (permutation_index = 0; permutation_index < region->permutations.count; permutation_index++)
	{
		connected_permutation *permutation = region->permutations.get_element(permutation_index);
		long section_index_index;

		csstrnzcpy(permutation->name, name, sizeof(permutation->name));

		for (section_index_index = 0; section_index_index < permutation->section_indices.count; section_index_index++)
		{
			connected_section *section = sections.get_element(permutation->section_indices.element(section_index_index));

			csstrnzcpy(section->name, name, sizeof(section->name));
		}
	}
}

bool connected_geometry::point_on_all_edge_planes(real_point3d const *point, long edge_index)
{
	connected_edge const *edge = edges.get_element(edge_index);
	long triangle_designator_index;

	for (triangle_designator_index = 0; triangle_designator_index < edge->adjacent_triangle_designators.count; triangle_designator_index++)
	{
		connected_triangle const *triangle = triangles.get_element(EDGE_TRIANGLE_DESIGNATOR_INDEX(edge->adjacent_triangle_designators.element(triangle_designator_index)));
		connected_plane const *plane = planes.get_element(TRIANGLE_PLANE_DESIGNATOR_INDEX(triangle->plane_designator));

		if (!plane3d_passes_through_point(&plane->plane, point, 0.00024414062f))
		{
			return false;
		}
	}

	return true;
}

void connected_geometry::update_point_edge(long point_index, long old_edge_index, long edge_endpoint, long new_edge_index)
{
	connected_point *point = points.get_element(point_index);
	long edge_designator_index;

	for (edge_designator_index = 0; edge_designator_index < point->adjacent_edge_designators.count; edge_designator_index++)
	{
		long edge_designator = point->adjacent_edge_designators.element(edge_designator_index);

		if (POINT_EDGE_DESIGNATOR_INDEX(edge_designator) == old_edge_index)
		{
			match_assert(THIS_FILE, 2256, POINT_EDGE_DESIGNATOR_ENDPOINT(edge_designator)==edge_endpoint);
			point->adjacent_edge_designators.element(edge_designator_index) = POINT_EDGE_DESIGNATOR(new_edge_index, edge_endpoint);
			break;
		}
	}

	match_vassert(THIS_FILE, 2263, edge_designator_index<point->adjacent_edge_designators.count, "point didn't reference old edge");
}

void connected_geometry::update_edge_triangle(long edge_index, long old_triangle_index, long triangle_edge_index, bool triangle_edge_reversed, long new_triangle_index)
{
	connected_edge *edge = edges.get_element(edge_index);
	long triangle_designator_index;

	for (triangle_designator_index = 0; triangle_designator_index < edge->adjacent_triangle_designators.count; triangle_designator_index++)
	{
		long triangle_designator = edge->adjacent_triangle_designators.element(triangle_designator_index);

		if (EDGE_TRIANGLE_DESIGNATOR_INDEX(triangle_designator) == old_triangle_index)
		{
			match_assert(THIS_FILE, 2284, EDGE_TRIANGLE_DESIGNATOR_EDGE(triangle_designator)==triangle_edge_index);
			match_assert(THIS_FILE, 2285, EDGE_TRIANGLE_DESIGNATOR_REVERSED(triangle_designator)==triangle_edge_reversed);
			edge->adjacent_triangle_designators.element(triangle_designator_index) = EDGE_TRIANGLE_DESIGNATOR(new_triangle_index, triangle_edge_index, triangle_edge_reversed);
			break;
		}
	}

	match_vassert(THIS_FILE, 2292, triangle_designator_index<edge->adjacent_triangle_designators.count, "edge didn't reference old triangle");
}

void connected_geometry::update_vertex_triangle(long vertex_index, long old_triangle_index, long triangle_vertex_index, long new_triangle_index)
{
	connected_vertex *vertex = vertices.get_element(vertex_index);
	long triangle_designator_index;

	for (triangle_designator_index = 0; triangle_designator_index < vertex->associated_triangle_designators.count; triangle_designator_index++)
	{
		long triangle_designator = vertex->associated_triangle_designators.element(triangle_designator_index);

		if (VERTEX_TRIANGLE_DESIGNATOR_INDEX(triangle_designator) == old_triangle_index)
		{
			match_assert(THIS_FILE, 2312, VERTEX_TRIANGLE_DESIGNATOR_VERTEX(triangle_designator)==triangle_vertex_index);
			vertex->associated_triangle_designators.element(triangle_designator_index) = VERTEX_TRIANGLE_DESIGNATOR(new_triangle_index, triangle_vertex_index);
			break;
		}
	}

	match_vassert(THIS_FILE, 2319, triangle_designator_index<vertex->associated_triangle_designators.count, "vertex didn't reference old triangle");
}

/* the new edges are the edge_count edges from first_edge_index on: their elements already exist */
long connected_geometry::find_or_add_edge(long first_edge_index, long &edge_count, long point0_index, long point1_index)
{
	long edge_index;

	for (edge_index = first_edge_index; edge_index < first_edge_index + edge_count; edge_index++)
	{
		connected_edge const *edge = edges.get_element(edge_index);

		if (edge->point_indices[0] == point0_index && edge->point_indices[1] == point1_index)
		{
			return edge_index;
		}
	}

	return first_edge_index + edge_count++;
}

/* the new vertices divide the edges between two old vertices */
long connected_geometry::find_or_add_vertex(long first_vertex_index, array_template<connected_vertex_edge> &vertex_edges, long vertex0_index, long vertex1_index)
{
	long vertex_index = NONE;
	long vertex_edge_index;

	for (vertex_edge_index = 0; vertex_edge_index < vertex_edges.count; vertex_edge_index++)
	{
		connected_vertex_edge const *vertex_edge = vertex_edges.get_element(vertex_edge_index);

		if (vertex_edge->vertex0_index == vertex0_index && vertex_edge->vertex1_index == vertex1_index)
		{
			vertex_index = first_vertex_index + vertex_edge_index;
			break;
		}
	}

	if (vertex_index == NONE)
	{
		connected_vertex_edge *vertex_edge;

		vertex_edge_index = vertex_edges.new_element_index();
		vertex_edge = vertex_edges.get_element(vertex_edge_index);
		vertex_edge->vertex0_index = vertex0_index;
		vertex_edge->vertex1_index = vertex1_index;
		vertex_index = first_vertex_index + vertex_edge_index;
	}

	return vertex_index;
}

void connected_geometry::remove_section_status_relation(unsigned long status_flags)
{
	long section_index;

	match_assert(THIS_FILE, 2668, VALID_FLAGS(status_flags, NUMBER_OF_CONNECTED_GEOMETRY_STATUS_RELATION_FLAGS));

	for (section_index = 0; section_index < sections.count; section_index++)
	{
		connected_section *section = sections.get_element(section_index);

		if (TEST_FLAG(status_flags, _connected_geometry_status_points_sorted_by_section_bit))
		{
			section->first_point_index = NONE;
			section->point_count = 0;
		}

		if (TEST_FLAG(status_flags, _connected_geometry_status_vertices_sorted_by_section_bit))
		{
			section->first_vertex_index = NONE;
			section->vertex_count = 0;
		}

		if (TEST_FLAG(status_flags, _connected_geometry_status_edges_sorted_by_section_bit))
		{
			section->first_edge_index = NONE;
			section->edge_count = 0;
		}

		if (TEST_FLAG(status_flags, _connected_geometry_status_triangles_sorted_by_section_bit))
		{
			section->first_triangle_index = NONE;
			section->triangle_count = 0;
		}
	}

	this->status_flags &= ~status_flags;
}

bool connected_geometry::compare_points_by_section(connected_point const *a, connected_point const *b, void const *_this)
{
	return a->section_index > b->section_index;
}

bool connected_geometry::compare_vertices_by_section(connected_vertex const *a, connected_vertex const *b, void const *_this)
{
	return a->section_index > b->section_index;
}

bool connected_geometry::compare_edges_by_section(connected_edge const *a, connected_edge const *b, void const *_this)
{
	return a->section_index > b->section_index;
}

bool connected_geometry::compare_triangles_by_section(connected_triangle const *a, connected_triangle const *b, void const *_this)
{
	return a->section_index > b->section_index;
}

bool connected_geometry::compare_triangle_designators_by_section(long const *a, long const *b, void const *_this)
{
	connected_geometry const *geometry = static_cast<connected_geometry const *>(_this);
	long triangle_index_a = VERTEX_TRIANGLE_DESIGNATOR_INDEX(*a);
	long triangle_index_b = VERTEX_TRIANGLE_DESIGNATOR_INDEX(*b);


	match_assert(THIS_FILE, 3293, _this);

	connected_triangle const *triangle_a = geometry->triangles.get_element(triangle_index_a);
	connected_triangle const *triangle_b = geometry->triangles.get_element(triangle_index_b);

	return triangle_a->section_index > triangle_b->section_index;
}

bool connected_geometry::compare_triangle_designators_by_material(long const *a, long const *b, void const *_this)
{
	connected_geometry const *geometry = static_cast<connected_geometry const *>(_this);
	long triangle_index_a = VERTEX_TRIANGLE_DESIGNATOR_INDEX(*a);
	long triangle_index_b = VERTEX_TRIANGLE_DESIGNATOR_INDEX(*b);

	match_assert(THIS_FILE, 3312, _this);

	connected_triangle const *triangle_a = geometry->triangles.get_element(triangle_index_a);
	connected_triangle const *triangle_b = geometry->triangles.get_element(triangle_index_b);

	return triangle_a->material_index > triangle_b->material_index;
}

void connected_geometry::copy_point_data(connected_point *dest, connected_point const *src) const
{
	match_assert(THIS_FILE, 3326, dest);
	match_assert(THIS_FILE, 3327, src);

	dest->section_index = src->section_index;
	dest->position = src->position;
	csmemcpy(dest->node_indices, src->node_indices, sizeof(dest->node_indices));
	csmemcpy(dest->node_weights, src->node_weights, sizeof(dest->node_weights));
}

void connected_geometry::copy_vertex_data(connected_vertex *dest, connected_vertex const *src) const
{
	match_assert(THIS_FILE, 3345, dest);
	match_assert(THIS_FILE, 3346, src);

	dest->section_index = src->section_index;
	dest->material_index = src->material_index;
	dest->point_index = src->point_index;
	dest->normal = src->normal;
	csmemcpy(dest->texcoords, src->texcoords, sizeof(dest->texcoords));
	csmemcpy(dest->tangent_spaces, src->tangent_spaces, sizeof(dest->tangent_spaces));
}

void connected_geometry::copy_edge_data(connected_edge *dest, connected_edge const *src) const
{
	match_assert(THIS_FILE, 3362, dest);
	match_assert(THIS_FILE, 3363, src);

	dest->section_index = src->section_index;
	csmemcpy(dest->point_indices, src->point_indices, sizeof(dest->point_indices));
}

void connected_geometry::copy_triangle_data(connected_triangle *dest, connected_triangle const *src) const
{
	match_assert(THIS_FILE, 3375, dest);
	match_assert(THIS_FILE, 3376, src);

	dest->section_index = src->section_index;
	dest->subsection_index = src->subsection_index;
	dest->most_influential_node_index = src->most_influential_node_index;
	dest->material_index = src->material_index;
	dest->plane_designator = src->plane_designator;
	csmemcpy(dest->vertex_indices, src->vertex_indices, sizeof(dest->vertex_indices));
	csmemcpy(dest->edge_designators, src->edge_designators, sizeof(dest->edge_designators));
}

void connected_geometry::move_triangle(connected_triangle *dest, connected_triangle *src) const
{
	match_assert(THIS_FILE, 3433, dest);
	match_assert(THIS_FILE, 3434, src);

	copy_triangle_data(dest, src);
}

bool connected_geometry::compare_node_weighting(long const *const node_indices_a, real const *const node_weights_a, long const *const node_indices_b, real const *const node_weights_b, real epsilon) const
{
	long sorted_node_nums_a[MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];
	long sorted_node_nums_b[MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];
	long previous_node_index_a;
	long previous_node_index_b;
	long sorted_index_a = 0;
	long sorted_index_b = 0;
	long sorted_index;

	match_assert(THIS_FILE, 3599, node_indices_a);
	match_assert(THIS_FILE, 3600, node_indices_b);
	match_assert(THIS_FILE, 3601, node_weights_a);
	match_assert(THIS_FILE, 3602, node_weights_b);

	/* sort both by node index, highest first */
	previous_node_index_a = nodes.count;
	previous_node_index_b = nodes.count;

	for (sorted_index = 0; sorted_index < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT; sorted_index++)
	{
		long highest_node_index_a = NONE;
		long highest_node_index_b = NONE;
		long node_num;

		sorted_node_nums_a[sorted_index] = NONE;
		sorted_node_nums_b[sorted_index] = NONE;

		for (node_num = 0; node_num < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT; node_num++)
		{
			long node_index_a = node_indices_a[node_num];
			long node_index_b = node_indices_b[node_num];

			if (node_index_a > highest_node_index_a && node_index_a < previous_node_index_a)
			{
				sorted_node_nums_a[sorted_index] = node_num;
				highest_node_index_a = node_index_a;
			}

			if (node_index_b > highest_node_index_b && node_index_b < previous_node_index_b)
			{
				sorted_node_nums_b[sorted_index] = node_num;
				highest_node_index_b = node_index_b;
			}
		}

		if (sorted_node_nums_a[sorted_index] != NONE)
		{
			previous_node_index_a = node_indices_a[sorted_node_nums_a[sorted_index]];
		}

		if (sorted_node_nums_b[sorted_index] != NONE)
		{
			previous_node_index_b = node_indices_b[sorted_node_nums_b[sorted_index]];
		}
	}

	while (true)
	{
		long node_index_a = NONE;
		long node_index_b = NONE;
		real node_weight_a = 0.0f;
		real node_weight_b = 0.0f;

		if (sorted_index_a < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT)
		{
			long sorted_node_num = sorted_node_nums_a[sorted_index_a];

			if (sorted_node_num != NONE)
			{
				match_assert(THIS_FILE, 3665, sorted_node_num>=0 && sorted_node_num<MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT);
				node_index_a = node_indices_a[sorted_node_num];
				node_weight_a = node_weights_a[sorted_node_num];
			}
		}

		if (sorted_index_b < MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT)
		{
			long sorted_node_num = sorted_node_nums_b[sorted_index_b];

			if (sorted_node_num != NONE)
			{
				match_assert(THIS_FILE, 3679, sorted_node_num>=0 && sorted_node_num<MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT);
				node_index_b = node_indices_b[sorted_node_num];
				node_weight_b = node_weights_b[sorted_node_num];
			}
		}

		if (node_index_a == NONE && node_index_b == NONE)
		{
			break;
		}

		if (node_index_a != NONE && (node_index_a < node_index_b || node_index_b == NONE))
		{
			if (fabs(node_weight_a) > epsilon)
			{
				return false;
			}

			sorted_index_a++;
		}
		else if (node_index_b < node_index_a || node_index_a == NONE)
		{
			match_assert(THIS_FILE, 3705, node_index_b!=NONE);

			if (fabs(node_weight_b) > epsilon)
			{
				return false;
			}

			sorted_index_b++;
		}
		else
		{
			match_assert(THIS_FILE, 3718, node_index_b!=NONE);

			if (fabs(node_weight_a - node_weight_b) > epsilon)
			{
				return false;
			}

			sorted_index_a++;
			sorted_index_b++;
		}
	}

	return true;
}

bool connected_geometry::delete_point_vertex_index(long point_index, long vertex_index)
{
	connected_point *point = points.get_element(point_index);
	bool deleted = false;
	long vertex_index_index;

	for (vertex_index_index = 0; vertex_index_index < point->associated_vertex_indices.count; vertex_index_index++)
	{
		if (point->associated_vertex_indices.element(vertex_index_index) == vertex_index)
		{
			point->associated_vertex_indices.delete_element(vertex_index_index);
			deleted = true;
			break;
		}
	}

	return deleted;
}

bool connected_geometry::delete_point_edge_designator(long point_index, long edge_designator)
{
	connected_point *point = points.get_element(point_index);
	bool deleted = false;
	long edge_designator_index;

	for (edge_designator_index = 0; edge_designator_index < point->adjacent_edge_designators.count; edge_designator_index++)
	{
		if (point->adjacent_edge_designators.element(edge_designator_index) == edge_designator)
		{
			point->adjacent_edge_designators.delete_element(edge_designator_index);
			deleted = true;
			break;
		}
	}

	return deleted;
}

bool connected_geometry::delete_vertex_triangle_designator(long vertex_index, long triangle_designator)
{
	connected_vertex *vertex = vertices.get_element(vertex_index);
	bool deleted = false;
	long triangle_designator_index;

	for (triangle_designator_index = 0; triangle_designator_index < vertex->associated_triangle_designators.count; triangle_designator_index++)
	{
		if (vertex->associated_triangle_designators.element(triangle_designator_index) == triangle_designator)
		{
			vertex->associated_triangle_designators.delete_element(triangle_designator_index);
			deleted = true;
			break;
		}
	}

	return deleted;
}

bool connected_geometry::delete_edge_triangle_designator(long edge_index, long triangle_designator)
{
	connected_edge *edge = edges.get_element(edge_index);
	bool deleted = false;
	long triangle_designator_index;

	for (triangle_designator_index = 0; triangle_designator_index < edge->adjacent_triangle_designators.count; triangle_designator_index++)
	{
		if (edge->adjacent_triangle_designators.element(triangle_designator_index) == triangle_designator)
		{
			edge->adjacent_triangle_designators.delete_element(triangle_designator_index);
			deleted = true;
			break;
		}
	}

	return deleted;
}

bool connected_geometry::is_point_discarded(long point_index) const
{
	bool discarded = false;

	match_assert(THIS_FILE, 4305, points.is_valid_index(point_index));

	if (discarded_point_flags.count > 0)
	{
		match_assert(THIS_FILE, 4309, discarded_point_flags.elements);
		match_assert(THIS_FILE, 4310, discarded_point_flags.element_size==sizeof(dword));
		match_assert(THIS_FILE, 4311, discarded_point_flags.count==BIT_VECTOR_SIZE_IN_LONGS(points.count));
		discarded = discarded_point_flags.bit_vector_test_flag(point_index);
	}

	return discarded;
}

bool connected_geometry::is_vertex_discarded(long vertex_index) const
{
	bool discarded = false;

	match_assert(THIS_FILE, 4323, vertices.is_valid_index(vertex_index));

	if (discarded_vertex_flags.count > 0)
	{
		match_assert(THIS_FILE, 4327, discarded_vertex_flags.elements);
		match_assert(THIS_FILE, 4328, discarded_vertex_flags.element_size==sizeof(dword));
		match_assert(THIS_FILE, 4329, discarded_vertex_flags.count==BIT_VECTOR_SIZE_IN_LONGS(vertices.count));
		discarded = discarded_vertex_flags.bit_vector_test_flag(vertex_index);
	}

	return discarded;
}

bool connected_geometry::is_edge_discarded(long edge_index) const
{
	bool discarded = false;

	match_assert(THIS_FILE, 4341, edges.is_valid_index(edge_index));

	if (discarded_edge_flags.count > 0)
	{
		match_assert(THIS_FILE, 4345, discarded_edge_flags.elements);
		match_assert(THIS_FILE, 4346, discarded_edge_flags.element_size==sizeof(dword));
		match_assert(THIS_FILE, 4347, discarded_edge_flags.count==BIT_VECTOR_SIZE_IN_LONGS(edges.count));
		discarded = discarded_edge_flags.bit_vector_test_flag(edge_index);
	}

	return discarded;
}

bool connected_geometry::is_triangle_discarded(long triangle_index) const
{
	bool discarded = false;

	match_assert(THIS_FILE, 4359, triangles.is_valid_index(triangle_index));

	if (discarded_triangle_flags.count > 0)
	{
		match_assert(THIS_FILE, 4363, discarded_triangle_flags.elements);
		match_assert(THIS_FILE, 4364, discarded_triangle_flags.element_size==sizeof(dword));
		match_assert(THIS_FILE, 4365, discarded_triangle_flags.count==BIT_VECTOR_SIZE_IN_LONGS(triangles.count));
		discarded = discarded_triangle_flags.bit_vector_test_flag(triangle_index);
	}

	return discarded;
}

void connected_geometry::remap_discarded_points(array_template<long> const *point_remap_indices)
{
	match_assert(THIS_FILE, 4593, point_remap_indices);

	if (point_remap_indices->count > 0)
	{
		long vertex_index;
		long edge_index;

		match_assert(THIS_FILE, 4599, point_remap_indices->count>points.count);

		for (vertex_index = 0; vertex_index < vertices.count; vertex_index++)
		{
			connected_vertex *vertex = vertices.get_element(vertex_index);

			vertex->point_index = point_remap_indices->element(vertex->point_index);
			match_assert(THIS_FILE, 4608, points.is_valid_index(vertex->point_index));
		}

		for (edge_index = 0; edge_index < edges.count; edge_index++)
		{
			connected_edge *edge = edges.get_element(edge_index);

			edge->point_indices[0] = point_remap_indices->element(edge->point_indices[0]);
			edge->point_indices[1] = point_remap_indices->element(edge->point_indices[1]);
			match_assert(THIS_FILE, 4619, points.is_valid_index(edge->point_indices[0]));
			match_assert(THIS_FILE, 4620, points.is_valid_index(edge->point_indices[1]));
		}
	}
}

void connected_geometry::remap_discarded_vertices(array_template<long> const *vertex_remap_indices)
{
	match_assert(THIS_FILE, 4630, vertex_remap_indices);

	if (vertex_remap_indices->count > 0)
	{
		long point_index;
		long triangle_index;

		match_assert(THIS_FILE, 4636, vertex_remap_indices->count>vertices.count);

		for (point_index = 0; point_index < points.count; point_index++)
		{
			connected_point *point = points.get_element(point_index);

			remap_designator_array(&point->associated_vertex_indices, NONE, vertex_remap_indices);
			match_assert(THIS_FILE, 4645, check_indices_are_valid(&point->associated_vertex_indices, vertices.count, true));
		}

		for (triangle_index = 0; triangle_index < triangles.count; triangle_index++)
		{
			connected_triangle *triangle = triangles.get_element(triangle_index);

			triangle->vertex_indices[0] = vertex_remap_indices->element(triangle->vertex_indices[0]);
			triangle->vertex_indices[1] = vertex_remap_indices->element(triangle->vertex_indices[1]);
			triangle->vertex_indices[2] = vertex_remap_indices->element(triangle->vertex_indices[2]);
			match_assert(THIS_FILE, 4657, vertices.is_valid_index(triangle->vertex_indices[0]));
			match_assert(THIS_FILE, 4658, vertices.is_valid_index(triangle->vertex_indices[1]));
			match_assert(THIS_FILE, 4659, vertices.is_valid_index(triangle->vertex_indices[2]));
		}
	}
}

void connected_geometry::remap_discarded_edges(array_template<long> const *edge_remap_indices)
{
	match_assert(THIS_FILE, 4669, edge_remap_indices);

	if (edge_remap_indices->count > 0)
	{
		long point_index;
		long triangle_index;

		match_assert(THIS_FILE, 4675, edge_remap_indices->count>edges.count);

		for (point_index = 0; point_index < points.count; point_index++)
		{
			connected_point *point = points.get_element(point_index);

			remap_designator_array(&point->adjacent_edge_designators, POINT_EDGE_DESIGNATOR_INDEX_MASK, edge_remap_indices);
			match_assert(THIS_FILE, 4688, check_designators_are_valid(&point->adjacent_edge_designators, edges.count, POINT_EDGE_DESIGNATOR_SECONDARY_INDEX_BITS, POINT_EDGE_DESIGNATOR_SECONDARY_INDEX_RANGE, POINT_EDGE_DESIGNATOR_HAS_FLAG));
		}

		for (triangle_index = 0; triangle_index < triangles.count; triangle_index++)
		{
			connected_triangle *triangle = triangles.get_element(triangle_index);

			triangle->edge_designators[0] = remap_designator(triangle->edge_designators[0], TRIANGLE_EDGE_DESIGNATOR_INDEX_MASK, edge_remap_indices);
			triangle->edge_designators[1] = remap_designator(triangle->edge_designators[1], TRIANGLE_EDGE_DESIGNATOR_INDEX_MASK, edge_remap_indices);
			triangle->edge_designators[2] = remap_designator(triangle->edge_designators[2], TRIANGLE_EDGE_DESIGNATOR_INDEX_MASK, edge_remap_indices);
			match_assert(THIS_FILE, 4700, edges.is_valid_index(TRIANGLE_EDGE_DESIGNATOR_INDEX(triangle->edge_designators[0])));
			match_assert(THIS_FILE, 4701, edges.is_valid_index(TRIANGLE_EDGE_DESIGNATOR_INDEX(triangle->edge_designators[1])));
			match_assert(THIS_FILE, 4702, edges.is_valid_index(TRIANGLE_EDGE_DESIGNATOR_INDEX(triangle->edge_designators[2])));
		}
	}
}

void connected_geometry::remap_discarded_triangles(array_template<long> const *triangle_remap_indices)
{
	match_assert(THIS_FILE, 4712, triangle_remap_indices);

	if (triangle_remap_indices->count > 0)
	{
		long vertex_index;
		long edge_index;

		match_assert(THIS_FILE, 4718, triangle_remap_indices->count>triangles.count);

		for (vertex_index = 0; vertex_index < vertices.count; vertex_index++)
		{
			connected_vertex *vertex = vertices.get_element(vertex_index);

			remap_designator_array(&vertex->associated_triangle_designators, VERTEX_TRIANGLE_DESIGNATOR_INDEX_MASK, triangle_remap_indices);
			match_assert(THIS_FILE, 4731, check_designators_are_valid(&vertex->associated_triangle_designators, triangles.count, VERTEX_TRIANGLE_DESIGNATOR_SECONDARY_INDEX_BITS, VERTEX_TRIANGLE_DESIGNATOR_SECONDARY_INDEX_RANGE, VERTEX_TRIANGLE_DESIGNATOR_HAS_FLAG));
		}

		for (edge_index = 0; edge_index < edges.count; edge_index++)
		{
			connected_edge *edge = edges.get_element(edge_index);

			remap_designator_array(&edge->adjacent_triangle_designators, EDGE_TRIANGLE_DESIGNATOR_INDEX_MASK, triangle_remap_indices);
			match_assert(THIS_FILE, 4745, check_designators_are_valid(&edge->adjacent_triangle_designators, triangles.count, EDGE_TRIANGLE_DESIGNATOR_SECONDARY_INDEX_BITS, EDGE_TRIANGLE_DESIGNATOR_SECONDARY_INDEX_RANGE, EDGE_TRIANGLE_DESIGNATOR_HAS_FLAG));
		}
	}
}

bool connected_geometry::error_add_vertex(long report_index, error_report_state *error_state, long vertex_index, real radius, real_argb_color const *color) const
{
	connected_vertex const *vertex = vertices.get_element(vertex_index);
	connected_point const *point = points.get_element(vertex->point_index);

	return error_state->add_skinned_vertex(report_index, &point->position, point->node_indices, point->node_weights, MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT, radius, color);
}

bool connected_geometry::error_add_edge(long report_index, error_report_state *error_state, long edge_index, real_argb_color const *color) const
{
	connected_edge const *edge = edges.get_element(edge_index);
	connected_point const *point0 = points.get_element(edge->point_indices[0]);
	connected_point const *point1 = points.get_element(edge->point_indices[1]);
	long node_indices[2][MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];
	real node_weights[2][MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];

	csmemcpy(node_indices[0], point0->node_indices, sizeof(node_indices[0]));
	csmemcpy(node_indices[1], point1->node_indices, sizeof(node_indices[1]));
	csmemcpy(node_weights[0], point0->node_weights, sizeof(node_weights[0]));
	csmemcpy(node_weights[1], point1->node_weights, sizeof(node_weights[1]));

	return error_state->add_skinned_line(report_index, &point0->position, &point1->position, node_indices[0], node_weights[0], MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT, color);
}

bool connected_geometry::error_add_triangle(long report_index, error_report_state *error_state, long triangle_index, real_argb_color const *color, bool outline) const
{
	connected_triangle const *triangle = triangles.get_element(triangle_index);
	connected_vertex const *vertex0 = vertices.get_element(triangle->vertex_indices[0]);
	connected_vertex const *vertex1 = vertices.get_element(triangle->vertex_indices[1]);
	connected_vertex const *vertex2 = vertices.get_element(triangle->vertex_indices[2]);
	connected_point const *point0 = points.get_element(vertex0->point_index);
	connected_point const *point1 = points.get_element(vertex1->point_index);
	connected_point const *point2 = points.get_element(vertex2->point_index);
	long node_indices[k_vertices_per_triangle_count][MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];
	real node_weights[k_vertices_per_triangle_count][MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT];

	csmemcpy(node_indices[0], point0->node_indices, sizeof(node_indices[0]));
	csmemcpy(node_indices[1], point1->node_indices, sizeof(node_indices[1]));
	csmemcpy(node_indices[2], point2->node_indices, sizeof(node_indices[2]));
	csmemcpy(node_weights[0], point0->node_weights, sizeof(node_weights[0]));
	csmemcpy(node_weights[1], point1->node_weights, sizeof(node_weights[1]));
	csmemcpy(node_weights[2], point2->node_weights, sizeof(node_weights[2]));

	if (outline)
	{
		return error_state->add_skinned_triangle_outline(report_index, &point0->position, &point1->position, &point2->position, node_indices[0], node_weights[0], MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT, color);
	}
	else
	{
		return error_state->add_skinned_triangle(report_index, &point0->position, &point1->position, &point2->position, node_indices[0], node_weights[0], MAXIMUM_NODE_INDICES_PER_CONNECTED_POINT, color);
	}
}

bool connected_geometry::error_add_plane_triangles(long report_index, error_report_state *error_state, long plane_index, real_argb_color const *color, bool outline) const
{
	bool success = true;
	long triangle_index;

	match_assert(THIS_FILE, 6207, planes.is_valid_index(plane_index));

	for (triangle_index = 0; triangle_index < triangles.count; triangle_index++)
	{
		connected_triangle const *triangle = triangles.get_element(triangle_index);

		if (TRIANGLE_PLANE_DESIGNATOR_INDEX(triangle->plane_designator) == plane_index)
		{
			success = success && error_add_triangle(report_index, error_state, triangle_index, color, outline);
		}
	}

	return success;
}

void connected_geometry::report_summary(connected_geometry_summary *summary) const
{
	long region_index;

	match_assert(THIS_FILE, 6225, summary);

	csmemset(summary, 0, sizeof(*summary));
	summary->material_count = materials.count;
	summary->node_count = nodes.count;
	summary->marker_count = markers.count;
	summary->vertex_count = vertices.count;
	summary->point_count = points.count;
	summary->triangle_count = triangles.count;

	for (region_index = 0; region_index < regions.count; region_index++)
	{
		connected_region const *region = regions.get_element(region_index);
		long permutation_index;

		summary->region_count++;

		for (permutation_index = 0; permutation_index < region->permutations.count; permutation_index++)
		{
			connected_permutation const *permutation = region->permutations.get_element(permutation_index);

			summary->permutation_count++;
		}
	}

	{
		bool LOD_used[NUMBER_OF_GEOMETRY_DETAIL_LEVELS];
		long section_index;

		csmemset(LOD_used, false, sizeof(LOD_used));

		for (section_index = 0; section_index < sections.count; section_index++)
		{
			connected_section const *section = sections.get_element(section_index);

			if (section->highest_LOD_index >= 0 && section->highest_LOD_index < NUMBER_OF_GEOMETRY_DETAIL_LEVELS && !LOD_used[section->highest_LOD_index])
			{
				summary->LOD_count++;
				LOD_used[section->highest_LOD_index] = true;
			}
		}
	}
}

void connected_geometry::assert_geometry_is_valid(void) const
{
}

void connected_geometry::assert_meta_info_is_valid(void) const
{
}

// part 2
