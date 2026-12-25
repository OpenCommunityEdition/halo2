/*
TEXTURE_ATLAS.CPP

The lightmap textures: the triangles of a section are laid out in charts, the charts are cut into subcharts whose
triangles do not overlap, the light of every pixel is computed, and the subcharts are packed into one bitmap.
*/

/* ---------- headers */

#include "tool/lightmaps/texture_atlas.h"

#include "cseries/sort.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/parametrized_geometry.h"

/* ---------- constants */

#define THIS_FILE "lightmaps\\texture_atlas.cpp"

/* ---------- types */

struct s_sorted_triangle_entry
{
	long chart_index;
	long triangle_index;
};

/* ---------- code */

// part 1

void c_texture_chart_triangle_fragment::build(long parameterized_triangle_index, real_point2d const *p0, real_point2d const *p1, real_point2d const *p2)
{
	m_parameterized_triangle_index = parameterized_triangle_index;
	m_clipped_point_count = 3;
	m_clipped_points[0] = *p0;
	m_clipped_points[1] = *p1;
	m_clipped_points[2] = *p2;
	m_points[0] = *p0;
	m_points[1] = *p1;
	m_points[2] = *p2;
}

static bool triangles_intersect2d(real_point2d const *triangle0, real_point2d const *triangle1)
{
	real_point2d const *triangles[2];
	short triangle_index;

	triangles[0] = triangle0;
	triangles[1] = triangle1;

	for (triangle_index = 0; triangle_index < 2; triangle_index++)
	{
		real_point2d const *triangle = triangles[triangle_index];
		real_point2d const *other_triangle = triangles[!triangle_index];
		short edge_index;

		for (edge_index = 0; edge_index < 3; edge_index++)
		{
			real_plane2d plane;
			short point_index;

			plane2d_from_points(&plane, &triangle[edge_index], &triangle[edge_index == 2 ? 0 : edge_index + 1]);

			for (point_index = 0; point_index < 3; point_index++)
			{
				if (plane2d_distance_to_point(&plane, &other_triangle[point_index]) > _valid_real_epsilon)
				{
					break;
				}
			}

			if (point_index == 3)
			{
				return false;
			}
		}
	}

	return true;
}

bool c_texture_chart_triangle_fragment::clip_by_rectangle(real_rectangle2d const *bounds)
{
	bool result = true;
	c_texture_chart_triangle_fragment temporary_fragment;
	c_texture_chart_triangle_fragment *source = this;
	c_texture_chart_triangle_fragment *destination = &temporary_fragment;
	long side_index;

	for (side_index = 0; result && side_index < 4; side_index++)
	{
		c_texture_chart_triangle_fragment *swap;
		real_plane2d plane;

		switch (side_index)
		{
		case 0:
			plane.n.i = 1.0f;
			plane.n.j = 0.0f;
			plane.d = bounds->x1;
			break;
		case 1:
			plane.n.i = -1.0f;
			plane.n.j = 0.0f;
			plane.d = -bounds->x0;
			break;
		case 2:
			plane.n.i = 0.0f;
			plane.n.j = 1.0f;
			plane.d = bounds->y1;
			break;
		case 3:
			plane.n.i = 0.0f;
			plane.n.j = -1.0f;
			plane.d = -bounds->y0;
			break;
		}

		destination->m_clipped_point_count = plane2d_clip_polygon(&plane, false, _real_epsilon, source->m_clipped_point_count, source->m_clipped_points, k_maximum_clipped_triangle_points, destination->m_clipped_points);
		if (destination->m_clipped_point_count < 3)
		{
			result = false;
		}

		swap = source;
		source = destination;
		destination = swap;
	}

	return result;
}

