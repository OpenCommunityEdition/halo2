/*
TEXTURE_ATLAS.CPP

The lightmap textures: the triangles of a section are laid out in charts, the charts are cut into subcharts whose
triangles do not overlap, the light of every pixel is computed, and the subcharts are packed into one bitmap.
*/

/* ---------- headers */

#include "tool/lightmaps/texture_atlas.h"
#include "tool/lightmaps/lightmap_light.h"

#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_macros.h"
#include "bitmaps/bitmaps.h"
#include "cseries/cseries_errors.h"
#include "cseries/progress.h"
#include "cseries/sort.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_proxy.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/parametrized_geometry.h"

#include <algorithm>
#include <math.h>
#include <queue>
#include <stdio.h>
#include "tool/geometry/intermediate_geometry/intermediate_geometry.h"
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\lightmaps\\texture_atlas.cpp"

/* The directions in which a box is moved until it meets the bounds or another box. */
enum
{
	_packing_direction_positive_y = 0,
	_packing_direction_negative_y,
	_packing_direction_positive_x,
	_packing_direction_negative_x
};

/* The pixels that no triangle covers are not opaque: they may be used by other subcharts. */
#define PIXEL32_IS_OPAQUE(pixel) (PIXEL32_ALPHA_BITS(pixel) == 0xff000000)

/* the red of a pixel that no triangle covers */
#define NO_RADIANCE -1.0f

/* the green of a pixel whose samples all lie inside of the geometry: it gets the light of a pixel beside it */
#define SOLID_PIXEL_GREEN 42.0f

/* triangles that are nearer to each other than this many pixels do not go into one subchart */
#define MINIMUM_TRIANGLE_SEPARATION 1.0f

/* a subchart is made smaller as long as the colors of the pixels that become one differ less than this */
#define MAXIMUM_COLOR_DIFFERENCE 0.015625f

#define MAXIMUM_ATLAS_SIZE 1024.0f

#define LARGER_MAGNITUDE(a, b) (fabs(a) > fabs(b) ? (a) : (b))

enum
{
	k_empty_subbox_seed_count = 9,
	k_sample_offset_count = 17,
	k_pixels_per_smaller_pixel = 2,
	k_neighbor_pixel_count = 8
};

/* ---------- types */

struct packable_box
{
	static bool sort_by_area(packable_box const &a, packable_box const &b)
	{
		return a.bounds.x1 - a.bounds.x0 > b.bounds.x1 - b.bounds.x0;
	}

	void placed_rectangle(long_rectangle2d *rectangle) const
	{
		rectangle->x0 = bounds.x0 + offset.x;
		rectangle->x1 = bounds.x1 + offset.x;
		rectangle->y0 = bounds.y0 + offset.y;
		rectangle->y1 = bounds.y1 + offset.y;
	}

	bool move(long direction, std::list<packable_box *> *placed_boxes, long_point2d *bounds);

	long_rectangle2d bounds;
	long_point2d offset;
	long chart_index;
	long subchart_index;
	bool rotated;
};

struct s_get_pixel_color_data
{
	c_lightmap_vector<c_texture_chart_triangle_fragment> fragments;
	real_rectangle2d bounds;
};

/* A triangle of a subchart, sorted by the row where it begins. */
struct s_sorted_triangle
{
	long triangle_index;
};

struct s_find_neighbor_fragments_helper
{
	/* the fragment beside which the triangle lies, NONE for the first ones */
	long fragment_index;

	long parameterized_triangle_index;
};

/* ---------- prototypes */

static void place_adjascent_triangle(c_parameterized_geometry const *geometry, long triangle_index, real_point2d const *points, long side_index, long adjascent_triangle_index, real_point2d *adjascent_points, long adjascent_side_index);
/* lightmaps_util.cpp */
void radiance_to_output_color(real_rgb_radiance const *radiance, real_linear_rgb_color *color);

/* ---------- globals */

static long sampled_pixel_count;

