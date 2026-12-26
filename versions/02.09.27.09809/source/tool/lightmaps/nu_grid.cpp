/*
NU_GRID.CPP

A grid of cells of different sizes that finds the first triangle a ray of the lightmapper hits. Grids can lie in other grids.
*/

/* ---------- headers */

/* this file finds the header beside it */
#define LIGHTMAP_MEMORY_FILE "c:\\halo2\\source\\tool\\lightmaps\\lightmap_memory.h"

#include "cseries/allocation.h"
#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "cseries/profile.h"
#include "cseries/sort.h"
#include "cseries/track_memory.h"
#include "math/real_math.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/nu_grid.h"

#include <math.h>
#include <stdio.h>

/* ---------- constants */

#define THIS_FILE ".\\lightmaps\\nu_grid.cpp"

/* a reference of a cell is a triangle of the grid's own mesh, or one of its elements */
#define NU_GRID_REFERENCE_TRIANGLE_FLAG 0x80000000
#define NU_GRID_REFERENCE_INDEX_MASK 0x7FFFFFFF

/* ---------- structures */

class c_nu_grid_allocation : public c_allocation_base
{
public:
	virtual void *ALLOCATE(unsigned int size, char const *file, long line, char const *type, char const *subtype, char const *name);
	virtual void DEALLOCATE(void *pointer, char const *file, long line);
};

/* A ray as the triangles need it. */
struct s_nu_grid_ray_test
{
	/* so that a triangle that lies in several cells computes its distance only once */
	long identifier;
	s_plucker_coordinates plucker_coordinates;
};

/* The triangles of a geometry that lie in a grid. */
class c_nu_grid_mesh
{
public:
	c_nu_grid_mesh(c_lightmap_intermediate_geometry const *geometry, long section_index, bool only_sky);

	bool test_ray(long triangle_index, s_nu_grid_ray_test const *ray_test, s_nu_grid_ray const *ray, s_nu_grid_hit *hit) const;
	void finish_hit(s_nu_grid_ray const *ray, s_nu_grid_hit *hit) const;
	void get_triangle_bounds(long triangle_index, real_rectangle3d *bounds) const;
	bool triangle_intersects_rectangle(long triangle_index, real_rectangle3d const *bounds) const;

	c_lightmap_mesh_triangle const *get_triangle(long triangle_index) const
	{
		return &m_geometry->m_mesh_triangles[triangle_index + m_first_triangle_index];
	}

	c_lightmap_intermediate_geometry const *m_geometry;
	long m_section_index;
	long m_first_triangle_index;
	long m_triangle_count;
};

/* ---------- prototypes */

static void triangle_get_barycentric_coordinates(real_point3d const *point, real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, long projection, real projected_area, real_vector3d *weights);
static real triangle_get_ray_distance(s_nu_grid_ray_test const *ray_test, s_nu_grid_ray const *ray, c_lightmap_mesh_triangle const *triangle);
static bool triangle_intersects_rectangle3d(real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, real_plane3d const *plane, real_rectangle3d const *bounds);
static bool clip_ray_to_rectangle3d(real_rectangle3d const *bounds, real_point3d const *position, real_vector3d const *direction, real *t0, real *t1);
static bool __cdecl rectangle_upper_bound_compare(void const *a, void const *b, void const *data);
static bool __cdecl nu_grid_reference_compare(void const *a, void const *b, void const *data);
static long nug_designator_build(long x, long y, long z, long grid_dim);

/* ---------- globals */

static c_nu_grid_allocation g_nu_grid_allocation;

/* the bounds of all cells that were built */
static std::vector<real_rectangle3d, c_lightmap_allocator<real_rectangle3d > > g_nu_grid_cell_bounds;

static long g_ray_identifier = 0;

/* ---------- code */

void *c_nu_grid_allocation::ALLOCATE(unsigned int size, char const *file, long line, char const *type, char const *subtype, char const *name)
{
	void *pointer = NULL;

	{
		static profile_section profile_section_mem_user_interface_allocate = { "mem_user_interface_allocate", NONE, true };

		profile_enter(profile_section_mem_user_interface_allocate);
		pointer = match_malloc(THIS_FILE, 71, size);
		profile_exit(profile_section_mem_user_interface_allocate);
	}

	return pointer;
}

void c_nu_grid_allocation::DEALLOCATE(void *pointer, char const *file, long line)
{
	static profile_section profile_section_mem_user_interface_deallocate = { "mem_user_interface_deallocate", NONE, true };

	profile_enter(profile_section_mem_user_interface_deallocate);
	debug_free(pointer, THIS_FILE, 83);
	profile_exit(profile_section_mem_user_interface_deallocate);
}

static bool __cdecl nu_grid_cell_hash_entry_compare(void const *a, void const *b, void const *data)
{
	return ((s_nu_grid_cell_hash_entry const *)a)->nug_designator - ((s_nu_grid_cell_hash_entry const *)b)->nug_designator > 0;
}

/* ---------- code: c_nu_grid_mesh */

c_nu_grid_mesh::c_nu_grid_mesh(c_lightmap_intermediate_geometry const *geometry, long section_index, bool only_sky)
{
	long triangle_count = geometry->m_mesh_triangles.size();

	m_geometry = geometry;
	m_section_index = section_index;
	if (only_sky)
	{
		m_first_triangle_index = NONE;
		m_triangle_count = 0;
		for (long triangle_index = 0; triangle_index < triangle_count; triangle_index++)
		{
			if (m_geometry->m_triangles[triangle_index].m_sky_region_index != NONE)
			{
				if (m_first_triangle_index == NONE)
				{
					m_first_triangle_index = triangle_index;
				}
				m_triangle_count++;
			}
		}
	}
	else if (section_index != NONE)
	{
		m_first_triangle_index = NONE;
		m_triangle_count = 0;
		for (long triangle_index = 0; triangle_index < triangle_count; triangle_index++)
		{
			if (m_geometry->m_triangles[triangle_index].m_section_index == section_index)
			{
				if (m_first_triangle_index == NONE)
				{
					m_first_triangle_index = triangle_index;
				}
				m_triangle_count++;
			}
		}
	}
	else
	{
		m_first_triangle_index = 0;
		m_triangle_count = triangle_count;
	}
}