inline bool c_texture_chart_subchart::pixel_is_empty(long x, long y)
{
	long width = m_bounds.x1 - m_bounds.x0;
	long height = m_bounds.y1 - m_bounds.y0;
	long subbox_count = m_empty_subboxes.size();
	bool empty = true;
	long subbox_index;

	if (x < 0 || x >= width || y < 0 || y >= height)
	{
		empty = false;
	}

	for (subbox_index = 0; empty && subbox_index < subbox_count; subbox_index++)
	{
		rectangle2d const *subbox = &m_empty_subboxes[subbox_index];

		if (subbox->x0 <= x && subbox->x1 > x && subbox->y0 <= y && subbox->y1 > y)
		{
			empty = false;
		}
	}

	if (empty)
	{
		empty = (m_pixels[x + y * width] & 0xFF000000) != 0xFF000000;
	}

	return empty;
}

void c_texture_chart::get_flattened_triangle_neighbors(long triangle_index, long *neighbors)
{
	long parameterized_triangle_index;
	c_parameterized_triangle const *parameterized_triangle;
	long edge_index;

	match_assert(THIS_FILE, 358, m_parameterized_geometry);
	match_assert(THIS_FILE, 359, neighbors);

	parameterized_triangle_index = m_triangles[triangle_index].m_parameterized_triangle_index;
	parameterized_triangle = &m_parameterized_geometry->m_triangles[parameterized_triangle_index];

	for (edge_index = 0; edge_index < 3; edge_index++)
	{
		c_parameterized_edge const *parameterized_edge = &m_parameterized_geometry->m_edges[parameterized_triangle->m_edge_indices[edge_index]];
		long neighbor_index = NONE;
		long parameterized_neighbor_index;

		if (parameterized_edge->m_triangle_indices[0] == parameterized_triangle_index)
		{
			parameterized_neighbor_index = parameterized_edge->m_triangle_indices[1];
		}
		else
		{
			match_assert(THIS_FILE, 377, parameterized_edge->m_triangle_indices[1]==parameterized_triangle_index);
			parameterized_neighbor_index = parameterized_edge->m_triangle_indices[0];
		}

		if (parameterized_neighbor_index != NONE)
		{
			neighbor_index = m_flattened_triangle_indices[parameterized_neighbor_index];
		}

		neighbors[edge_index] = neighbor_index;
	}
}

void c_texture_chart::get_packed_triangle_vertices(long triangle_index, real_point2d *points)
{
	c_texture_chart_triangle const *triangle = &m_triangles[triangle_index];
	c_texture_chart_subchart const *subchart;
	long vertex_index;

	match_assert(THIS_FILE, 443, triangle->m_subchart_index!=NONE);
	match_assert(THIS_FILE, 444, points);

	subchart = &m_subcharts[triangle->m_subchart_index];

	for (vertex_index = 0; vertex_index < 3; vertex_index++)
	{
		points[vertex_index] = m_vertices[triangle->m_vertex_indices[vertex_index]].m_point;
	}

	for (vertex_index = 0; vertex_index < 3; vertex_index++)
	{
		points[vertex_index].x -= subchart->m_real_bounds.x0;
		points[vertex_index].y -= subchart->m_real_bounds.y0;
	}

	do
	{
		if (subchart->m_rotated)
		{
			std::swap(points[0].x, points[0].y);
			std::swap(points[1].x, points[1].y);
			std::swap(points[2].x, points[2].y);
		}

		points[0].x += subchart->m_packed_bounds.x0;
		points[0].y += subchart->m_packed_bounds.y0;
		points[1].x += subchart->m_packed_bounds.x0;
		points[1].y += subchart->m_packed_bounds.y0;
		points[2].x += subchart->m_packed_bounds.x0;
		points[2].y += subchart->m_packed_bounds.y0;

		subchart = subchart->m_parent;
	}
	while (subchart);
}