/* ---------- code */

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
		short edge_index = 0;
		real_point2d const *other_triangle = triangles[!triangle_index];

		for (; edge_index < 3; edge_index++)
		{
			real_vector2d normal;
			real distance;
			short point_index;
			long current_index = edge_index;
			long next_index = edge_index == 2 ? 0 : current_index + 1;

			normal.i = triangle[next_index].y - triangle[current_index].y;
			normal.j = triangle[current_index].x - triangle[next_index].x;
			normalize2d(&normal);
			distance = dot_product2d((real_vector2d const *)&triangle[current_index], &normal);

			for (point_index = 0; point_index < 3; point_index++)
			{
				if (dot_product2d((real_vector2d const *)&other_triangle[point_index], &normal) - distance > _valid_real_epsilon)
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

void c_texture_chart_triangle_fragment::get_center(real_point2d *center) const
{
	*center = *global_origin2d;
	for (long point_index = 0; point_index < m_clipped_point_count; point_index++)
	{
		center->x += m_clipped_points[point_index].x;
		center->y += m_clipped_points[point_index].y;
	}
	center->x /= m_clipped_point_count;
	center->y /= m_clipped_point_count;
}

/* true if a corner of one of the triangles is near an edge of the other */
static bool triangles_touch2d(real_point2d const *triangle0, real_point2d const *triangle1)
{
	for (long pass_index = 0; pass_index < 2; pass_index++)
	{
		real_point2d const *triangle = pass_index ? triangle0 : triangle1;
		real_point2d const *other_triangle = pass_index ? triangle1 : triangle0;

		for (long edge_index = 0; edge_index < 3; edge_index++)
		{
			for (long point_index = 0; point_index < 3; point_index++)
			{
				real_point2d const *point0 = &triangle[edge_index];
				real_point2d const *point1 = &triangle[(edge_index + 1) % 3];
				real_vector2d edge;
				real length_squared;

				vector_from_points2d(point0, point1, &edge);
				length_squared = magnitude_squared2d(&edge);

				if (length_squared > _real_epsilon)
				{
					real_vector2d offset;
					real t;
					real x;
					real y;

					vector_from_points2d(point0, &other_triangle[point_index], &offset);
					t = dot_product2d(&edge, &offset) / length_squared;
					t = PIN(t, 0.0f, 1.0f);
					point_from_line2d((real_point2d *)&offset, &edge, -t, (real_point2d *)&offset);
					x = fabs(offset.i);
					y = fabs(offset.j);
					if (MAX(x, y) <= MINIMUM_TRIANGLE_SEPARATION)
					{
						return true;
					}
				}
			}
		}
	}

	return false;
}

void radiance_to_pixel_color(real_rgb_radiance const *radiance, real_rgb_color *color)
{
	real_linear_rgb_color linear_color;

	radiance_to_output_color(radiance, &linear_color);
	color_regamma(&linear_color, color);
	color->red = PIN(color->red, 0.0f, 1.0f);
	color->green = PIN(color->green, 0.0f, 1.0f);
	color->blue = PIN(color->blue, 0.0f, 1.0f);
}

inline real_rgb_radiance const *c_texture_chart_subchart::get_pixel(long x, long y) const
{
	return &m_pixels.begin()[x + y * m_width];
}

/* false if no triangle covers the pixel */
inline bool c_texture_chart_subchart::get_valid_pixel(long x, long y, real_rgb_radiance *pixel) const
{
	bool result = false;

	if (x >= 0 && x < m_width && y >= 0 && y < m_height)
	{
		real_rgb_radiance const *source = get_pixel(x, y);

		if (source->red >= 0.0f)
		{
			*pixel = *source;
			result = true;
		}
	}

	return result;
}

long c_texture_chart_subchart::get_valid_pixel_count() const
{
	long width = m_bounds.x1 - m_bounds.x0;
	long height = m_bounds.y1 - m_bounds.y0;
	long valid_pixel_count = 0;

	for (long y = 0; y < height; y++)
	{
		for (long x = 0; x < width; x++)
		{
			if (!(m_pixels[x + y * width].red < 0.0f))
			{
				valid_pixel_count++;
			}
		}
	}

	return valid_pixel_count;
}

bool c_texture_chart_subchart::pixel_is_empty(long x, long y) const
{
	long subbox_index;
	long subbox_count = m_empty_subboxes.size();
	bool result = false;

	for (subbox_index = 0; !result && subbox_index < subbox_count; subbox_index++)
	{
		long_rectangle2d const *subbox = &m_empty_subboxes[subbox_index];

		if (subbox->x0 <= x && subbox->x1 > x && subbox->y0 <= y && subbox->y1 > y)
		{
			return false;
		}
	}

	{
		long_point2d size;

		size.x = m_width;
		size.y = m_height;
		result = x >= 0 && x < size.x && y >= 0 && y < size.y && m_pixels[x + y * size.x].red < 0.0f;
	}

	return result;
}

/* true if the triangles have a vertex in common, however it is laid out */
bool c_texture_chart::triangles_share_vertex(long triangle_index0, long triangle_index1)
{
	c_texture_chart_triangle const *triangle0 = &m_triangles[triangle_index0];
	c_texture_chart_triangle const *triangle1 = &m_triangles[triangle_index1];
	bool result = false;

	for (long index0 = 0; index0 < k_vertices_per_triangle_count && !result; index0++)
	{
		long parameterized_vertex_index = get_vertex(triangle0->m_vertex_indices[index0])->parameterized_vertex_index;

		for (long index1 = 0; index1 < k_vertices_per_triangle_count && !result; index1++)
		{
			if (parameterized_vertex_index == get_vertex(triangle1->m_vertex_indices[index1])->parameterized_vertex_index)
			{
				result = true;
			}
		}
	}

	return result;
}

void c_texture_chart::get_flattened_triangle_neighbors(long triangle_index, long *neighbors)
{
	long parameterized_triangle_index;
	c_parameterized_triangle const *parameterized_triangle;
	long edge_index;

	match_assert(THIS_FILE, 385, m_parameterized_geometry);
	match_assert(THIS_FILE, 386, neighbors);

	parameterized_triangle_index = m_triangles[triangle_index].m_parameterized_triangle_index;
	parameterized_triangle = m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index);

	for (edge_index = 0; edge_index < 3; edge_index++)
	{
		long neighbor_index = NONE;
		c_parameterized_edge const *parameterized_edge = m_parameterized_geometry->m_edges.get_element(parameterized_triangle->m_edge_indices[edge_index]);
		long parameterized_neighbor_index;

		if (parameterized_edge->m_triangle_indices[0] == parameterized_triangle_index)
		{
			parameterized_neighbor_index = parameterized_edge->m_triangle_indices[1];
		}
		else
		{
			match_assert(THIS_FILE, 404, parameterized_edge->m_triangle_indices[1]==parameterized_triangle_index);
			parameterized_neighbor_index = parameterized_edge->m_triangle_indices[0];
		}

		if (parameterized_neighbor_index != NONE)
		{
			neighbor_index = m_parameterized_triangle_triangle_indices[parameterized_neighbor_index];
		}

		neighbors[edge_index] = neighbor_index;
	}
}

void c_texture_chart::get_packed_triangle_vertices(long triangle_index, real_point2d *points)
{
	c_texture_chart_subchart const *subchart;
	long point_index;
	c_texture_chart_triangle const *triangle = &m_triangles[triangle_index];

	match_assert(THIS_FILE, 470, triangle->m_subchart_index!=NONE);
	match_assert(THIS_FILE, 471, points);

	long subchart_index = triangle->m_subchart_index;
	subchart = get_subchart(subchart_index);

	for (point_index = 0; point_index < 3; point_index++)
	{
		points[point_index] = get_vertex(triangle->m_vertex_indices[point_index])->point;
	}

	for (point_index = 0; point_index < 3; point_index++)
	{
		real x0 = subchart->m_real_bounds.x0;
		points[point_index].x -= x0;

		real y0 = subchart->m_real_bounds.y0;
		points[point_index].y -= y0;
	}

	if (subchart->m_reduction_count)
	{
		for (point_index = 0; point_index < 3; point_index++)
		{
			points[point_index].x = points[point_index].x / (1 << subchart->m_reduction_count) + 1.0f;
			points[point_index].y = points[point_index].y / (1 << subchart->m_reduction_count) + 1.0f;
		}
	}

	do
	{
		if (subchart->m_rotated)
		{
			long swap_index;

			for (swap_index = 0; swap_index < 3; swap_index++)
			{
				std::swap(points[swap_index].x, points[swap_index].y);
			}
		}

		for (point_index = 0; point_index < 3; point_index++)
		{
			real x0 = subchart->m_packed_bounds.x0;
			points[point_index].x += x0;

			real y0 = subchart->m_packed_bounds.y0;
			points[point_index].y += y0;
		}

		subchart = subchart->m_parent;
	}
	while (subchart);
}

void c_texture_chart::get_subchart_relative_triangle_vertices(long triangle_index, real_point2d *points)
{
	c_texture_chart_triangle const *triangle = &m_triangles[triangle_index];
	c_texture_chart_subchart const *subchart;

	match_assert(THIS_FILE, 530, triangle->m_subchart_index!=NONE);
	match_assert(THIS_FILE, 531, points);

	subchart = get_subchart(triangle->m_subchart_index);

	for (long point_index = 0; point_index < 3; point_index++)
	{
		points[point_index].x = get_vertex(triangle->m_vertex_indices[point_index])->point.x - subchart->m_real_bounds.x0;
		points[point_index].y = get_vertex(triangle->m_vertex_indices[point_index])->point.y - subchart->m_real_bounds.y0;
	}
}

/* Grows the fragments of a pixel by the triangles around them, as far as they reach into its bounds. */
void c_texture_chart::find_neighbor_fragments(s_get_pixel_color_data *data)
{
	c_lightmap_intermediate_geometry *intermediate_geometry = m_parameterized_geometry->m_intermediate_geometry;
	c_lightmap_vector<s_find_neighbor_fragments_helper> helpers;
	long fragment_count = data->fragments.size();
	long helper_index;
	long index;

	helpers.reserve(10);

	for (index = 0; index < fragment_count; index++)
	{
		s_find_neighbor_fragments_helper helper;

		helper.fragment_index = NONE;
		helper.parameterized_triangle_index = data->fragments[index].m_parameterized_triangle_index;
		helpers.push_back(helper);
	}

	for (index = 0; index < fragment_count; index++)
	{
		long intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(data->fragments[index].m_parameterized_triangle_index)->m_intermediate_triangle_index;
		long helper_count = helpers.size();
		long neighbor_indices[3];
		long neighbor_index;

		intermediate_geometry->get_triangle_neighbors(intermediate_triangle_index, neighbor_indices);

		for (neighbor_index = 0; neighbor_index < 3; neighbor_index++)
		{
			if (neighbor_indices[neighbor_index] != NONE)
			{
				long parameterized_triangle_index = m_parameterized_geometry->m_intermediate_triangle_triangle_indices[neighbor_indices[neighbor_index]];

				for (helper_index = 0; helper_index < helper_count; helper_index++)
				{
					if (helpers[helper_index].parameterized_triangle_index == parameterized_triangle_index)
					{
						break;
					}
				}

				if (helper_index == helper_count && m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index)->m_valid)
				{
					s_find_neighbor_fragments_helper helper;

					helper.fragment_index = index;
					helper.parameterized_triangle_index = parameterized_triangle_index;
					helpers.push_back(helper);
				}
			}
		}
	}

	for (long pending_helper_index = fragment_count; pending_helper_index < helpers.size(); pending_helper_index++)
	{
		long helper_count = helpers.size();
		c_texture_chart_triangle_fragment const *fragment = &data->fragments[helpers[pending_helper_index].fragment_index];
		long triangle_index = fragment->m_parameterized_triangle_index;
		long intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(triangle_index)->m_intermediate_triangle_index;
		c_lightmap_intermediate_triangle const *intermediate_triangle = &intermediate_geometry->m_triangles[intermediate_triangle_index];
		long adjascent_triangle_index = helpers[pending_helper_index].parameterized_triangle_index;
		long adjascent_intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(adjascent_triangle_index)->m_intermediate_triangle_index;
		c_lightmap_intermediate_triangle const *adjascent_intermediate_triangle = &intermediate_geometry->m_triangles[adjascent_intermediate_triangle_index];

		if (intermediate_geometry->m_mesh_triangles[adjascent_intermediate_triangle_index].test_flag(c_lightmap_mesh_triangle::_valid_bit))
		{
			c_texture_chart_triangle_fragment new_fragment;
			real_point2d points[3];
			long shared_side_index;
			long adjascent_shared_side_index;
			long pass_index;

			for (pass_index = 0; pass_index < 2; pass_index++)
			{
				long this_triangle_index = pass_index ? adjascent_intermediate_triangle_index : intermediate_triangle_index;
				long other_triangle_index = pass_index ? intermediate_triangle_index : adjascent_intermediate_triangle_index;
				c_lightmap_intermediate_triangle const *this_triangle = pass_index ? adjascent_intermediate_triangle : intermediate_triangle;
				long *result = pass_index ? &adjascent_shared_side_index : &shared_side_index;
				long side_index;

				for (side_index = 0; side_index < k_edges_per_triangle_count; side_index++)
				{
					long edge_designator = this_triangle->m_edge_designators[side_index];

					match_assert(THIS_FILE, 731, edge_designator!=NONE);

					long edge_index = TRIANGLE_EDGE_DESIGNATOR_INDEX(edge_designator);

					if (intermediate_geometry->other_triangle_index_from_edge(edge_index, this_triangle_index, TRIANGLE_EDGE_DESIGNATOR_SIDE(edge_designator)) == other_triangle_index)
					{
						*result = side_index;
						break;
					}
				}

				match_assert(THIS_FILE, 745, side_index!=k_edges_per_triangle_count);
			}

			place_adjascent_triangle(m_parameterized_geometry, triangle_index, fragment->m_points, shared_side_index, adjascent_triangle_index, points, adjascent_shared_side_index);
			new_fragment.build(adjascent_triangle_index, &points[0], &points[1], &points[2]);

			if (new_fragment.clip_by_rectangle(&data->bounds))
			{
				long new_fragment_index = data->fragments.size();
				long new_intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(new_fragment.m_parameterized_triangle_index)->m_intermediate_triangle_index;
				long neighbor_indices[3];
				long neighbor_index;

				data->fragments.push_back(new_fragment);
				intermediate_geometry->get_triangle_neighbors(new_intermediate_triangle_index, neighbor_indices);

				for (neighbor_index = 0; neighbor_index < 3; neighbor_index++)
				{
					if (neighbor_indices[neighbor_index] != NONE)
					{
						long parameterized_triangle_index = m_parameterized_geometry->m_intermediate_triangle_triangle_indices[neighbor_indices[neighbor_index]];

						for (helper_index = 0; helper_index < helper_count; helper_index++)
						{
							if (helpers[helper_index].parameterized_triangle_index == parameterized_triangle_index)
							{
								break;
							}
						}

						if (helper_index == helper_count)
						{
							s_find_neighbor_fragments_helper helper;

							helper.fragment_index = new_fragment_index;
							helper.parameterized_triangle_index = parameterized_triangle_index;
							helpers.push_back(helper);
						}
					}
				}
			}
		}
	}
}