static inline void shade_point2d(real_point2d const *v0, real_point2d const *v1, real_point2d const *v2, real s, real t, real_point2d *result)
{
	result->x = shade_scalar(v0->x, v1->x, v2->x, s, t);
	result->y = shade_scalar(v0->y, v1->y, v2->y, s, t);
}

/* What a hit needs beside its triangle and distance. */
void c_nu_grid_mesh::finish_hit(s_nu_grid_ray const *ray, s_nu_grid_hit *hit) const
{
	if (!ray->any_hit || hit->type == _nu_grid_hit_type_alpha_tested || hit->type == _nu_grid_hit_type_transparent)
	{
		c_lightmap_mesh_triangle const *triangle = &m_geometry->m_mesh_triangles[hit->triangle_index];
		real_vector3d weights;

		point_from_line3d(&ray->position, &ray->direction, hit->distance, &hit->position);
		triangle_get_barycentric_coordinates(&hit->position, &m_geometry->m_vertices[triangle->m_vertex_indices[0]].m_position, &m_geometry->m_vertices[triangle->m_vertex_indices[1]].m_position, &m_geometry->m_vertices[triangle->m_vertex_indices[2]].m_position, triangle->m_projection, triangle->m_projected_area, &weights);
		hit->u = weights.j;
		hit->v = weights.k;
		hit->geometric_normal = triangle->m_plane.n;
		shade_vector3d(&m_geometry->m_vertices[triangle->m_vertex_indices[0]].m_normal, &m_geometry->m_vertices[triangle->m_vertex_indices[1]].m_normal, &m_geometry->m_vertices[triangle->m_vertex_indices[2]].m_normal, weights.j, weights.k, &hit->normal);
		normalize3d(&hit->normal);
		shade_point2d(&m_geometry->m_vertices[triangle->m_vertex_indices[0]].m_texcoord, &m_geometry->m_vertices[triangle->m_vertex_indices[1]].m_texcoord, &m_geometry->m_vertices[triangle->m_vertex_indices[2]].m_texcoord, hit->u, hit->v, &hit->texcoord);
	}
}

bool c_nu_grid_mesh::test_ray(long triangle_index, s_nu_grid_ray_test const *ray_test, s_nu_grid_ray const *ray, s_nu_grid_hit *hit) const
{
	c_lightmap_mesh_triangle const *triangle = get_triangle(triangle_index);
	bool result = false;
	real product;
	bool side;
	bool other_side;

	if (!TEST_FLAG(triangle->m_flags, c_lightmap_mesh_triangle::_valid_bit))
	{
		return false;
	}

	/* the other side has a triangle of its own */
	if (triangle->m_two_sided_triangle_index != NONE && dot_product3d(&triangle->m_plane.n, &ray->direction) > 0.0f)
	{
		return false;
	}

	product = plucker_coordinates_product(&ray_test->plucker_coordinates, &triangle->m_side_plucker_coordinates[0]);
	side = TEST_FLAG(triangle->m_flags, c_lightmap_mesh_triangle::_first_side_reversed_bit) ? product >= 0.0f : product < 0.0f;
	product = plucker_coordinates_product(&ray_test->plucker_coordinates, &triangle->m_side_plucker_coordinates[1]);
	other_side = TEST_FLAG(triangle->m_flags, c_lightmap_mesh_triangle::_first_side_reversed_bit + 1) ? product >= 0.0f : product < 0.0f;
	if (side == other_side)
	{
		product = plucker_coordinates_product(&ray_test->plucker_coordinates, &triangle->m_side_plucker_coordinates[2]);
		other_side = TEST_FLAG(triangle->m_flags, c_lightmap_mesh_triangle::_first_side_reversed_bit + 2) ? product >= 0.0f : product < 0.0f;
		if (side == other_side)
		{
			real distance = triangle_get_ray_distance(ray_test, ray, triangle);

			if (ray->minimum_distance - 0.00001f <= distance && ray->maximum_distance + 0.00001f >= distance)
			{
				if (triangle->m_material_index == NONE)
				{
					hit->type = _nu_grid_hit_type_sky;
					c_lightmap_intermediate_triangle const &geometry_triangle = m_geometry->m_triangles[triangle_index + m_first_triangle_index];

					if (!ray->ignore_sky && (ray->sky_region_index == NONE || geometry_triangle.m_sky_region_index == ray->sky_region_index))
					{
						result = true;
					}
				}
				else if (ray->sky_region_index == NONE)
				{
					if (triangle->test_flag(c_lightmap_mesh_triangle::_transparent_bit))
					{
						hit->type = _nu_grid_hit_type_transparent;
						result = true;
					}
					else if (triangle->test_flag(c_lightmap_mesh_triangle::_alpha_tested_bit))
					{
						hit->type = _nu_grid_hit_type_alpha_tested;
						result = true;
					}
					else
					{
						hit->type = _nu_grid_hit_type_opaque;
						result = true;
					}
				}
				if (result)
				{
					hit->distance = distance;
					hit->triangle_index = triangle_index + m_first_triangle_index;
				}
			}
		}
	}

	return result;
}

void c_nu_grid_mesh::get_triangle_bounds(long triangle_index, real_rectangle3d *bounds) const
{
	c_lightmap_mesh_triangle const *triangle = get_triangle(triangle_index);

	*bounds = *global_null_rectangle3d;
	real_rectangle3d_enclose_point(bounds, &m_geometry->m_vertices[triangle->m_vertex_indices[0]].m_position);
	real_rectangle3d_enclose_point(bounds, &m_geometry->m_vertices[triangle->m_vertex_indices[1]].m_position);
	real_rectangle3d_enclose_point(bounds, &m_geometry->m_vertices[triangle->m_vertex_indices[2]].m_position);
}