void c_texture_chart::get_subchart_relative_triangle_vertices(long triangle_index, real_point2d *points)
{
	c_texture_chart_triangle const *triangle = &m_triangles[triangle_index];
	c_texture_chart_subchart const *subchart;

	match_assert(THIS_FILE, 492, triangle->m_subchart_index!=NONE);
	match_assert(THIS_FILE, 493, points);

	subchart = &m_subcharts[triangle->m_subchart_index];

	points[0].x = m_vertices[triangle->m_vertex_indices[0]].m_point.x - subchart->m_real_bounds.x0;
	points[0].y = m_vertices[triangle->m_vertex_indices[0]].m_point.y - subchart->m_real_bounds.y0;
	points[1].x = m_vertices[triangle->m_vertex_indices[1]].m_point.x - subchart->m_real_bounds.x0;
	points[1].y = m_vertices[triangle->m_vertex_indices[1]].m_point.y - subchart->m_real_bounds.y0;
	points[2].x = m_vertices[triangle->m_vertex_indices[2]].m_point.x - subchart->m_real_bounds.x0;
	points[2].y = m_vertices[triangle->m_vertex_indices[2]].m_point.y - subchart->m_real_bounds.y0;
}

/* Unfolds the triangle on the other side of an edge onto the plane of the first one. */
static void place_adjascent_triangle(c_parameterized_geometry const *geometry, long triangle_index, real_point2d const *points, long side_index, long adjascent_triangle_index, real_point2d *adjascent_points, long adjascent_side_index)
{
	c_parameterized_triangle const *triangle = &geometry->m_triangles[triangle_index];
	c_parameterized_triangle const *adjascent_triangle = &geometry->m_triangles[adjascent_triangle_index];
	real scale = geometry->m_edges[triangle->m_edge_indices[side_index]].m_length / geometry->m_edges[adjascent_triangle->m_edge_indices[adjascent_side_index]].m_length;
	bool flipped = false;
	long opposite_vertex_index = (adjascent_side_index + 2) % 3;
	real_point2d opposite_point = geometry->m_vertices[adjascent_triangle->m_vertex_indices[opposite_vertex_index]].m_point;
	real_matrix4x3 matrix;
	real_matrix4x3 adjascent_matrix;
	real_vector2d edge0;
	real_vector2d edge1;
	real_point3d point;
	long pass_index;

	vector_from_points2d(&points[0], &points[1], &edge0);
	vector_from_points2d(&points[0], &points[2], &edge1);
	set_real_point3d(&point, opposite_point.x, opposite_point.y, 0.0f);

	if (cross_product2d(&edge1, &edge0) < _real_epsilon)
	{
		flipped = true;
	}

	for (pass_index = 0; pass_index < 2; pass_index++)
	{
		real_matrix4x3 *current_matrix = pass_index ? &matrix : &adjascent_matrix;
		c_parameterized_triangle const *current_triangle = pass_index ? triangle : adjascent_triangle;
		long index0 = pass_index ? side_index : (adjascent_side_index + 1) % 3;
		long index1 = pass_index ? (side_index + 1) % 3 : adjascent_side_index;
		real_point2d p0 = pass_index ? points[index0] : geometry->m_vertices[current_triangle->m_vertex_indices[index0]].m_point;
		real_point2d p1 = pass_index ? points[index1] : geometry->m_vertices[current_triangle->m_vertex_indices[index1]].m_point;
		real_point3d position;
		real_vector3d forward;
		real_vector3d up;

		set_real_point3d(&position, p0.x, p0.y, 0.0f);
		up = *global_up3d;
		if (pass_index && flipped)
		{
			up = *global_down3d;
		}

		set_real_vector3d(&forward, p1.x - p0.x, p1.y - p0.y, 0.0f);
		normalize3d(&forward);
		matrix4x3_from_point_and_vectors(current_matrix, &position, &forward, &up);
	}

	matrix4x3_inverse_transform_point(&adjascent_matrix, &point, &point);
	point.x *= scale;
	point.y *= scale;
	matrix4x3_transform_point(&matrix, &point, &point);
	set_real_point2d(&opposite_point, point.x, point.y);

	adjascent_points[adjascent_side_index] = points[(side_index + 1) % 3];
	adjascent_points[(adjascent_side_index + 1) % 3] = points[side_index];
	adjascent_points[opposite_vertex_index] = opposite_point;
}

