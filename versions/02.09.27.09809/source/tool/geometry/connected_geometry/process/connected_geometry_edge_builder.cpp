/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/progress.h"
#include "memory/array.h"
#include "tool/geometry/connected_geometry/connected_geometry.h"
#include "tool/geometry/connected_geometry/process/connected_geometry_edge_builder.h"

/* ---------- constants */

#define THIS_FILE ".\\geometry\\connected_geometry\\process\\connected_geometry_edge_builder.cpp"

/* ---------- structures */

/* Only arrays of it are left, which nothing uses: its size and the constructor are certain, the names are guesses. */
struct connected_edge_builder_element
{
	connected_edge_builder_element()
	{
	}

	byte unused;
};

/* ---------- code */

connected_edge_builder::connected_edge_builder(connected_geometry *geometry, error_report_state *errors, bool check_edges)
{
	match_assert(THIS_FILE, 34, geometry);
	this->geometry = geometry;
	this->errors = errors;
	verbose = TEST_FLAG(geometry->parameter_flags, _connected_geometry_parameter_verbose_bit);
	this->check_edges = check_edges;
}

connected_edge_builder::~connected_edge_builder(void)
{
}

/* Reconstructed: rectangle3d_center, append and grow_fill of array_template<long> and bit_vector_resize of array_template<unsigned long> stand in
	the object, but what used them was dropped by the linker, with about 570 lines in front of build(). Name, parameters and code of this function
	are a guess, after what uses these four elsewhere in the tool: it collects the edges that meet the points in a box. */
void connected_geometry_find_edges_in_bounds(connected_geometry const *geometry, real_rectangle3d const *bounds, real_point3d *center, array_template<long> *edge_designators, array_template<unsigned long> *edge_flags)
{
	rectangle3d_center(bounds, center);

	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		connected_point const *point = geometry->points.get_element(point_index);

		if (point_in_rectangle3d(&point->position, bounds))
		{
			edge_designators->append(&point->adjacent_edge_designators);
		}
	}

	edge_flags->bit_vector_resize(geometry->edges.count);

	for (long index = 0; index < edge_designators->count; index++)
	{
		edge_flags->bit_vector_set_flag(POINT_EDGE_DESIGNATOR_INDEX(edge_designators->element(index)), true);
	}
}

bool connected_edge_builder::build(void)
{
	array_template<connected_edge_builder_element> point_elements;
	array_template<connected_edge_builder_element> edge_elements;

	begin();

	if (geometry->triangles.count > 0)
	{
		progress_new("building edges");
		for (long triangle_index = 0; triangle_index < geometry->triangles.count; triangle_index++)
		{
			connected_triangle *triangle = geometry->triangles.get_element(triangle_index);

			progress_update(triangle_index, geometry->triangles.count);
			for (long edge_num = 0; edge_num < k_edges_per_triangle_count; edge_num++)
			{
				connected_vertex const *vertex0 = geometry->vertices.get_element(triangle->vertex_indices[edge_num]);
				connected_point const *point0 = geometry->points.get_element(vertex0->point_index);
				connected_vertex const *vertex1 = geometry->vertices.get_element(triangle->vertex_indices[(edge_num + 1) % k_vertices_per_triangle_count]);
				bool edge_found = false;

				match_assert(THIS_FILE, 638, triangle->edge_designators[edge_num]==NONE);

				for (long adjacent_edge_index = 0; adjacent_edge_index < point0->adjacent_edge_designators.count; adjacent_edge_index++)
				{
					long edge_designator = *point0->adjacent_edge_designators.get_element(adjacent_edge_index);
					long edge_index = POINT_EDGE_DESIGNATOR_INDEX(edge_designator);
					long edge_endpoint = POINT_EDGE_DESIGNATOR_ENDPOINT(edge_designator);
					connected_edge *edge = geometry->edges.get_element(edge_index);

					match_assert(THIS_FILE, 647, edge_endpoint>=0 && edge_endpoint<k_vertices_per_line_count);

					if (edge->point_indices[1 - edge_endpoint] == vertex1->point_index)
					{
						triangle->edge_designators[edge_num] = edge_designator;
						*edge->adjacent_triangle_designators.get_new_element() = EDGE_TRIANGLE_DESIGNATOR(triangle_index, edge_num, edge_endpoint != 0);

						if (edge->section_index != triangle->section_index)
						{
							edge->section_index = NONE;
						}

						edge_found = true;
						break;
					}
				}

				if (!edge_found)
				{
					long edge_index = geometry->edges.new_element_index();
					connected_edge *edge = geometry->edges.get_element(edge_index);

					triangle->edge_designators[edge_num] = TRIANGLE_EDGE_DESIGNATOR(edge_index, false);
					edge->point_indices[0] = vertex0->point_index;
					edge->point_indices[1] = vertex1->point_index;
					edge->section_index = triangle->section_index;
					*edge->adjacent_triangle_designators.get_new_element() = EDGE_TRIANGLE_DESIGNATOR(triangle_index, edge_num, false);

					for (long edge_endpoint = 0; edge_endpoint < k_vertices_per_line_count; edge_endpoint++)
					{
						connected_point *point = geometry->points.get_element(edge->point_indices[edge_endpoint]);

						*point->adjacent_edge_designators.get_new_element() = POINT_EDGE_DESIGNATOR(edge_index, edge_endpoint);
					}
				}
			}
		}
		progress_done();
	}

	end();

	return true;
}

void connected_edge_builder::begin(void)
{
	match_assert(THIS_FILE, 704, geometry);
	match_assert(THIS_FILE, 706, TEST_BIT(geometry->status_flags, _connected_geometry_status_built_geometry_bit));
	match_assert(THIS_FILE, 708, !TEST_BIT(geometry->status_flags, _connected_geometry_status_built_edges_bit));

	geometry->remove_section_status_relation(
		FLAG(_connected_geometry_status_edges_separated_by_section_bit)
		| FLAG(_connected_geometry_status_edges_sorted_by_section_bit));

	csmemset(&diagnostics, 0, sizeof(diagnostics));
}

void connected_edge_builder::end(void)
{
	match_assert(THIS_FILE, 734, geometry);

	SET_FLAG(geometry->status_flags, _connected_geometry_status_built_edges_bit, true);

	if (verbose)
	{
		print_diagnostics();
	}
}

void connected_edge_builder::print_diagnostics(void)
{
	match_assert(THIS_FILE, 755, geometry);
	match_assert(THIS_FILE, 756, TEST_BIT(geometry->status_flags, _connected_geometry_status_built_edges_bit));
}