inline bool c_nu_grid_mesh::triangle_intersects_rectangle(long triangle_index, real_rectangle3d const *bounds) const
{
	c_lightmap_mesh_triangle const *triangle = get_triangle(triangle_index);

	return triangle_intersects_rectangle3d(&m_geometry->m_vertices[triangle->m_vertex_indices[0]].m_position, &m_geometry->m_vertices[triangle->m_vertex_indices[1]].m_position, &m_geometry->m_vertices[triangle->m_vertex_indices[2]].m_position, &triangle->m_plane, bounds);
}

/* ---------- code: c_nu_grid_cell_hash */

inline void c_nu_grid_cell_hash::add(long nug_designator, long cell_index)
{
	long bucket_index = get_bucket_index(nug_designator);
	std::vector<s_nu_grid_cell_hash_entry, c_lightmap_allocator<s_nu_grid_cell_hash_entry > > *bucket = &m_buckets[bucket_index];
	s_nu_grid_cell_hash_entry entry;

	entry.nug_designator = nug_designator;
	entry.cell_index = cell_index;
	bucket->push_back(entry);
}

bool c_nu_grid_cell_hash::find(long const *nug_designator, long **cell_index)
{
	std::vector<s_nu_grid_cell_hash_entry, c_lightmap_allocator<s_nu_grid_cell_hash_entry > > *bucket = &m_buckets[get_bucket_index(*nug_designator)];
	long first_index = 0;
	bool found = false;
	long last_index = (long)bucket->size() - 1;

	while (first_index <= last_index)
	{
		long middle_index = (last_index + first_index) / 2;
		s_nu_grid_cell_hash_entry *entry = &(*bucket)[middle_index];
		long difference = *nug_designator - entry->nug_designator;

		if (difference < 0)
		{
			last_index = middle_index - 1;
		}
		else if (difference > 0)
		{
			first_index = middle_index + 1;
		}
		else
		{
			found = true;
			*cell_index = &entry->cell_index;
			break;
		}
	}

	return found;
}

__forceinline bool c_nu_grid_cell_hash::find_unsorted(long nug_designator, long **cell_index)
{
	std::vector<s_nu_grid_cell_hash_entry, c_lightmap_allocator<s_nu_grid_cell_hash_entry > > *bucket = &m_buckets[get_bucket_index(nug_designator)];
	long entry_count = bucket->size();

	for (long entry_index = 0; entry_index < entry_count; entry_index++)
	{
		s_nu_grid_cell_hash_entry *entry = &(*bucket)[entry_index];

		if (entry->nug_designator == nug_designator)
		{
			*cell_index = &entry->cell_index;

			return true;
		}
	}

	return false;
}

void c_nu_grid_cell_hash::sort()
{
	for (long bucket_index = 0; bucket_index < k_nu_grid_cell_hash_bucket_count; bucket_index++)
	{
		std::vector<s_nu_grid_cell_hash_entry, c_lightmap_allocator<s_nu_grid_cell_hash_entry > > *bucket = &m_buckets[bucket_index];

		qsort_elements(&*bucket->begin(), bucket->size(), sizeof(s_nu_grid_cell_hash_entry), nu_grid_cell_hash_entry_compare, NULL);
	}
}

/* ---------- code: c_nu_grid */

c_nu_grid::c_nu_grid(long dimension)
{
	m_dimension_bits = dimension;
	m_mesh = NULL;
	m_built = false;
	m_owner = NULL;
	m_active = false;
	m_maximum_dimension = 1 << dimension;
}

c_nu_grid::~c_nu_grid()
{
	long element_count = m_elements.size();

	for (long element_index = 0; element_index < element_count; element_index++)
	{
		if (m_elements[element_index])
		{
			match_delete(THIS_FILE, 152, m_elements[element_index]);
		}
	}
	m_elements.clear();
	if (m_mesh)
	{
		debug_free(m_mesh, THIS_FILE, 159);
	}
}

c_lightmap_proxy *c_nu_grid::get_owner()
{
	return m_owner;
}

void c_nu_grid::set_active(bool active)
{
	m_active = active;
}

bool c_nu_grid::is_active()
{
	return m_active;
}

bool c_nu_grid::get_ray_origin(real_point3d const *point, s_nu_grid_ray_origin *ray_origin, bool clamp) const
{
	ray_origin->initializer = this;
	ray_origin->nug_designator = get_nug_designator(point, clamp);

	return true;
}

bool c_nu_grid::test_ray(s_nu_grid_ray *ray, s_nu_grid_hit *hit)
{
	s_nu_grid_ray_origin ray_origin;

	get_ray_origin(&ray->position, &ray_origin, false);

	return test_ray_from_origin(&ray_origin, ray, hit);
}