bool packable_box::move(long direction, std::list<packable_box *> *placed_boxes, long_point2d *bounds)
{
	c_lightmap_vector<packable_box *> blocking_boxes;
	long_rectangle2d start;
	long_rectangle2d swept;
	std::list<packable_box *>::iterator iterator;
	long distance;
	long_point2d translation;

	placed_rectangle(&start);
	swept = start;
	switch (direction)
	{
	case _packing_direction_positive_y:
		distance = bounds->y - start.y1;
		swept.y1 = bounds->y;
		break;
	case _packing_direction_negative_y:
		distance = -start.y0;
		swept.y0 = 0;
		break;
	case _packing_direction_positive_x:
		distance = bounds->x - start.x1;
		swept.x1 = bounds->x;
		break;
	case _packing_direction_negative_x:
		distance = -start.x0;
		swept.x0 = 0;
		break;
	default:
		match_unreachable(THIS_FILE, 922);
	}

	for (iterator = placed_boxes->begin(); iterator != placed_boxes->end(); ++iterator)
	{
		long_rectangle2d obstacle;

		(*iterator)->placed_rectangle(&obstacle);

		if (MAX(obstacle.x0, swept.x0) < MIN(obstacle.x1, swept.x1) && MAX(obstacle.y0, swept.y0) < MIN(obstacle.y1, swept.y1))
		{
			switch (direction)
			{
			case _packing_direction_positive_y:
				distance = MIN(distance, obstacle.y0 - start.y1);
				break;
			case _packing_direction_negative_y:
				distance = MAX(distance, obstacle.y1 - start.y0);
				break;
			case _packing_direction_positive_x:
				distance = MIN(distance, obstacle.x0 - start.x1);
				break;
			case _packing_direction_negative_x:
				distance = MAX(distance, obstacle.x1 - start.x0);
				break;
			default:
				match_unreachable(THIS_FILE, 952);
			}
		}
	}

	if (distance == 0)
	{
		return false;
	}

	translation.x = 0;
	translation.y = 0;
	switch (direction)
	{
	case _packing_direction_positive_y:
	case _packing_direction_negative_y:
		translation.y = distance;
		break;
	case _packing_direction_positive_x:
	case _packing_direction_negative_x:
		translation.x = distance;
		break;
	default:
		match_unreachable(THIS_FILE, 976);
	}
	offset.x += translation.x;
	offset.y += translation.y;

	return true;
}

/* Drops the boxes one after the other into the corner of a rectangle: from the right to the left, and up as long as there is room. */
static void pack_boxes(long_point2d *bounds, std::list<packable_box *> *boxes, std::list<packable_box *> *placed_boxes)
{
	while (true)
	{
		std::list<packable_box *>::iterator best = boxes->end();
		long pass_index;

		for (pass_index = 0; pass_index < 2 && best == boxes->end(); pass_index++)
		{
			std::list<packable_box *>::iterator iterator;

			for (iterator = boxes->begin(); iterator != boxes->end(); ++iterator)
			{
				packable_box box = **iterator;
				long_rectangle2d rectangle;
				long_point2d corner;
				bool moved_x;
				bool moved_y;

				if (pass_index == 1)
				{
					long_rectangle2d old_bounds = box.bounds;

					box.rotated = !box.rotated;
					box.bounds.x1 = box.bounds.x0 + old_bounds.y1 - old_bounds.y0;
					box.bounds.y1 = box.bounds.y0 + old_bounds.x1 - old_bounds.x0;
				}

				corner.x = bounds->x;
				corner.y = 0;
				box.offset.x = corner.x - box.bounds.x0;
				box.offset.y = corner.y - box.bounds.y0;

				do
				{
					moved_x = box.move(_packing_direction_negative_x, placed_boxes, bounds);
					moved_y = box.move(_packing_direction_positive_y, placed_boxes, bounds);
				}
				while (moved_y || moved_x);

				box.placed_rectangle(&rectangle);
				if (rectangle.x0 >= 0 && rectangle.x1 <= bounds->x && rectangle.y0 >= 0 && rectangle.y1 <= bounds->y)
				{
					**iterator = box;
					best = iterator;
					break;
				}
			}
		}

		if (best == boxes->end())
		{
			break;
		}

		placed_boxes->push_back(*best);
		boxes->erase(best);
	}
}

/* Unfolds the triangle on the other side of an edge onto the plane of the first one. */
static void place_adjascent_triangle(c_parameterized_geometry const *geometry, long triangle_index, real_point2d const *points, long side_index, long adjascent_triangle_index, real_point2d *adjascent_points, long adjascent_side_index)
{
	c_parameterized_triangle const *triangle = geometry->m_triangles.get_element(triangle_index);
	c_parameterized_triangle const *adjascent_triangle = geometry->m_triangles.get_element(adjascent_triangle_index);
	c_parameterized_edge const *edge = geometry->m_edges.get_element(triangle->m_edge_indices[side_index]);
	c_parameterized_edge const *adjascent_edge = geometry->m_edges.get_element(adjascent_triangle->m_edge_indices[adjascent_side_index]);
	real scale = adjascent_edge->m_length == 0.0f ? 0.0f : edge->m_length / adjascent_edge->m_length;
	bool flipped;
	long opposite_vertex_index = (adjascent_side_index + 2) % 3;
	real_point2d opposite_point = geometry->m_vertices.get_element(adjascent_triangle->m_vertex_indices[opposite_vertex_index])->m_point;
	real_matrix4x3 matrix;
	real_matrix4x3 adjascent_matrix;
	real_vector2d edge0;
	real_vector2d edge1;
	real_point3d point;
	long pass_index;
	real area;

	vector_from_points2d(&points[0], &points[1], &edge0);
	vector_from_points2d(&points[0], &points[2], &edge1);
	area = cross_product2d(&edge1, &edge0);
	set_real_point3d(&point, opposite_point.x, opposite_point.y, 0.0f);
	flipped = false;

	if (area < _real_epsilon)
	{
		flipped = true;
	}

	for (pass_index = 0; pass_index < 2; pass_index++)
	{
		c_parameterized_triangle const *current_triangle = pass_index ? triangle : adjascent_triangle;
		real_matrix4x3 *current_matrix = pass_index ? &matrix : &adjascent_matrix;
		long index0 = pass_index ? side_index : (adjascent_side_index + 1) % 3;
		long index1 = pass_index ? (side_index + 1) % 3 : adjascent_side_index;
		real_point2d p0 = pass_index ? points[index0] : geometry->m_vertices.get_element(current_triangle->m_vertex_indices[index0])->m_point;
		real_point2d p1 = pass_index ? points[index1] : geometry->m_vertices.get_element(current_triangle->m_vertex_indices[index1])->m_point;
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

void c_texture_chart::prepare_for_rasterization()
{
	long triangle_count = m_triangles.size();
	long triangle_index;

	for (triangle_index = 0; triangle_index < triangle_count; triangle_index++)
	{
		c_texture_chart_triangle *triangle = &m_triangles[triangle_index];
		real_point2d subchart_relative_vertices[3];

		get_subchart_relative_triangle_vertices(triangle_index, subchart_relative_vertices);
		csmemcpy(triangle->m_subchart_relative_vertices, subchart_relative_vertices, sizeof(subchart_relative_vertices));

		triangle->m_ymin = MIN(subchart_relative_vertices[0].y, MIN(subchart_relative_vertices[1].y, subchart_relative_vertices[2].y));
		triangle->m_ymax = MAX(subchart_relative_vertices[0].y, MAX(subchart_relative_vertices[1].y, subchart_relative_vertices[2].y));

		match_assert(THIS_FILE, 1328, triangle->m_ymin<=subchart_relative_vertices[0].y);
		match_assert(THIS_FILE, 1329, triangle->m_ymin<=subchart_relative_vertices[1].y);
		match_assert(THIS_FILE, 1330, triangle->m_ymin<=subchart_relative_vertices[2].y);
		match_assert(THIS_FILE, 1331, triangle->m_ymax>=subchart_relative_vertices[0].y);
		match_assert(THIS_FILE, 1332, triangle->m_ymax>=subchart_relative_vertices[1].y);
		match_assert(THIS_FILE, 1333, triangle->m_ymax>=subchart_relative_vertices[2].y);
	}
}

static bool compare_triangle_indices(void const *p1, void const *p2, void const *compare_data)
{
	c_texture_chart *chart = (c_texture_chart *)compare_data;
	long triangle_index1 = *(long const *)p1;
	c_texture_chart_triangle const *triangle1 = &chart->m_triangles[triangle_index1];
	long triangle_index2 = *(long const *)p2;
	c_texture_chart_triangle const *triangle2 = &chart->m_triangles[triangle_index2];

	return triangle1->m_ymin > triangle2->m_ymin;
}

inline real half(real x)
{
	return x * 0.5f;
}

/* The light of a part of a pixel. If its center lies on no triangle, other points in it and around it are tried. */
bool c_texture_chart::get_sample_radiance(s_get_pixel_color_data *data, bool *hit_unlit, bool unlit, real_rectangle2d const *sample_bounds, real_rgb_radiance *radiance, real_matrix4x3 const *transform, bool *solid)
{
	long fragment_count = data->fragments.size();
	real width = sample_bounds->x1 - sample_bounds->x0;
	real height = sample_bounds->y1 - sample_bounds->y0;
	bool found = false;
	real_point2d const sample_offsets[k_sample_offset_count] =
	{
		{0.5f, 0.5f},
		{0.75f, 0.75f},
		{1.0f, 0.75f},
		{0.75f, 1.0f},
		{1.0f, 1.0f},
		{0.5f, 0.5f},
		{0.75f, 0.5f},
		{1.0f, 0.5f},
		{1.25f, 0.5f},
		{0.5f, 0.75f},
		{1.25f, 0.75f},
		{0.5f, 1.0f},
		{1.25f, 1.0f},
		{0.5f, 1.25f},
		{0.75f, 1.25f},
		{1.0f, 1.25f},
		{1.25f, 1.25f}
	};

	radiance->red = radiance->green = radiance->blue = 0.0f;

	for (long offset_index = 0; offset_index < k_sample_offset_count; offset_index++)
	{
		real_point2d point;
		long fragment_index;

		point.x = width * sample_offsets[offset_index].x + sample_bounds->x0;
		point.y = height * sample_offsets[offset_index].y + sample_bounds->y0;

		for (fragment_index = 0; fragment_index < fragment_count; fragment_index++)
		{
			c_texture_chart_triangle_fragment const *fragment = &data->fragments[fragment_index];
			real u;
			real v;

			if (point_in_triangle2d(&point, &fragment->m_points[0], &fragment->m_points[1], &fragment->m_points[2], &u, &v) ||
				point_in_triangle2d(&point, &fragment->m_points[0], &fragment->m_points[2], &fragment->m_points[1], &v, &u))
			{
				long parameterized_triangle_index = fragment->m_parameterized_triangle_index;
				long intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index)->m_intermediate_triangle_index;
				real_point3d position;
				real_vector3d normal;
				real_vector3d geometric_normal;
				bool triangle_unlit;

				m_parameterized_geometry->get_worldspace_data(parameterized_triangle_index, u, v, &position, &normal, &geometric_normal, transform, &triangle_unlit);
				found = true;

				if (triangle_unlit || unlit)
				{
					*hit_unlit = true;
				}

				if (!*hit_unlit)
				{
					if (lightmap_point_is_outside_geometry(&position, &normal, &geometric_normal))
					{
						real_vector3d incident_direction;
						c_lightmap_mesh_triangle const *triangle;
						long vertex_indices[k_vertices_per_triangle_count];
						real vertex_weights[k_vertices_per_triangle_count];
						real_xyz_radiance xyz_radiance;

						compute_light_value(intermediate_triangle_index, &position, &normal, &geometric_normal, radiance, false, &incident_direction);
						triangle = &m_parameterized_geometry->m_intermediate_geometry->m_mesh_triangles[m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index)->m_intermediate_triangle_index];
						vertex_indices[0] = triangle->m_vertex_indices[0];
						vertex_indices[1] = triangle->m_vertex_indices[1];
						vertex_indices[2] = triangle->m_vertex_indices[2];
						vertex_weights[0] = half((1.0f - u + v) + 1.0f);
						vertex_weights[1] = half(u + 1.0f);
						vertex_weights[2] = half(v + 1.0f);

						/* the proxy that is being lit gets to know the light, too */
						rgb_radiance_to_xyz(radiance, &xyz_radiance);
						if (global_lightmap_control.current_proxy)
						{
							global_lightmap_control.current_proxy->add_light_sample(&incident_direction, xyz_radiance.y, vertex_indices, vertex_weights);
						}
						*solid = false;
						break;
					}
					else
					{
						*solid = true;
					}
				}
			}
		}

		if (fragment_index != fragment_count)
		{
			break;
		}
	}

	return found;
}