void c_texture_atlas::prepare_for_rasterization()
{
	long chart_count = m_charts.size();
	long chart_index;

	for (chart_index = 0; chart_index < chart_count; chart_index++)
	{
		c_texture_chart *chart = &m_charts[chart_index];
		long triangle_count = chart->m_triangles.size();
		long triangle_index;

		for (triangle_index = 0; triangle_index < triangle_count; triangle_index++)
		{
			c_texture_chart_triangle *triangle = &chart->m_triangles[triangle_index];
			real_point2d subchart_relative_vertices[3];

			chart->get_subchart_relative_triangle_vertices(triangle_index, subchart_relative_vertices);
			csmemcpy(triangle->m_subchart_relative_vertices, subchart_relative_vertices, sizeof(subchart_relative_vertices));

			triangle->m_ymin = MIN(subchart_relative_vertices[0].y, MIN(subchart_relative_vertices[1].y, subchart_relative_vertices[2].y));
			triangle->m_ymax = MAX(subchart_relative_vertices[0].y, MAX(subchart_relative_vertices[1].y, subchart_relative_vertices[2].y));

			match_assert(THIS_FILE, 1273, triangle->m_ymin<=subchart_relative_vertices[0].y);
			match_assert(THIS_FILE, 1274, triangle->m_ymin<=subchart_relative_vertices[1].y);
			match_assert(THIS_FILE, 1275, triangle->m_ymin<=subchart_relative_vertices[2].y);
			match_assert(THIS_FILE, 1276, triangle->m_ymax>=subchart_relative_vertices[0].y);
			match_assert(THIS_FILE, 1277, triangle->m_ymax>=subchart_relative_vertices[1].y);
			match_assert(THIS_FILE, 1278, triangle->m_ymax>=subchart_relative_vertices[2].y);
		}
	}
}

static bool compare_sorted_triangle_entries(void const *p1, void const *p2, void const *compare_data)
{
	s_sorted_triangle_entry const *entry1 = (s_sorted_triangle_entry const *)p1;
	s_sorted_triangle_entry const *entry2 = (s_sorted_triangle_entry const *)p2;
	c_texture_atlas const *atlas = (c_texture_atlas const *)compare_data;

	return atlas->m_charts[entry1->chart_index].m_triangles[entry1->triangle_index].m_ymin > atlas->m_charts[entry2->chart_index].m_triangles[entry2->triangle_index].m_ymin;
}