/* Goes from cell to cell along the ray; the first cell with a hit in it has the nearest. */
bool c_nu_grid::test_ray_from_origin(s_nu_grid_ray_origin const *ray_origin, s_nu_grid_ray *ray, s_nu_grid_hit *hit)
{
	long nug_designator = ray_origin->nug_designator;
	real_point3d entry_point = ray->position;
	real minimum_distance = ray->minimum_distance;
	real maximum_distance = ray->maximum_distance;
	bool result = false;
	real entry_distance = 0.0f;
	real current_minimum_distance = ray->minimum_distance;
	s_nu_grid_ray_test ray_test;

	{
		real_point3d end_point;

		point_from_line3d(&ray->position, &ray->direction, maximum_distance, &end_point);
		plucker_coordinates_from_points(&ray->position, &end_point, &ray_test.plucker_coordinates);
	}
	if (++g_ray_identifier == LONG_MAX)
	{
		g_ray_identifier = 0;
	}
	ray_test.identifier = g_ray_identifier;
	match_assert(THIS_FILE, 258, ray_origin->initializer==this);

	if (nug_designator == NONE)
	{
		real t0 = 0.0f;
		real t1 = ray->maximum_distance;

		if (clip_ray_to_rectangle3d(&m_bounds, &ray->position, &ray->direction, &t0, &t1))
		{
			entry_distance = t0;
			point_from_line3d(&ray->position, &ray->direction, t0, &entry_point);
			nug_designator = get_nug_designator(&entry_point, true);
		}
	}

	if (nug_designator != NONE)
	{
		real signs[3];
		real inverse_direction[3];
		real next_distances[3];
		long indices[3];
		long dim_index;

		signs[0] = ray->direction.i < 0.0f ? -1.0f : 1.0f;
		signs[1] = ray->direction.j < 0.0f ? -1.0f : 1.0f;
		signs[2] = ray->direction.k < 0.0f ? -1.0f : 1.0f;
		inverse_direction[0] = fabs(ray->direction.i) < 0.000001f ? REAL_MAX : 1.0f / ray->direction.i;
		inverse_direction[1] = fabs(ray->direction.j) < 0.000001f ? REAL_MAX : 1.0f / ray->direction.j;
		inverse_direction[2] = fabs(ray->direction.k) < 0.000001f ? REAL_MAX : 1.0f / ray->direction.k;
		nug_designator_get_coordinates(nug_designator, &indices[0], &indices[1], &indices[2]);

		/* where the ray leaves the cell on each axis */
		for (dim_index = 0; dim_index < 3; dim_index++)
		{
			if (signs[dim_index] >= 0.0f)
			{
				if (fabs(ray->direction.n[dim_index]) < 0.000001f)
				{
					next_distances[dim_index] = REAL_MAX;
				}
				else
				{
					next_distances[dim_index] = (m_cell_planes[indices[dim_index]][dim_index] - entry_point.n[dim_index]) / ray->direction.n[dim_index] + entry_distance;
				}
				next_distances[dim_index] = MAX(next_distances[dim_index], entry_distance);
			}
			else
			{
				real cell_begin = indices[dim_index] == 0 ? m_bounds.m[dim_index][0] : m_cell_planes[indices[dim_index] - 1][dim_index];

				if (fabs(ray->direction.n[dim_index]) < 0.000001f)
				{
					next_distances[dim_index] = REAL_MAX;
				}
				else
				{
					next_distances[dim_index] = (cell_begin - entry_point.n[dim_index]) / ray->direction.n[dim_index] + entry_distance;
				}
				next_distances[dim_index] = MAX(next_distances[dim_index], entry_distance);
			}
		}

		while (true)
		{
			long cell_designator = nug_designator_build(indices[0], indices[1], indices[2], m_maximum_dimension);
			long *cell_index;

			if (next_distances[0] > next_distances[1])
			{
				if (next_distances[1] > next_distances[2])
				{
					dim_index = 2;
				}
				else
				{
					dim_index = 1;
				}
			}
			else if (next_distances[0] > next_distances[2])
			{
				dim_index = 2;
			}
			else
			{
				dim_index = 0;
			}

			if (m_cell_hash.find(&cell_designator, &cell_index))
			{
				s_nu_grid_cell const *cell = &m_cells[*cell_index];
				long reference_index = cell->first_reference_index;
				long reference_count = cell->reference_count;
				bool found = false;
				s_nu_grid_hit nearest_hit;
				s_nu_grid_hit test_hit;

				nearest_hit.distance = MIN(maximum_distance, next_distances[dim_index]);
				ray->maximum_distance = nearest_hit.distance;
				ray->minimum_distance = current_minimum_distance;
				for (; reference_count > 0; reference_count--, reference_index++)
				{
					long reference = m_references[reference_index];
					long index = reference & NU_GRID_REFERENCE_INDEX_MASK;

					if (reference & NU_GRID_REFERENCE_TRIANGLE_FLAG)
					{
						if (!m_mesh->test_ray(index, &ray_test, ray, &test_hit))
						{
							continue;
						}
						test_hit.element = this;
					}
					else
					{
						if (m_elements[index]->is_active() || !m_elements[index]->test_ray(ray, &test_hit))
						{
							continue;
						}
					}
					if (test_hit.distance < nearest_hit.distance)
					{
						nearest_hit = test_hit;
						found = true;
					}
				}
				if (found)
				{
					*hit = nearest_hit;
					result = true;
					break;
				}
			}

			if (maximum_distance < next_distances[dim_index])
			{
				break;
			}
			if (signs[dim_index] >= 0.0f)
			{
				if (++indices[dim_index] >= m_grid_dim[dim_index])
				{
					break;
				}
			}
			else
			{
				if (--indices[dim_index] < 0)
				{
					break;
				}
			}

			real cell_end = m_cell_planes[indices[dim_index]][dim_index];
			real cell_begin = indices[dim_index] == 0 ? m_bounds.m[dim_index][0] : m_cell_planes[indices[dim_index] - 1][dim_index];
			real delta_t = (cell_end - cell_begin) * inverse_direction[dim_index] * signs[dim_index];

			match_assert(THIS_FILE, 454, delta_t>=0.0f);
			current_minimum_distance = next_distances[dim_index];
			next_distances[dim_index] += delta_t;
		}
		ray->minimum_distance = minimum_distance;
		ray->maximum_distance = maximum_distance;
	}

	if (result && hit->element == this)
	{
		m_mesh->finish_hit(ray, hit);
	}
	else if (hit->element == this)
	{
		hit->geometric_normal = *global_zero_vector3d;
		hit->normal = *global_zero_vector3d;
		hit->position = *global_origin3d;
	}

	return result;
}

bool c_nu_grid::intersects_cell(real_rectangle3d const *bounds)
{
	bool intersects = false;

	match_assert(THIS_FILE, 483, m_built);
	if (rectangle_intersects_rectangle3d(bounds, &m_bounds))
	{
		long element_count = m_elements.size();

		for (long element_index = 0; element_index < element_count; element_index++)
		{
			if (m_elements[element_index]->intersects_cell(bounds))
			{
				intersects = true;
				break;
			}
		}
		if (m_mesh && !intersects)
		{
			long triangle_count = m_mesh->m_triangle_count;

			for (long triangle_index = 0; triangle_index < triangle_count; triangle_index++)
			{
				if (m_mesh->triangle_intersects_rectangle(triangle_index, bounds))
				{
					break;
				}
			}
		}

		/* the original does not look at what it found: the bounds alone decide */
		intersects = true;
	}

	return intersects;
}