/* The mean light of a grid of samples in the pixel. */
void c_texture_chart::get_pixel_radiance(real_point2d const *point, std::list<long *> *active_triangles, real_rgb_radiance *radiance, real_matrix4x3 const *transform, bool unlit)
{
	s_get_pixel_color_data data;
	std::list<long *>::iterator iterator;

	iterator = active_triangles->begin();
	set_real_rectangle2d(&data.bounds, point->x - 1.0f, point->x + 1.0f, point->y - 1.0f, point->y + 1.0f);

	while (iterator != active_triangles->end())
	{
		long const *triangle_index = *iterator;
		c_texture_chart_triangle const *triangle = &m_triangles[*triangle_index];

		if (triangle->m_parameterized_triangle_index >= 0 &&
			triangle->m_parameterized_triangle_index < m_parameterized_geometry->m_triangles.size() &&
			m_parameterized_geometry->m_triangles.get_element(triangle->m_parameterized_triangle_index)->m_valid)
		{
			c_texture_chart_triangle_fragment new_fragment;
			c_texture_chart_triangle_fragment *fragment;

			data.fragments.push_back(new_fragment);
			fragment = &data.fragments[data.fragments.size() - 1];
			fragment->build(triangle->m_parameterized_triangle_index, &triangle->m_subchart_relative_vertices[0], &triangle->m_subchart_relative_vertices[1], &triangle->m_subchart_relative_vertices[2]);
			if (!fragment->clip_by_rectangle(&data.bounds))
			{
				data.fragments.pop_back();
			}
		}
		++iterator;
	}

	if (data.fragments.empty())
	{
		radiance->red = radiance->green = radiance->blue = NO_RADIANCE;
	}
	else
	{
		bool sample_pixel = false;

		/* every slave lights its share of the pixels */
		if (global_lightmap_control.slave_index == NONE)
		{
			sample_pixel = true;
		}
		else if ((sampled_pixel_count + global_lightmap_control.slave_index) % global_lightmap_control.slave_count == 0)
		{
			sample_pixel = true;
		}
		else
		{
			radiance->red = radiance->green = radiance->blue = 0.0f;
		}
		sampled_pixel_count++;

		if (sample_pixel)
		{
			long samples_per_side = global_lightmap_control.pixel_sample_count;
			real half_sample_size = 1.0f / ((real)samples_per_side + (real)samples_per_side);
			long sample_count = 0;
			long solid_sample_count = 0;
			bool hit_unlit = false;
			real_rgb_radiance summed_radiance;
			long fragment_count;
			bool single_fragment;

			summed_radiance.red = summed_radiance.green = summed_radiance.blue = 0.0f;

			find_neighbor_fragments(&data);
			fragment_count = data.fragments.size();
			single_fragment = fragment_count == 1;

			for (long y = 0; y < samples_per_side; y++)
			{
				real sample_y = y / (real)samples_per_side + half_sample_size;

				for (long x = 0; x < samples_per_side; x++)
				{
					real sample_x = x / (real)samples_per_side + half_sample_size;
					real_rectangle2d sample_bounds;
					real_rgb_radiance sample_radiance;
					bool solid = false;
					bool found;

					set_real_rectangle2d(&sample_bounds, point->x - 0.5f + sample_x - half_sample_size, point->x - 0.5f + sample_x + half_sample_size, point->y - 0.5f + sample_y - half_sample_size, point->y - 0.5f + sample_y + half_sample_size);
					found = get_sample_radiance(&data, &hit_unlit, unlit, &sample_bounds, &sample_radiance, transform, &solid);
					if (hit_unlit)
					{
						sample_count = 1;
					}
					else if (found)
					{
						if (solid)
						{
							solid_sample_count++;
						}
						else
						{
							sample_count++;
							summed_radiance.red += sample_radiance.red;
							summed_radiance.green += sample_radiance.green;
							summed_radiance.blue += sample_radiance.blue;
						}
					}
				}
			}

			/* the triangles are smaller than the distance of the points: use their centers */
			if (sample_count == 0 && !hit_unlit)
			{
				for (long fragment_index = 0; fragment_index < fragment_count; fragment_index++)
				{
					c_texture_chart_triangle_fragment const *fragment = &data.fragments[fragment_index];
					real_point2d center;
					real_rgb_radiance sample_radiance;
					real u;
					real v;

					fragment->get_center(&center);
					if (point_in_triangle2d(&center, &fragment->m_points[0], &fragment->m_points[1], &fragment->m_points[2], &u, &v) ||
						point_in_triangle2d(&center, &fragment->m_points[0], &fragment->m_points[2], &fragment->m_points[1], &v, &u))
					{
						long parameterized_triangle_index = fragment->m_parameterized_triangle_index;
						long intermediate_triangle_index = m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index)->m_intermediate_triangle_index;
						real_point3d position;
						real_vector3d normal;
						real_vector3d geometric_normal;
						bool triangle_unlit;

						m_parameterized_geometry->get_worldspace_data(parameterized_triangle_index, u, v, &position, &normal, &geometric_normal, transform, &triangle_unlit);
						if (triangle_unlit || unlit)
						{
							hit_unlit = true;
						}

						if (!hit_unlit)
						{
							if (lightmap_point_is_outside_geometry(&position, &normal, &geometric_normal))
							{
								real_vector3d incident_direction;
								c_lightmap_mesh_triangle const *triangle;
								long vertex_indices[k_vertices_per_triangle_count];
								real vertex_weights[k_vertices_per_triangle_count];
								real_xyz_radiance xyz_radiance;

								compute_light_value(intermediate_triangle_index, &position, &normal, &geometric_normal, &sample_radiance, single_fragment, &incident_direction);
								triangle = &m_parameterized_geometry->m_intermediate_geometry->m_mesh_triangles[m_parameterized_geometry->m_triangles.get_element(parameterized_triangle_index)->m_intermediate_triangle_index];
								vertex_indices[0] = triangle->m_vertex_indices[0];
								vertex_indices[1] = triangle->m_vertex_indices[1];
								vertex_indices[2] = triangle->m_vertex_indices[2];
								vertex_weights[0] = half((1.0f - u + v) + 1.0f);
								vertex_weights[1] = half(u + 1.0f);
								vertex_weights[2] = half(v + 1.0f);

								/* the proxy that is being lit gets to know the light, too */
								rgb_radiance_to_xyz(&sample_radiance, &xyz_radiance);
								if (global_lightmap_control.current_proxy)
								{
									global_lightmap_control.current_proxy->add_light_sample(&incident_direction, xyz_radiance.y, vertex_indices, vertex_weights);
								}
								match_assert(THIS_FILE, 2492, sample_radiance.red>=0.f && sample_radiance.green>=0.f && sample_radiance.blue>=0.f);
								sample_count++;
								summed_radiance.red += sample_radiance.red;
								summed_radiance.green += sample_radiance.green;
								summed_radiance.blue += sample_radiance.blue;
							}
							else
							{
								solid_sample_count++;
								sample_radiance.red = sample_radiance.blue = sample_radiance.green = 0.0f;
							}
						}
					}
				}
			}

			if (sample_count == 0)
			{
				if (solid_sample_count > 0)
				{
					radiance->red = radiance->blue = 0.0f;
					radiance->green = SOLID_PIXEL_GREEN;
				}
				else
				{
					radiance->red = radiance->green = radiance->blue = 0.0f;
				}
			}
			else if (global_lightmap_control.checkerboard || hit_unlit)
			{
				static bool build_checkerboard = true;
				static real_rgb_radiance dark_radiance;
				static real_rgb_radiance light_radiance;
				bool odd = (((long)floor(point->x) + (long)floor(point->y)) & 1) != 0;

				if (build_checkerboard)
				{
					real_rgb_color color;
					real_linear_rgb_color linear_color;

					build_checkerboard = false;
					color.red = color.green = color.blue = 0.4f;
					color_degamma(&color, &linear_color);
					color_to_radiance(&linear_color, &light_radiance, global_lightmap_control.output.white_reference, global_lightmap_control.output.black_reference, global_lightmap_control.output.schlick_parameter);
					color.red = color.green = color.blue = 0.2f;
					color_degamma(&color, &linear_color);
					color_to_radiance(&linear_color, &dark_radiance, global_lightmap_control.output.white_reference, global_lightmap_control.output.black_reference, global_lightmap_control.output.schlick_parameter);
				}
				*radiance = odd ? light_radiance : dark_radiance;
			}
			else
			{
				real scale;

				match_assert(THIS_FILE, 2558, summed_radiance.red>=0.f && summed_radiance.green>=0.f && summed_radiance.blue>=0.f);
				scale = 1.0f / sample_count;
				summed_radiance.red *= scale;
				summed_radiance.green *= scale;
				summed_radiance.blue *= scale;
				*radiance = summed_radiance;
			}
		}
	}
}