void c_texture_atlas::compute_per_vertex_info()
{
	long chart_count = m_charts.size();
	long chart_index;

	for (chart_index = 0; chart_index < chart_count; chart_index++)
	{
		c_texture_chart *chart = &m_charts[chart_index];
		long vertex_count = chart->m_vertices.size();
		long triangle_count = chart->m_triangles.size();
		long triangle_index;
		long vertex_index;

		for (vertex_index = 0; vertex_index < vertex_count; vertex_index++)
		{
			s_texture_chart_vertex *vertex = &chart->m_vertices[vertex_index];

			vertex->m_sample_count = 0;
			vertex->m_incident_direction = *global_zero_vector3d;
			vertex->m_color = *global_real_rgb_black;
		}

		for (triangle_index = 0; triangle_index < triangle_count; triangle_index++)
		{
			c_texture_chart_triangle const *triangle = &chart->m_triangles[triangle_index];
			s_texture_chart_vertex *vertices[3];
			c_parameterized_vertex const *parameterized_vertices[3];
			long intermediate_vertex_indices[3];
			c_lightmap_intermediate_vertex const *intermediate_vertices[3];
			real_point3d const *points[3];
			real_plane3d plane;
			real_vector3d normal;
			real_point3d center;
			real_vector3d incident_direction;
			real incident_intensity;
			real_rgb_color radiance;
			long index;

			for (index = 0; index < 3; index++)
			{
				vertices[index] = &chart->m_vertices[triangle->m_vertex_indices[index]];
			}

			for (index = 0; index < 3; index++)
			{
				parameterized_vertices[index] = &m_parameterized_geometry->m_vertices[vertices[index]->m_parameterized_vertex_index];
			}

			for (index = 0; index < 3; index++)
			{
				intermediate_vertex_indices[index] = parameterized_vertices[index]->m_intermediate_vertex_index;
			}

			for (index = 0; index < 3; index++)
			{
				intermediate_vertices[index] = &m_parameterized_geometry->m_intermediate_geometry->m_vertices[intermediate_vertex_indices[index]];
			}

			for (index = 0; index < 3; index++)
			{
				points[index] = &intermediate_vertices[index]->m_position;
			}

			plane3d_from_points(&plane, points[0], points[1], points[2]);
			normal = plane.n;

			center.x = points[0]->x + points[1]->x + points[2]->x;
			center.y = points[0]->y + points[1]->y + points[2]->y;
			center.z = points[0]->z + points[1]->z + points[2]->z;
			scale_vector3d((real_vector3d const *)&center, 1.0f / 3.0f, (real_vector3d *)&center);

			compute_incident_radiosity_at_point(&center, &normal, &incident_direction, &incident_intensity);
			scale_vector3d(&incident_direction, incident_intensity, &incident_direction);
			compute_dynamic_direct_radiance_at_point(&center, &normal, &radiance);

			for (index = 0; index < 3; index++)
			{
				s_texture_chart_vertex *vertex = vertices[index];

				add_vectors3d(&vertex->m_incident_direction, &incident_direction, &vertex->m_incident_direction);
				add_real_rgb_colors(&vertex->m_color, &radiance, &vertex->m_color);
				vertex->m_sample_count++;
			}

			/* original bugs: the point near the first vertex is taken for all three, and the light of the center is scaled again instead of the new one */
			for (index = 0; index < 3; index++)
			{
				s_texture_chart_vertex *vertex;
				real_vector3d center_to_vertex;
				real_point3d point;
				real_vector3d vertex_incident_direction;
				real vertex_incident_intensity;

				vector_from_points3d(&center, points[0], &center_to_vertex);
				point_from_line3d(&center, &center_to_vertex, 0.75f, &point);
				compute_incident_radiosity_at_point(&point, &normal, &vertex_incident_direction, &vertex_incident_intensity);
				scale_vector3d(&incident_direction, incident_intensity, &incident_direction);
				vertex = vertices[index];
				add_vectors3d(&vertex->m_incident_direction, &vertex_incident_direction, &vertex->m_incident_direction);
				vertex->m_sample_count++;
			}
		}

		for (vertex_index = 0; vertex_index < vertex_count; vertex_index++)
		{
			s_texture_chart_vertex *vertex = &chart->m_vertices[vertex_index];

			scale_vector3d(&vertex->m_incident_direction, 1.0f / vertex->m_sample_count, &vertex->m_incident_direction);
			vertex->m_incident_intensity = normalize3d(&vertex->m_incident_direction);

			scale_real_rgb_color(&vertex->m_color, 1.0f / (vertex->m_sample_count / 2), &vertex->m_color);
			radiance_to_color(&vertex->m_color, &vertex->m_color);
			vertex->m_color.red = PIN(vertex->m_color.red, 0.0f, 1.0f);
			vertex->m_color.green = PIN(vertex->m_color.green, 0.0f, 1.0f);
			vertex->m_color.blue = PIN(vertex->m_color.blue, 0.0f, 1.0f);
		}
	}
}

// part 2