void c_nu_grid::get_bounds(real_rectangle3d *bounds)
{
	match_assert(THIS_FILE, 542, m_built);
	*bounds = m_bounds;
}

void c_nu_grid::add_geometry(c_lightmap_intermediate_geometry const *geometry, long section_index, bool is_structure)
{
	match_assert(THIS_FILE, 554, !m_built);
	match_assert(THIS_FILE, 555, !m_mesh);
	m_mesh = match_new(THIS_FILE, 557, c_nu_grid_mesh)(geometry, section_index, is_structure);
}

void c_nu_grid::add_element(c_nu_grid_element *element)
{
	match_assert(THIS_FILE, 565, !m_built);
	m_elements.push_back(element);
}

static inline void expand_bounds(real_rectangle3d *bounds)
{
	bounds->x0 -= 0.001f;
	bounds->x1 += 0.001f;
	bounds->y0 -= 0.001f;
	bounds->y1 += 0.001f;
	bounds->z0 -= 0.001f;
	bounds->z1 += 0.001f;
}

inline bool c_nu_grid::reference_intersects_rectangle(long reference, real_rectangle3d const *bounds) const
{
	long index = reference & NU_GRID_REFERENCE_INDEX_MASK;

	if (reference & NU_GRID_REFERENCE_TRIANGLE_FLAG)
	{
		return m_mesh->triangle_intersects_rectangle(index, bounds);
	}

	return m_elements[index]->intersects_cell(bounds);
}

bool c_nu_grid::build(bool print_statistics)
{
	match_assert(THIS_FILE, 573, !m_built);

	std::vector<real_rectangle3d, c_lightmap_allocator<real_rectangle3d > > reference_bounds;
	std::vector<long, c_lightmap_allocator<long > > references;
	long duplicated_cell_count = 0;
	bool success = true;
	long occupied_cell_count = 0;
	long occupied_reference_count = 0;
	long dim_index;

	do
	{
		m_bounds = *global_null_rectangle3d;
		if (m_mesh)
		{
			long triangle_count = m_mesh->m_triangle_count;

			for (long triangle_index = 0; triangle_index < triangle_count; triangle_index++)
			{
				if (m_mesh->get_triangle(triangle_index)->is_used_by_lightmapper())
				{
					real_rectangle3d bounds;

					m_mesh->get_triangle_bounds(triangle_index, &bounds);
					expand_bounds(&bounds);
					reference_bounds.push_back(bounds);
					real_rectangle3d_enclose_rectangle(&m_bounds, &bounds);
					references.push_back(triangle_index | NU_GRID_REFERENCE_TRIANGLE_FLAG);
				}
			}
		}

		long element_count = m_elements.size();

		for (long element_index = 0; element_index < element_count; element_index++)
		{
			real_rectangle3d bounds;

			m_elements[element_index]->get_bounds(&bounds);
			expand_bounds(&bounds);
			reference_bounds.push_back(bounds);
			real_rectangle3d_enclose_rectangle(&m_bounds, &bounds);
			references.push_back(element_index & NU_GRID_REFERENCE_INDEX_MASK);
		}

		long bounds_count = reference_bounds.size();

		if (bounds_count == 0)
		{
			success = false;
			break;
		}

		/* the cells end where things end, so that about as many end in each */
		for (dim_index = 0; dim_index < 3; dim_index++)
		{
			std::vector<long, c_lightmap_allocator<long > > cutoffs;
			real last_cutoff;

			qsort_elements(&*reference_bounds.begin(), bounds_count, sizeof(real_rectangle3d), rectangle_upper_bound_compare, (void const *)dim_index);
			last_cutoff = m_bounds.m[dim_index][0];
			for (long bounds_index = 0; bounds_index < bounds_count; bounds_index++)
			{
				real_rectangle3d const *bounds = &reference_bounds[bounds_index];

				if (bounds->m[dim_index][1] - last_cutoff > 0.01f || (cutoffs.size() == 0 && bounds_index == bounds_count - 1))
				{
					cutoffs.push_back(bounds_index);
					last_cutoff = bounds->m[dim_index][1];
				}
			}
			cutoffs[cutoffs.size() - 1] = bounds_count - 1;

			long valid_cutoffs_count = cutoffs.size();

			match_assert(THIS_FILE, 694, valid_cutoffs_count>0);
			m_grid_dim[dim_index] = MIN(m_maximum_dimension, valid_cutoffs_count);
			for (long plane_index = 0; plane_index < m_grid_dim[dim_index]; plane_index++)
			{
				long divisor = m_grid_dim[dim_index] == 1 ? 1 : m_grid_dim[dim_index] - 1;
				long cutoff_index = (valid_cutoffs_count - 1) * plane_index / divisor;

				m_cell_planes[plane_index][dim_index] = reference_bounds[cutoffs[cutoff_index]].m[dim_index][1] + 10.0f * 0.001f;
			}
		}

		/* first all cells with one x, then those of them with one y, then the cell itself */
		for (long x = 0; x < m_grid_dim[0]; x++)
		{
			std::vector<long, c_lightmap_allocator<long > > x_references;
			long reference_count = references.size();
			real_rectangle3d x_bounds;

			x_references.reserve(reference_count);
			if (get_cell_bounds(x, NONE, NONE, &x_bounds))
			{
				for (long reference_index = 0; reference_index < reference_count; reference_index++)
				{
					long reference = references[reference_index];

					if (reference_intersects_rectangle(reference, &x_bounds))
					{
						x_references.push_back(reference);
					}
				}

				for (long y = 0; y < m_grid_dim[1]; y++)
				{
					std::vector<long, c_lightmap_allocator<long > > y_references;
					long x_reference_count = x_references.size();
					real_rectangle3d y_bounds;

					y_references.reserve(x_reference_count);
					if (get_cell_bounds(x, y, NONE, &y_bounds))
					{
						for (long reference_index = 0; reference_index < x_reference_count; reference_index++)
						{
							long reference = x_references[reference_index];

							if (reference_intersects_rectangle(reference, &y_bounds))
							{
								y_references.push_back(reference);
							}
						}

						long y_reference_count = y_references.size();

						if (y_reference_count)
						{
							for (long z = 0; z < m_grid_dim[2]; z++)
							{
								std::vector<long, c_lightmap_allocator<long > > cell_references;
								real_rectangle3d cell_bounds;

								cell_references.reserve(y_reference_count);
								if (get_cell_bounds(x, y, z, &cell_bounds))
								{
									for (long reference_index = 0; reference_index < y_reference_count; reference_index++)
									{
										long reference = y_references[reference_index];

										if (reference_intersects_rectangle(reference, &cell_bounds))
										{
											cell_references.push_back(reference);
										}
									}

									if (!cell_references.empty())
									{
										long cell_reference_count = cell_references.size();
										long nug_designator = nug_designator_build(x, y, z, m_maximum_dimension);
										long cell_index;

										qsort_elements(&*cell_references.begin(), cell_reference_count, sizeof(long), nu_grid_reference_compare, NULL);
										occupied_cell_count++;
										occupied_reference_count += cell_reference_count;
										cell_index = find_duplicate_cell(x, y, z, &*cell_references.begin(), cell_reference_count);
										if (cell_index == NONE)
										{
											s_nu_grid_cell cell;

											cell_index = m_cells.size();
											g_nu_grid_cell_bounds.push_back(cell_bounds);
											cell.first_reference_index = m_references.size();
											cell.reference_count = cell_reference_count;
											m_cells.push_back(cell);
											for (long reference_index = 0; reference_index < cell_reference_count; reference_index++)
											{
												m_references.push_back(cell_references[reference_index]);
											}
										}
										else
										{
											duplicated_cell_count++;
										}
										m_cell_hash.add(nug_designator, cell_index);
									}
								}
							}
						}
					}
				}
			}
		}

		m_cell_hash.sort();
		if (print_statistics)
		{
			double ratio = (double)occupied_reference_count / (double)occupied_cell_count;

			printf(
				"NUG BUILD: built a grid with %d triangles and %d elements\n"
				"           made %d cells and %d designators (%d duplicated cells)\n"
				"           mean ratio of %f designators per occupied cell\n",
				m_mesh ? m_mesh->m_triangle_count : 0,
				m_elements.size(),
				m_cells.size(),
				m_references.size(),
				duplicated_cell_count,
				ratio);
		}
		m_built = true;
	}
	while (false);

	return success;
}