inline bool radiance_is_solid(real_rgb_radiance const *radiance)
{
	return radiance->red == 0.0f && radiance->green == SOLID_PIXEL_GREEN && radiance->blue == 0.0f;
}

void c_texture_chart::rasterize_subcharts(long *progress, long total_pixel_count, real_matrix4x3 const *transform, bool unlit)
{
	long subchart_count = m_subcharts.size();

	prepare_for_rasterization();

	for (long subchart_index = 0; subchart_index < subchart_count; subchart_index++)
	{
		c_texture_chart_subchart *subchart = &m_subcharts[subchart_index];
		c_lightmap_vector<s_sorted_triangle> sorted_triangles;
		std::list<long *> active_triangles;
		long next_triangle_index = 0;
		long triangle_count = subchart->m_triangle_indices.size();
		long height = subchart->m_height;
		long width = subchart->m_width;
		long index_count;
		long pass_index;
		long x;
		long y;

		sorted_triangles.resize(triangle_count);
		index_count = subchart->m_triangle_indices.size();
		for (long triangle_index = 0; triangle_index < index_count; triangle_index++)
		{
			sorted_triangles[triangle_index].triangle_index = subchart->m_triangle_indices[triangle_index];
		}
		qsort_elements(&sorted_triangles[0], sorted_triangles.size(), sizeof(s_sorted_triangle), compare_triangle_indices, this);

		for (y = 0; y < height; y++)
		{
			real row_y = (real)y;
			real center_y;
			real maximum_y = row_y + 1.5f;
			real minimum_y;
			std::list<long *>::iterator iterator;

			while (next_triangle_index < triangle_count)
			{
				long *triangle_index = &sorted_triangles[next_triangle_index].triangle_index;

				c_texture_chart_triangle const *triangle = &m_triangles[*triangle_index];

				if (!(triangle->m_ymin < maximum_y))
				{
					break;
				}
				active_triangles.push_back(triangle_index);
				next_triangle_index++;
			}

			iterator = active_triangles.begin();
			center_y = row_y + 0.5f;
			minimum_y = center_y - 1.0f;
			while (iterator != active_triangles.end())
			{
				c_texture_chart_triangle const *triangle = &m_triangles[**iterator];

				if (triangle->m_ymax < minimum_y)
				{
					iterator = active_triangles.erase(iterator);
				}
				else
				{
					++iterator;
				}
			}

			for (x = 0; x < width; x++)
			{
				real_point2d point;

				point.x = x + 0.5f;
				point.y = center_y;
				get_pixel_radiance(&point, &active_triangles, &subchart->m_pixels[x + y * subchart->m_width], transform, unlit);
			}

			*progress += width;
			lightmap_progress_update(*progress, total_pixel_count);
		}

		/* the pixels inside of the geometry get the light of a pixel beside them, but not of one that got it the same way in this pass */
		pass_index = 2;
		do
		{
			pass_index--;

			c_lightmap_vector<long> filled_bit_vector;

			filled_bit_vector.resize(BIT_VECTOR_SIZE_IN_LONGS(width * height), 0);

			for (y = 0; y < height; y++)
			{
				for (x = 0; x < width; x++)
				{
					real_rgb_radiance *pixel = &subchart->m_pixels[x + y * subchart->m_width];

					if (radiance_is_solid(pixel))
					{
						bool filled = false;

						for (long offset_y = -1; offset_y <= 1; offset_y++)
						{
							for (long offset_x = -1; offset_x <= 1; offset_x++)
							{
								long neighbor_x = x + offset_x;
								long neighbor_y = y + offset_y;

								if ((offset_x || offset_y) &&
									neighbor_x >= 0 && neighbor_x < width &&
									neighbor_y >= 0 && neighbor_y < height &&
									!BIT_VECTOR_TEST_FLAG(&filled_bit_vector[0], neighbor_x + neighbor_y * width))
								{
									long neighbor_row = neighbor_y * subchart->m_width;
									real_rgb_radiance const *neighbor = &subchart->m_pixels[neighbor_row + neighbor_x];

									if (!radiance_is_solid(neighbor) && !(neighbor->red <= 0.0f && neighbor->green <= 0.0f && neighbor->blue <= 0.0f))
									{
										*pixel = *neighbor;
										BIT_VECTOR_SET_FLAG(&filled_bit_vector[0], x + y * width, true);
										filled = true;
									}
								}
							}
						}

						if (!filled && pass_index == 0)
						{
							pixel->red = pixel->green = pixel->blue = 0.0f;
						}
					}
				}
			}
		}
		while (pass_index);
	}
}

inline long get_radiance_bitmap_width(long valid_pixel_count)
{
	real width = sqrt((real)valid_pixel_count);

	return (long)MAX(1.0f, ceil(width));
}

/* The pixels of all subcharts lie one after the other in the bitmap, without those that no triangle covers. */
void c_texture_chart::create_radiance_bitmap(long bitmap_group_index, long expected_bitmap_index)
{
	long subchart_count = m_subcharts.size();
	long total_valid_pixel_count = 0;

	for (long valid_subchart_index = 0; valid_subchart_index < subchart_count; valid_subchart_index++)
	{
		total_valid_pixel_count += m_subcharts[valid_subchart_index].get_valid_pixel_count();
	}

	bitmap_group *group = bitmap_group_get(bitmap_group_index);
	long output_width = get_radiance_bitmap_width(total_valid_pixel_count);
	long output_height = total_valid_pixel_count / output_width + 1;
	long bitmap_index;

	match_assert(THIS_FILE, 2851, output_width*output_height>=total_valid_pixel_count);

	bitmap_index = bitmap_group_add_bitmap_without_pixels(group, (short)output_width, (short)output_height, 1, _bitmap_type_2d, _bitmap_format_rgbfp32, 0);
	if (bitmap_index == NONE)
	{
		printf("ERROR: lightmapper ran out of memory!  you sick bastard!\n");
		exit(-1);
	}
	match_assert(THIS_FILE, 2860, bitmap_index==expected_bitmap_index);
}

/* A sign, 10 bits of the mantissa and the exponent, from the highest bit to the lowest. */
inline word real_to_half(real value)
{
	long sign = *(long *)&value >> 31;
	long mantissa = *(long *)&value & 0x7FFFFF;
	long exponent = ((*(long *)&value >> 23) & 0xFF) - 127;

	exponent = PIN(exponent, -15, 16);

	return (word)((((sign << 10) | (mantissa >> 13)) << 5) | (exponent + 15));
}

void c_texture_chart::write_out_radiance_bitmap(long bitmap_group_index, long bitmap_index)
{
	long subchart_count = m_subcharts.size();
	long total_valid_pixel_count = 0;

	for (long valid_subchart_index = 0; valid_subchart_index < subchart_count; valid_subchart_index++)
	{
		total_valid_pixel_count += m_subcharts[valid_subchart_index].get_valid_pixel_count();
	}

	bitmap_group *group = bitmap_group_get(bitmap_group_index);
	long output_width = get_radiance_bitmap_width(total_valid_pixel_count);
	long output_height = total_valid_pixel_count / output_width + 1;
	bitmap_data *bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
	long dest_u = 0;
	long dest_v = 0;

	for (long subchart_index = 0; subchart_index < subchart_count; subchart_index++)
	{
		c_texture_chart_subchart const *subchart = &m_subcharts[subchart_index];
		long width = subchart->m_bounds.x1 - subchart->m_bounds.x0;
		long height = subchart->m_bounds.y1 - subchart->m_bounds.y0;

		for (long y = 0; y < height; y++)
		{
			for (long x = 0; x < width; x++)
			{
				real_rgb_radiance const *pixel = &subchart->m_pixels[x + y * width];

				if (pixel->red >= 0.0f)
				{
					*(real_rgb_radiance *)bitmap_2d_address(bitmap, (short)dest_u, (short)dest_v, 0) = *pixel;
					dest_u++;
					if (dest_u == output_width)
					{
						dest_u = 0;
						dest_v++;
					}
				}
			}
		}
	}
	match_assert(THIS_FILE, 2934, dest_v*output_width + dest_u==total_valid_pixel_count);

	/* original bug: the rest of the bitmap is filled with half reals, but its pixels are reals */
	for (; dest_v < output_height; dest_v++)
	{
		for (; dest_u < output_width; dest_u++)
		{
			word *destination = (word *)bitmap_2d_address(bitmap, (short)dest_u, (short)dest_v, 0);

			destination[0] = real_to_half(NO_RADIANCE);
			destination[1] = real_to_half(NO_RADIANCE);
			destination[2] = real_to_half(NO_RADIANCE);
		}
		dest_u = 0;
	}
}

void c_texture_chart::read_in_radiance_bitmaps(long bitmap_group_index, long *bitmap_index)
{
	bitmap_group *group = bitmap_group_get(bitmap_group_index);
	bitmap_data const *bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, *bitmap_index, bitmap_data);

	if (!bitmap)
	{
		printf("FATAL ERROR: c_texture_chart::read_in_radiance_bitmaps bitmap %d not found!", *bitmap_index);
		exit(-1);
	}

	long subchart_count = m_subcharts.size();
	long total_valid_pixel_count = 0;

	for (long valid_subchart_index = 0; valid_subchart_index < subchart_count; valid_subchart_index++)
	{
		total_valid_pixel_count += m_subcharts[valid_subchart_index].get_valid_pixel_count();
	}

	long subchart_index = 0;
	long remaining_pixel_count = m_subcharts[subchart_index].get_valid_pixel_count();
	long subchart_pixel_count = m_subcharts[subchart_index].m_pixels.size();
	long read_pixel_count = 0;
	long pixel_index = 0;

	for (long y = 0; y < bitmap->height; y++)
	{
		for (long x = 0; x < bitmap->width; x++)
		{
			real_rgb_radiance const *source = (real_rgb_radiance const *)bitmap_2d_address(bitmap, (short)x, (short)y, 0);

			if (source->red < 0.0)
			{
				break;
			}

			real_rgb_radiance *destination = &m_subcharts[subchart_index].m_pixels[pixel_index];

			while (destination->red < 0.0f)
			{
				if (pixel_index > subchart_pixel_count)
				{
					printf("FATAL ERROR: c_texture_chart::read_in_radiance_bitmaps for bitmap %d found too many pixels!", *bitmap_index);
					exit(-1);
				}
				pixel_index++;
				destination = &m_subcharts[subchart_index].m_pixels[pixel_index];
			}

			*destination = *source;
			pixel_index++;
			read_pixel_count++;
			remaining_pixel_count--;

			if (remaining_pixel_count == 0)
			{
				subchart_index++;
				if (subchart_index == subchart_count)
				{
					break;
				}
				remaining_pixel_count = m_subcharts[subchart_index].get_valid_pixel_count();
				subchart_pixel_count = m_subcharts[subchart_index].m_pixels.size();
				pixel_index = 0;
			}
		}
	}

	if (read_pixel_count != total_valid_pixel_count)
	{
		printf("FATAL ERROR: c_texture_chart::read_in_radiance_bitmaps for bitmap %d wrong read pixel count (%d/%d)!", *bitmap_index, read_pixel_count, total_valid_pixel_count);
		exit(-1);
	}
	(*bitmap_index)++;
}

void c_texture_chart_subchart::compute_bounds(c_texture_chart const *chart)
{
	long triangle_count = m_triangle_indices.size();
	long index;

	m_real_bounds = *global_null_rectangle2d;

	for (index = 0; index < triangle_count; index++)
	{
		c_texture_chart_triangle const *triangle = chart->m_triangles.get_element(m_triangle_indices[index]);
		long vertex_index;

		for (vertex_index = 0; vertex_index < 3; vertex_index++)
		{
			real_rectangle2d_enclose_point(&m_real_bounds, &chart->m_vertices[triangle->m_vertex_indices[vertex_index]].point);
		}
	}

	m_bounds.x0 = (long)(floor(m_real_bounds.x0) - 2.0f);
	m_bounds.x1 = (long)(ceil(m_real_bounds.x1) + 2.0f);
	m_bounds.y0 = (long)(floor(m_real_bounds.y0) - 2.0f);
	m_bounds.y1 = (long)(ceil(m_real_bounds.y1) + 2.0f);

	m_width = m_bounds.x1 - m_bounds.x0;
	m_height = m_bounds.y1 - m_bounds.y0;

	m_real_bounds.x0 = m_bounds.x0;
	m_real_bounds.x1 = m_bounds.x1;
	m_real_bounds.y0 = m_bounds.y0;
	m_real_bounds.y1 = m_bounds.y1;
	m_pixels.resize(m_width * m_height);
}

void c_texture_atlas::pack(long unused)
{
	c_lightmap_vector<packable_box> boxes;
	std::list<packable_box *> box_list;
	long chart_count = m_charts.size();

	for (long chart_index = 0; chart_index < chart_count; chart_index++)
	{
		c_texture_chart *chart = m_charts[chart_index];
		long subchart_count = chart->m_subcharts.size();

		for (long subchart_index = 0; subchart_index < subchart_count; subchart_index++)
		{
			c_texture_chart_subchart *subchart = chart->get_subchart(subchart_index);
			long width = subchart->m_width;
			long height = subchart->m_height;
			bool rotated = false;
			real area = real_rectangle2d_area(&subchart->m_real_bounds);
			packable_box box;

			/* the wide ones lie */
			if (height > width)
			{
				width = subchart->m_height;
				height = subchart->m_width;
				rotated = true;
			}

			long_rectangle2d bounds;

			bounds.x0 = 0;
			bounds.y0 = 0;
			bounds.x1 = width;
			bounds.y1 = height;

			box.bounds = bounds;
			box.chart_index = chart_index;
			box.subchart_index = subchart_index;
			box.rotated = rotated;
			boxes.push_back(box);
		}
	}

	std::sort(boxes.begin(), boxes.end(), packable_box::sort_by_area);

	long box_count = boxes.size();
	for (long box_index = 0; box_index < box_count; box_index++)
	{
		box_list.push_back(&boxes[box_index]);
	}

	/* small subcharts go into the empty places of large ones */
	for (std::list<packable_box *>::iterator iterator = box_list.begin(); iterator != box_list.end(); ++iterator)
	{
		c_texture_chart_subchart *subchart = m_charts[(*iterator)->chart_index]->get_subchart((*iterator)->subchart_index);
		long subbox_count = subchart->m_empty_subboxes.size();

		for (long subbox_index = 0; subbox_index < subbox_count; subbox_index++)
		{
			long_rectangle2d const *subbox = &subchart->m_empty_subboxes[subbox_index];
			std::list<packable_box *> remaining_boxes;
			std::list<packable_box *> placed_boxes;
			long_point2d subbox_size;

			subbox_size.x = subbox->x1 - subbox->x0;
			subbox_size.y = subbox->y1 - subbox->y0;

			for (std::list<packable_box *>::iterator box_iterator = box_list.begin(); box_iterator != box_list.end(); ++box_iterator)
			{
				if (*box_iterator != *iterator)
				{
					remaining_boxes.push_back(*box_iterator);
				}
			}

			pack_boxes(&subbox_size, &remaining_boxes, &placed_boxes);

			if (placed_boxes.size() != 0)
			{
				for (std::list<packable_box *>::iterator box_iterator = placed_boxes.begin(); box_iterator != placed_boxes.end(); ++box_iterator)
				{
					packable_box *box = *box_iterator;
					c_texture_chart_subchart *placed_subchart = m_charts[box->chart_index]->get_subchart(box->subchart_index);
					long_rectangle2d rectangle;

					box->placed_rectangle(&rectangle);
					rectangle.x0 += subbox->x0;
					rectangle.x1 += subbox->x0;
					rectangle.y0 += subbox->y0;
					rectangle.y1 += subbox->y0;

					placed_subchart->m_packed_bounds.x0 = rectangle.x0;
					placed_subchart->m_packed_bounds.x1 = rectangle.x1;
					placed_subchart->m_packed_bounds.y0 = rectangle.y0;
					placed_subchart->m_packed_bounds.y1 = rectangle.y1;
					placed_subchart->m_rotated = box->rotated;
					placed_subchart->m_parent = subchart;
					box_list.remove(box);
				}
			}
		}
	}

	{
		long_point2d size;

		size.x = 8;
		size.y = 8;

		while (true)
		{
			std::list<packable_box *> remaining_boxes;
			std::list<packable_box *> placed_boxes;

			for (std::list<packable_box *>::iterator iterator = box_list.begin(); iterator != box_list.end(); ++iterator)
			{
				remaining_boxes.push_back(*iterator);
			}

			pack_boxes(&size, &remaining_boxes, &placed_boxes);

			if (remaining_boxes.size() == 0)
			{
				m_width = size.x;
				m_height = size.y;
				break;
			}

			if (size.x > size.y)
			{
				size.y *= 2;
			}
			else if (size.x < size.y)
			{
				size.x *= 2;
			}
			else
			{
				size.y *= 2;
			}
		}
	}

	if (m_width > MAXIMUM_ATLAS_SIZE || m_height > MAXIMUM_ATLAS_SIZE)
	{
		if (m_object_index != NONE)
		{
			error(_error_silent, "### ERROR in atlas texture packing!\r\n--- scenario object index %d tried to build a %dx%d texture - this is too big!\r\n--- lower luminels per world unit", m_object_index, (long)m_width, (long)m_height);
		}
		else
		{
			error(_error_silent, "### ERROR in atlas texture packing!\r\n--- cluster index %d tried to build a %dx%d texture - this is too big!\r\n--- lower luminels per world unit", m_section_index, (long)m_width, (long)m_height);
		}
	}

	for (std::list<packable_box *>::iterator iterator = box_list.begin(); iterator != box_list.end(); ++iterator)
	{
		packable_box const *box = *iterator;
		long_rectangle2d rectangle;

		box->placed_rectangle(&rectangle);
		m_charts[box->chart_index]->get_subchart(box->subchart_index)->m_packed_bounds.x0 = rectangle.x0;
		m_charts[box->chart_index]->get_subchart(box->subchart_index)->m_packed_bounds.x1 = rectangle.x1;
		m_charts[box->chart_index]->get_subchart(box->subchart_index)->m_packed_bounds.y0 = rectangle.y0;
		m_charts[box->chart_index]->get_subchart(box->subchart_index)->m_packed_bounds.y1 = rectangle.y1;
		m_charts[box->chart_index]->get_subchart(box->subchart_index)->m_rotated = box->rotated;

		c_texture_chart_subchart const *subchart = m_charts[box->chart_index]->get_subchart(box->subchart_index);
	}
}