/* NONE for all cells of an axis. False if the cell has no size. */
bool c_nu_grid::get_cell_bounds(long x, long y, long z, real_rectangle3d *bounds) const
{
	long indices[3] = { x, y, z };
	bool result = true;

	for (long dim_index = 0; result && dim_index < 3; dim_index++)
	{
		long index = indices[dim_index];

		if (index == NONE)
		{
			bounds->m[dim_index][0] = m_bounds.m[dim_index][0];
			bounds->m[dim_index][1] = m_bounds.m[dim_index][1];
		}
		else
		{
			match_assert(THIS_FILE, 951, index>=0 && index<m_grid_dim[dim_index]);
			bounds->m[dim_index][0] = index == 0 ? m_bounds.m[dim_index][0] : m_cell_planes[index - 1][dim_index];
			bounds->m[dim_index][1] = m_cell_planes[index][dim_index];
		}
		result = bounds->m[dim_index][0] != bounds->m[dim_index][1];
		bounds->m[dim_index][0] -= 0.001f;
		bounds->m[dim_index][1] += 0.001f;
	}

	return result;
}

/* NONE for a point outside the grid, or the nearest cell if clamp. */
long c_nu_grid::get_nug_designator(real_point3d const *point, bool clamp) const
{
	long nug_designator = NONE;
	long indices[3];

	if (clamp
		|| (point->x >= m_bounds.x0 && point->x <= m_bounds.x1
			&& point->y >= m_bounds.y0 && point->y <= m_bounds.y1
			&& point->z >= m_bounds.z0 && point->z <= m_bounds.z1))
	{
		for (long dim_index = 0; dim_index < 3; dim_index++)
		{
			long first_index = 0;
			long last_index = m_grid_dim[dim_index];

			while (first_index != last_index)
			{
				long middle_index = (last_index + first_index) >> 1;

				if (point->n[dim_index] > m_cell_planes[middle_index][dim_index])
				{
					first_index = middle_index + 1;
				}
				else
				{
					last_index = middle_index;
				}
			}
			first_index = PIN(first_index, 0, m_grid_dim[dim_index] - 1);
			indices[dim_index] = MIN(first_index, m_grid_dim[dim_index] - 1);
		}
		nug_designator = nug_designator_build(indices[0], indices[1], indices[2], m_maximum_dimension);
	}

	return nug_designator;
}

/* ---------- code: designators */

static long nug_designator_build(long x, long y, long z, long grid_dim)
{
	match_assert(THIS_FILE, 1024, x>=0 && x<grid_dim);
	match_assert(THIS_FILE, 1025, y>=0 && y<grid_dim);
	match_assert(THIS_FILE, 1026, z>=0 && z<grid_dim);

	return (((x << 8) | y) << 8) | z;
}

void nug_designator_get_coordinates(long nug_designator, long *x, long *y, long *z)
{
	*x = (nug_designator >> 16) & 0xFF;
	*y = (nug_designator >> 8) & 0xFF;
	*z = nug_designator & 0xFF;
}

/* ---------- code: comparisons */

static bool __cdecl rectangle_upper_bound_compare(void const *a, void const *b, void const *data)
{
	long dim_index = (long)data;

	return ((real_rectangle3d const *)a)->m[dim_index][1] > ((real_rectangle3d const *)b)->m[dim_index][1];
}

static bool __cdecl nu_grid_reference_compare(void const *a, void const *b, void const *data)
{
	return *(long const *)a < *(long const *)b;
}

/* A cell near this one with the same things in it can be used again. */
long c_nu_grid::find_duplicate_cell(long x, long y, long z, long const *references, long reference_count)
{
	long result = NONE;

	for (long other_x = x - 2; other_x <= x; other_x++)
	{
		for (long other_y = y - 2; other_y <= y; other_y++)
		{
			for (long other_z = z - 2; other_z <= z; other_z++)
			{
				if (other_x >= 0 && other_y >= 0 && other_z >= 0 && !(other_x == x && other_y == y && other_z == z))
				{
					long *cell_index;

					if (m_cell_hash.find_unsorted(nug_designator_build(other_x, other_y, other_z, m_maximum_dimension), &cell_index))
					{
						s_nu_grid_cell const *cell = &m_cells[*cell_index];

						if (cell->reference_count == reference_count && !csmemcmp(&m_references[cell->first_reference_index], references, reference_count * sizeof(long)))
						{
							result = *cell_index;
							break;
						}
					}
				}
			}
		}
	}

	return result;
}

/* ---------- code: c_transformed_nu_grid */

bool c_transformed_nu_grid::intersects_cell(real_rectangle3d const *bounds)
{
	real_rectangle3d transformed_bounds;

	get_bounds(&transformed_bounds);

	return rectangle_intersects_rectangle3d(&transformed_bounds, bounds);
}

bool c_transformed_nu_grid::test_ray(s_nu_grid_ray *ray, s_nu_grid_hit *hit)
{
	s_nu_grid_ray transformed_ray;
	s_nu_grid_hit transformed_hit;
	bool result;

	match_assert(THIS_FILE, 1450, this->m_nug!=(c_nug *)0xffffffff && this->m_nug!=NULL);
	transformed_ray = *ray;
	matrix4x3_inverse_transform_point(&m_transform, &ray->position, &transformed_ray.position);
	matrix4x3_inverse_transform_vector(&m_transform, &ray->direction, &transformed_ray.direction);
	result = m_nug->test_ray(&transformed_ray, &transformed_hit);
	if (result)
	{
		csmemcpy(hit, &transformed_hit, sizeof(s_nu_grid_hit));
		hit->element = this;
		if (!ray->any_hit || hit->type == _nu_grid_hit_type_transparent || hit->type == _nu_grid_hit_type_alpha_tested)
		{
			matrix4x3_transform_point(&m_transform, &transformed_hit.position, &hit->position);
			matrix4x3_transform_vector(&m_transform, &transformed_hit.normal, &hit->normal);
			matrix4x3_transform_vector(&m_transform, &transformed_hit.geometric_normal, &hit->geometric_normal);
			if (m_transform.scale != 1.0f)
			{
				normalize3d(&hit->normal);
				normalize3d(&hit->geometric_normal);
			}
		}
	}

	return result;
}

void c_transformed_nu_grid::get_bounds(real_rectangle3d *bounds)
{
	real_rectangle3d nug_bounds;
	real_point3d vertices[8];
	long vertex_count;

	m_nug->get_bounds(&nug_bounds);
	vertex_count = rectangle3d_build_vertices(&nug_bounds, 8, vertices);
	*bounds = *global_null_rectangle3d;
	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		matrix4x3_transform_point(&m_transform, &vertices[vertex_index], &vertices[vertex_index]);
		real_rectangle3d_enclose_point(bounds, &vertices[vertex_index]);
	}
}

c_lightmap_proxy *c_transformed_nu_grid::get_owner()
{
	return m_owner;
}

/* ---------- code: triangles and rectangles */

static inline void enclose_projection(real_point3d const *point, real_vector3d const *axis, real *min, real *max)
{
	real projection = dot_product3d((real_vector3d const *)point, axis);

	*min = MIN(*min, projection);
	*max = MAX(*max, projection);
}

static void project_triangle(real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, real_vector3d const *axis, real *min, real *max)
{
	*min = REAL_MAX;
	*max = -REAL_MAX;
	enclose_projection(p0, axis, min, max);
	enclose_projection(p1, axis, min, max);
	enclose_projection(p2, axis, min, max);
	match_assert(THIS_FILE, 1529, *min<=*max);
}

static void project_rectangle(real_rectangle3d const *bounds, real_vector3d const *axis, real *min, real *max)
{
	real_point3d vertices[8];
	long vertex_count = NUMBEROF(vertices);

	rectangle3d_build_vertices(bounds, NUMBEROF(vertices), vertices);
	*min = REAL_MAX;
	*max = -REAL_MAX;
	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		enclose_projection(&vertices[vertex_index], axis, min, max);
	}
	match_assert(THIS_FILE, 1555, *min<=*max);
}