/* Cuts the subchart down to the rows and columns that hold light. */
void c_texture_chart_subchart::adjust(long y0, long y1, long x0, long x1)
{
	long old_width = m_bounds.x1 - m_bounds.x0;
	long old_height = m_bounds.y1 - m_bounds.y0;
	long new_width = x1 - x0 + 1;
	long new_height = y1 - y0 + 1;

	if (old_width != new_width || old_height != new_height)
	{
		std::vector<real_rgb_radiance, c_lightmap_allocator<real_rgb_radiance > > old_pixels = m_pixels;
		long x;
		long y;

		m_pixels.resize(new_height * new_width);

		for (y = 0; y < new_height; y++)
		{
			for (x = 0; x < new_width; x++)
			{
				m_pixels[x + y * new_width] = old_pixels[x + x0 + (y + y0) * old_width];
			}
		}

		m_bounds.x0 += x0;
		m_bounds.y0 += y0;
		m_bounds.x1 += (x1 - old_width + 1);
		m_bounds.y1 += (y1 - old_height + 1);

		m_real_bounds.x0 = m_bounds.x0;
		m_real_bounds.y0 = m_bounds.y0;
		m_real_bounds.x1 = m_bounds.x1;
		m_real_bounds.y1 = m_bounds.y1;
	}

	/* the original leaves the old height */
	m_width = m_bounds.x1 - m_bounds.x0;
}

/* Makes one pixel of four as long as they have about the same color, then puts a border of one pixel around the subchart. */
void c_texture_chart_subchart::reduce(real maximum_difference)
{
	long new_width;
	long new_height;

	while (true)
	{
		new_width = (m_width >> 1) + (m_width & 1);
		new_height = (m_height >> 1) + (m_height & 1);
		if (!(new_width + 2 < m_width && new_height + 2 < m_height))
		{
			break;
		}

		c_lightmap_vector<real_rgb_radiance> new_pixels;
		bool similar = true;

		new_pixels.resize(new_width * new_height);

		for (long y = 0; similar && y < new_height; y++)
		{
			for (long x = 0; similar && x < new_width; x++)
			{
				real_rgb_radiance *new_pixel = &new_pixels[x + y * new_width];
				real_rgb_radiance old_pixels[k_pixels_per_smaller_pixel * k_pixels_per_smaller_pixel];
				long old_pixel_count = 0;

				new_pixel->red = new_pixel->green = new_pixel->blue = 0.0f;
				for (long offset_y = 0; offset_y < k_pixels_per_smaller_pixel; offset_y++)
				{
					for (long offset_x = 0; offset_x < k_pixels_per_smaller_pixel; offset_x++)
					{
						long old_x = 2 * x + offset_x;
						long old_y = 2 * y + offset_y;

						if (old_x < m_width && old_y < m_height)
						{
							real_rgb_radiance const *old_pixel = get_pixel(old_x, old_y);

							if (old_pixel->red >= 0.0f)
							{
								old_pixels[old_pixel_count++] = *old_pixel;
								new_pixel->red += old_pixel->red;
								new_pixel->green += old_pixel->green;
								new_pixel->blue += old_pixel->blue;
							}
						}
					}
				}

				if (old_pixel_count > 0)
				{
					real scale = 1.0f / old_pixel_count;
					real largest_difference = 0.0f;
					real_rgb_color new_color;

					new_pixel->red *= scale;
					new_pixel->green *= scale;
					new_pixel->blue *= scale;
					radiance_to_pixel_color(new_pixel, &new_color);

					for (long old_pixel_index = 0; old_pixel_index < old_pixel_count; old_pixel_index++)
					{
						real_rgb_color old_color;
						real difference;

						radiance_to_pixel_color(&old_pixels[old_pixel_index], &old_color);
						difference = MAX(fabs(old_color.red - new_color.red), MAX(fabs(old_color.green - new_color.green), fabs(old_color.blue - new_color.blue)));
						largest_difference = MAX(largest_difference, difference);
					}

					if (largest_difference > maximum_difference)
					{
						similar = false;
					}
				}
				else
				{
					new_pixel->red = new_pixel->green = new_pixel->blue = NO_RADIANCE;
				}
			}
		}

		if (!similar)
		{
			break;
		}

		m_pixels.resize(0);
		m_pixels.insert(m_pixels.end(), new_pixels.begin(), new_pixels.end());
		m_reduction_count++;
		m_width = new_width;
		m_height = new_height;
	}

	if (m_reduction_count)
	{
		c_lightmap_vector<real_rgb_radiance> new_pixels;

		new_width = m_width + 2;
		new_height = m_height + 2;
		new_pixels.resize(new_width * new_height);

		for (long y = 0; y < new_height; y++)
		{
			for (long x = 0; x < new_width; x++)
			{
				real_rgb_radiance *new_pixel = &new_pixels[x + y * new_width];
				long old_x = x - 1;
				long old_y = y - 1;

				if (!get_valid_pixel(old_x, old_y, new_pixel))
				{
							long const neighbor_offsets[k_neighbor_pixel_count][2] =
						{
							{1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {-1, -1}, {1, -1}
						};
					long neighbor_index;

					for (neighbor_index = 0; neighbor_index < k_neighbor_pixel_count; neighbor_index++)
					{
						long neighbor_x = old_x + neighbor_offsets[neighbor_index][0];
						long neighbor_y = old_y + neighbor_offsets[neighbor_index][1];

						if (get_valid_pixel(neighbor_x, neighbor_y, new_pixel))
						{
							break;
						}
					}

					if (neighbor_index == k_neighbor_pixel_count)
					{
						new_pixel->red = new_pixel->green = new_pixel->blue = NO_RADIANCE;
					}
				}
			}
		}

		m_pixels.resize(0);
		m_pixels.insert(m_pixels.end(), new_pixels.begin(), new_pixels.end());
		m_width = new_width;
		m_height = new_height;
	}
}

/* Grows a box from each of nine points of the subchart, then from the middles of the sides of the boxes that it found. */
void c_texture_chart_subchart::find_empty_subboxes()
{
	long width = m_width;
	long height = m_height;
	long_point2d initial_seeds[k_empty_subbox_seed_count];

	initial_seeds[0].x = 0;
	initial_seeds[0].y = 0;
	initial_seeds[1].x = width - 1;
	initial_seeds[1].y = 0;
	initial_seeds[2].x = width - 1;
	initial_seeds[2].y = height - 1;
	initial_seeds[3].x = 0;
	initial_seeds[3].y = height - 1;
	initial_seeds[4].x = width / 2;
	initial_seeds[4].y = height / 2;
	initial_seeds[5].x = width / 2;
	initial_seeds[5].y = 0;
	initial_seeds[6].x = width - 1;
	initial_seeds[6].y = height / 2;
	initial_seeds[7].x = width / 2;
	initial_seeds[7].y = height - 1;
	initial_seeds[8].x = 0;
	initial_seeds[8].y = height / 2;

	c_lightmap_vector<long_point2d> seeds;
	unsigned long index;

	for (index = 0; index < k_empty_subbox_seed_count; index++)
	{
		seeds.push_back(initial_seeds[index]);
	}

	for (index = 0; index < seeds.size(); index++)
	{
		long_point2d const *seed = &seeds[index];

		if (pixel_is_empty(seed->x, seed->y))
		{
			long_rectangle2d box;
			long_point2d top;
			long_point2d bottom;
			long_point2d left;
			long_point2d right;
			bool grown;
			long x;
			long y;

			box.x0 = seed->x;
			box.x1 = seed->x + 1;
			box.y0 = seed->y;
			box.y1 = seed->y + 1;

			do
			{
				grown = false;

				for (y = box.y0; y < box.y1; y++)
				{
					if (!pixel_is_empty(box.x1, y))
					{
						break;
					}
				}
				if (y == box.y1)
				{
					grown = true;
					box.x1++;
				}

				for (y = box.y0; y < box.y1; y++)
				{
					if (!pixel_is_empty(box.x0 - 1, y))
					{
						break;
					}
				}
				if (y == box.y1)
				{
					grown = true;
					box.x0--;
				}

				for (x = box.x0; x < box.x1; x++)
				{
					if (!pixel_is_empty(x, box.y1))
					{
						break;
					}
				}
				if (x == box.x1)
				{
					grown = true;
					box.y1++;
				}

				for (x = box.x0; x < box.x1; x++)
				{
					if (!pixel_is_empty(x, box.y0 - 1))
					{
						break;
					}
				}
				if (x == box.x1)
				{
					grown = true;
					box.y0--;
				}
			}
			while (grown);

			m_empty_subboxes.push_back(box);

			bottom.x = (box.x0 + box.x1) / 2;
			bottom.y = box.y1;
			top.x = (box.x0 + box.x1) / 2;
			top.y = box.y0 - 1;
			right.x = box.x1;
			right.y = (box.y0 + box.y1) / 2;
			left.x = box.x0 - 1;
			left.y = (box.y0 + box.y1) / 2;
			seeds.push_back(bottom);
			seeds.push_back(top);
			seeds.push_back(right);
			seeds.push_back(left);
		}
	}
}

/* Cuts away the rows and columns without light at the sides of the subcharts. */
void c_texture_atlas::analyze_subcharts(bool reduce)
{
	long chart_count = m_charts.size();

	for (long chart_index = 0; chart_index < chart_count; chart_index++)
	{
		c_texture_chart *chart = m_charts[chart_index];
		long subchart_count = chart->m_subcharts.size();

		for (long subchart_index = 0; subchart_index < subchart_count; subchart_index++)
		{
			c_texture_chart_subchart *subchart = &chart->m_subcharts[subchart_index];
			long width = subchart->m_width;
			long height = subchart->m_height;
			long y0 = 0;
			long y1 = height - 1;
			long x0 = 0;
			long x1 = width - 1;
			long x;
			long y;

			while (true)
			{
				for (x = 0; x < width && subchart->pixel_has_no_radiance(x, y0); x++)
				{
				}
				if (x != width)
				{
					break;
				}
				y0++;
			}

			while (true)
			{
				for (x = 0; x < width && subchart->pixel_has_no_radiance(x, y1); x++)
				{
				}
				if (x != width)
				{
					break;
				}
				y1--;
			}

			while (true)
			{
				for (y = 0; y < height && subchart->pixel_has_no_radiance(x0, y); y++)
				{
				}
				if (y != height)
				{
					break;
				}
				x0++;
			}

			while (true)
			{
				for (y = 0; y < height && subchart->pixel_has_no_radiance(x1, y); y++)
				{
				}
				if (y != height)
				{
					break;
				}
				x1--;
			}

			subchart->adjust(y0, y1, x0, x1);
			if (reduce && global_lightmap_control.role != _lightmap_role_slave)
			{
				subchart->reduce(MAXIMUM_COLOR_DIFFERENCE);
			}
			subchart->find_empty_subboxes();
		}
	}
}

/* Copies the subcharts into a new bitmap. A slave writes the light itself, for the program that puts the parts together. */
long c_texture_atlas::rasterize(long bitmap_group_index)
{
	long bitmap_index = NONE;
	long chart_count = m_charts.size();
	bool write_radiance = global_lightmap_control.slave_index != NONE;

	if (bitmap_group_index != NONE)
	{
		bitmap_group *group = bitmap_group_get(bitmap_group_index);
		long width = (long)m_width;
		long height = (long)m_height;
		bitmap_data *bitmap;

		if (!write_radiance)
		{
			bitmap_index = bitmap_group_add_bitmap(group, (short)width, (short)height, 1, _bitmap_type_2d, _bitmap_format_a8r8g8b8, 0);
		}
		else
		{
			bitmap_index = bitmap_group_add_bitmap(group, (short)width, (short)height, 1, _bitmap_type_2d, _bitmap_format_rgbfp16, 0);
		}
		if (bitmap_index != NONE)
		{
			bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);

			for (long y = 0; y < height; y++)
			{
				for (long x = 0; x < width; x++)
				{
					if (!write_radiance)
					{
						bool odd = ((x + y) & 1) != 0;

						*(unsigned long *)bitmap_2d_address(bitmap, (short)x, (short)y, 0) = odd ? 0x00804040 : 0x00808040;
					}
					else
					{
						bool odd = ((x + y) & 1) != 0;
						real_argb_color *destination = (real_argb_color *)bitmap_2d_address(bitmap, (short)x, (short)y, 0);

						destination->alpha = 0.0f;
						destination->red = 0.5f;
						destination->green = odd ? 0.5f : 0.25f;
						destination->blue = 0.25f;
					}
				}
			}

			for (long chart_index = 0; chart_index < chart_count; chart_index++)
			{
				c_texture_chart *chart = m_charts[chart_index];
				long subchart_count = chart->m_subcharts.size();

				for (long subchart_index = 0; subchart_index < subchart_count; subchart_index++)
				{
					c_texture_chart_subchart *subchart = &chart->m_subcharts[subchart_index];
					c_lightmap_vector<real_rgb_radiance> no_pixels;
					c_texture_chart_subchart const *parent;
					long subchart_height = subchart->m_height;
					long subchart_width = subchart->m_width;
					long_point2d offset;
					bool rotated;

					offset.x = 0;
					offset.y = 0;
					rotated = false;
					parent = subchart;
					do
					{
						rotated ^= parent->m_rotated;
						if (parent->m_rotated)
						{
							long swap = offset.x;

							offset.x = offset.y;
							offset.y = swap;
						}
						offset.x = (long)(offset.x + parent->m_packed_bounds.x0);
						offset.y = (long)(offset.y + parent->m_packed_bounds.y0);
						parent = parent->m_parent;
					}
					while (parent);

					for (long y = 0; y < subchart_height; y++)
					{
						for (long x = 0; x < subchart_width; x++)
						{
							if (write_radiance)
							{
								real_rgb_radiance const *pixel = &subchart->m_pixels[x + y * subchart->m_width];
								bool opaque = false;
								real_argb_color *destination;

								if (pixel->red != NO_RADIANCE)
								{
									opaque = true;
								}

								if (rotated)
								{
									destination = (real_argb_color *)bitmap_2d_address(bitmap, (short)(y + offset.x), (short)(x + offset.y), 0);
								}
								else
								{
									destination = (real_argb_color *)bitmap_2d_address(bitmap, (short)(x + offset.x), (short)(y + offset.y), 0);
								}

								if (opaque)
								{
									destination->red = pixel->red;
									destination->green = pixel->green;
									destination->blue = pixel->blue;
									destination->alpha = 1.0f;
								}
							}
							else
							{
								real_rgb_radiance const *pixel = &subchart->m_pixels[x + y * subchart->m_width];
								unsigned long pixel_color = 0x008080FF;
								bool opaque;
								unsigned long *destination;

								if (pixel->red == NO_RADIANCE)
								{
									opaque = false;
								}
								else
								{
									real_rgb_color color;

									opaque = true;
									radiance_to_pixel_color(pixel, &color);
									pixel_color = real_rgb_color_to_pixel32(&color) | 0xFF000000;
								}

								if (rotated)
								{
									destination = (unsigned long *)bitmap_2d_address(bitmap, (short)(y + offset.x), (short)(x + offset.y), 0);
								}
								else
								{
									destination = (unsigned long *)bitmap_2d_address(bitmap, (short)(x + offset.x), (short)(y + offset.y), 0);
								}

								if (opaque)
								{
									*destination = pixel_color;
								}
								else if (!PIXEL32_IS_OPAQUE(*destination))
								{
									((byte *)destination)[3] = 0x80;
								}
							}
						}
					}

					/* the pixels are not needed any more */
					subchart->m_pixels.clear();
				}
			}
		}
		else
		{
			printf("ERROR: lightmapper ran out of memory!  you sick bastard!\n");
			exit(-1);
		}
	}

	return bitmap_index;
}