/* They are apart if one of these axes separates them: the triangle's normal, those of the rectangle, and the products of their edges. */
static bool triangle_intersects_rectangle3d(real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, real_plane3d const *plane, real_rectangle3d const *bounds)
{
	real_vector3d edges[3];
	real triangle_min;
	real triangle_max;
	real bounds_min;
	real bounds_max;
	bool intersects = false;

	vector_from_points3d(p0, p1, &edges[0]);
	vector_from_points3d(p0, p2, &edges[1]);
	vector_from_points3d(p1, p2, &edges[2]);

	triangle_max = triangle_min = dot_product3d((real_vector3d const *)p0, &plane->n);
	project_rectangle(bounds, &plane->n, &bounds_min, &bounds_max);
	if (triangle_min - 0.001f > bounds_max || bounds_min - 0.001f > triangle_max)
	{
		goto done;
	}

	for (long dim_index = 0; dim_index < 3; dim_index++)
	{
		real_vector3d unit_vector = *global_zero_vector3d;

		bounds_min = bounds->m[dim_index][0];
		bounds_max = bounds->m[dim_index][1];
		unit_vector.n[dim_index] = 1.0f;
		project_triangle(p0, p1, p2, &unit_vector, &triangle_min, &triangle_max);
		if (triangle_min - 0.001f > bounds_max || bounds_min - 0.001f > triangle_max)
		{
			goto done;
		}
	}

	for (long edge_index = 0; edge_index < 3; edge_index++)
	{
		for (long dim_index = 0; dim_index < 3; dim_index++)
		{
			real_vector3d unit_vector = *global_zero_vector3d;
			real_vector3d axis;

			unit_vector.n[dim_index] = 1.0f;
			cross_product3d(&unit_vector, &edges[edge_index], &axis);
			normalize3d(&axis);
			project_triangle(p0, p1, p2, &axis, &triangle_min, &triangle_max);
			project_rectangle(bounds, &axis, &bounds_min, &bounds_max);
			if (triangle_min - 0.001f > bounds_max || bounds_min - 0.001f > triangle_max)
			{
				goto done;
			}
		}
	}

	intersects = true;

done:
	return intersects;
}

/* The weights of the three vertices at a point of the triangle, seen along the axis the projection leaves out. */
static void triangle_get_barycentric_coordinates(real_point3d const *point, real_point3d const *p0, real_point3d const *p1, real_point3d const *p2, long projection, real projected_area, real_vector3d *weights)
{
	switch (projection)
	{
	case 0:
		weights->i = ((point->z - p2->z) * (p1->y - p2->y) - (point->y - p2->y) * (p1->z - p2->z)) / projected_area;
		weights->j = ((p2->y - p0->y) * (point->z - p0->z) - (point->y - p0->y) * (p2->z - p0->z)) / projected_area;
		weights->k = ((point->z - p1->z) * (p0->y - p1->y) - (point->y - p1->y) * (p0->z - p1->z)) / projected_area;
		break;

	case 1:
		weights->i = ((point->x - p2->x) * (p1->z - p2->z) - (p1->x - p2->x) * (point->z - p2->z)) / projected_area;
		weights->j = ((point->x - p0->x) * (p2->z - p0->z) - (point->z - p0->z) * (p2->x - p0->x)) / projected_area;
		weights->k = ((p0->z - p1->z) * (point->x - p1->x) - (point->z - p1->z) * (p0->x - p1->x)) / projected_area;
		break;

	case 2:
		weights->i = ((p1->x - p2->x) * (point->y - p2->y) - (point->x - p2->x) * (p1->y - p2->y)) / projected_area;
		weights->j = ((point->y - p0->y) * (p2->x - p0->x) - (point->x - p0->x) * (p2->y - p0->y)) / projected_area;
		weights->k = ((point->y - p1->y) * (p0->x - p1->x) - (point->x - p1->x) * (p0->y - p1->y)) / projected_area;
		break;
	}
}

/* Keeps the part of t0..t1 where denominator * t is at least numerator. */
static bool clip_ray_to_plane(real *t0, real *t1, real denominator, real numerator)
{
	if (denominator > 0.0f)
	{
		if (denominator * *t1 < numerator)
		{
			return false;
		}
		if (denominator * *t0 < numerator)
		{
			*t0 = numerator / denominator;
			return true;
		}
		else
		{
			return true;
		}
	}
	else if (denominator < 0.0f)
	{
		if (denominator * *t0 < numerator)
		{
			return false;
		}
		if (denominator * *t1 < numerator)
		{
			*t1 = numerator / denominator;
			return true;
		}
		else
		{
			return true;
		}
	}
	else
	{
		return numerator <= 0.0f;
	}
}

/* False if nothing of the ray was cut off, too. */
static bool clip_ray_to_box(real *t0, real *t1, real_vector3d const *position, real_vector3d const *direction, real width, real depth, real height)
{
	real old_t0 = *t0;
	real old_t1 = *t1;

	return clip_ray_to_plane(t0, t1, direction->i, -position->i)
		&& clip_ray_to_plane(t0, t1, -direction->i, position->i - width)
		&& clip_ray_to_plane(t0, t1, direction->j, -position->j)
		&& clip_ray_to_plane(t0, t1, -direction->j, position->j - depth)
		&& clip_ray_to_plane(t0, t1, direction->k, -position->k)
		&& clip_ray_to_plane(t0, t1, -direction->k, position->k - height)
		&& (*t0 != old_t0 || *t1 != old_t1);
}

static bool clip_ray_to_rectangle3d(real_rectangle3d const *bounds, real_point3d const *position, real_vector3d const *direction, real *t0, real *t1)
{
	real_vector3d relative_position;

	relative_position.i = position->x - bounds->x0;
	relative_position.j = position->y - bounds->y0;
	relative_position.k = position->z - bounds->z0;

	return clip_ray_to_box(t0, t1, &relative_position, direction, bounds->x1 - bounds->x0, bounds->y1 - bounds->y0, bounds->z1 - bounds->z0);
}

static real triangle_get_ray_distance(s_nu_grid_ray_test const *ray_test, s_nu_grid_ray const *ray, c_lightmap_mesh_triangle const *triangle)
{
	if (triangle->m_last_ray_identifier != ray_test->identifier)
	{
		real direction_dot_normal = dot_product3d(&ray->direction, &triangle->m_plane.n);
		real plane_distance;

		triangle->m_last_ray_identifier = ray_test->identifier;
		if (direction_dot_normal < 0.000001f && direction_dot_normal > -0.000001f
			|| (plane_distance = -triangle->m_plane.d - -dot_product3d(&triangle->m_plane.n, (real_vector3d const *)&ray->position)) < 0.000001f && plane_distance > -0.000001f && direction_dot_normal > 0.0f)
		{
			triangle->m_last_ray_distance = REAL_MAX;
		}
		else
		{
			real denominator = -direction_dot_normal;

			triangle->m_last_ray_distance = plane_distance / denominator;
		}
	}

	return triangle->m_last_ray_distance;
}