/* Floods over the neighbors: a triangle that would cover one of the subchart is left for another one. */
void c_texture_chart::build_subcharts()
{
	std::vector<bool, c_lightmap_allocator<bool> > visited(m_triangles.size(), false);

	while (true)
	{
		long triangle_count = m_triangles.size();
		long triangle_index;

		for (triangle_index = 0; triangle_index < triangle_count; triangle_index++)
		{
			if (!visited[triangle_index])
			{
				break;
			}
		}

		if (triangle_index == triangle_count)
		{
			break;
		}

		c_texture_chart_subchart subchart;
		std::queue<long> queue;

		queue.push(triangle_index);
		subchart.m_material_index = m_material_index;
		subchart.m_parent = NULL;
		subchart.m_rotated = false;
		subchart.m_reduction_count = 0;

		while (!queue.empty())
		{
			c_texture_chart_triangle const *triangle;
			real_point2d points[3];
			long subchart_triangle_count;
			long index;

			triangle_index = queue.front();
			triangle = &m_triangles[triangle_index];
			queue.pop();

			subchart_triangle_count = subchart.m_triangle_indices.size();
			triangle = &m_triangles[triangle_index];
			points[0] = m_vertices[triangle->m_vertex_indices[0]].point;
			points[1] = m_vertices[triangle->m_vertex_indices[1]].point;
			points[2] = m_vertices[triangle->m_vertex_indices[2]].point;

			bool fits = true;

			for (index = 0; index < subchart_triangle_count; index++)
			{
				c_texture_chart_triangle const *other_triangle = &m_triangles[subchart.m_triangle_indices[index]];
				real_point2d other_points[3];

				other_points[0] = m_vertices[other_triangle->m_vertex_indices[0]].point;
				other_points[1] = m_vertices[other_triangle->m_vertex_indices[1]].point;
				other_points[2] = m_vertices[other_triangle->m_vertex_indices[2]].point;

				if (triangles_intersect2d(points, other_points) ||
					(!triangles_share_vertex(triangle_index, subchart.m_triangle_indices[index]) && triangles_touch2d(points, other_points)))
				{
					fits = false;
					break;
				}
			}

			if (fits)
			{
				long neighbors[3];
				long neighbor_index;

				get_flattened_triangle_neighbors(triangle_index, neighbors);
				subchart.m_triangle_indices.push_back(triangle_index);
				m_triangles[triangle_index].m_subchart_index = m_subcharts.size();
				visited[triangle_index] = true;

				for (neighbor_index = 0; neighbor_index < 3; neighbor_index++)
				{
					long neighbor = neighbors[neighbor_index];

					if (neighbor != NONE && !visited[neighbor])
					{
						queue.push(neighbor);
					}
				}
			}
		}

		subchart.compute_bounds(this);
		m_subcharts.push_back(subchart);
	}
}
