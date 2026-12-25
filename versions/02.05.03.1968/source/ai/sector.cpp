/* ---------- headers */

#include <stdio.h>

#include "cseries/cseries.h"
#include "ai/ai_hint_definitions.h"
#include "ai/sector.h"
#include "cache/cache_files.h"
#include "cseries/cseries_errors.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "objects/object_types.h"
#include "objects/objects.h"
#include "objects/scenery.h"
#include "physics/bsp3d.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collision_models.h"
#include "physics/collisions.h"
#include "render/old_render_debug.h"
#include "render/render.h"
#include "render/render_debug.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\ai\\sector.cpp"

/* ---------- types */

struct bsp2d_ref
{
	long bsp2d_node_index;
};

/* the tool builds sectors with this */
struct sector_constructor
{
	short flags;
};

struct sector_bsp2d_node
{
	real_plane2d plane;
	long front_child;
	long back_child;
};

/* ---------- prototypes */

static long recursive_traverse_sector_bsp2d_node(long ref, real_point2d const *point, pathfinding_data const *pf_data);
static short environment_object_get_object_ref_index(long object_index);
static environment_object_bsp_reference *pathfinding_object_ref_find_bsp_ref(pathfinding_object_reference *object_ref, unsigned long bsp_reference);

/* ---------- code */

bool pathfinding_data_all_valid(long scenario_index)
{
	return pathfinding_data_valid(scenario_index, NONE);
}

bool pathfinding_data_valid(long scenario_index, short test_structure_index)
{
	scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
	bool valid = true;
	short bsp_index;

	if (scenario->ai_pathfinding_data.count != scenario->structure_bsp_references.count)
	{
		valid = false;
	}
	else
	{
		for (bsp_index = 0; bsp_index < scenario->structure_bsp_references.count; bsp_index++)
		{
			if (test_structure_index == NONE || bsp_index == test_structure_index)
			{
				scenario_structure_bsp_reference *structure_ref = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, bsp_index, scenario_structure_bsp_reference);

				if (structure_ref->structure_bsp.index != NONE)
				{
					structure_bsp *structure = (structure_bsp *)tag_get(STRUCTURE_BSP_TAG, structure_ref->structure_bsp.index);
					pathfinding_data *pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, bsp_index, pathfinding_data);

					if (structure->import_info_checksum != pf_data->structure_checksum)
					{
						valid = false;
						break;
					}
				}
			}
		}
	}

	return valid;
}

bool pathfinding_data_generate_all(void)
{
	error(_error_silent, "You can't generate pathfinding when running from a non-Tool build, dumbass!");

	return false;
}

bool pathfinding_data_generate(long scenario_index, short structure_index)
{
	bool success = false;

	error(_error_silent, "### ERROR pathfinding generation unavailable in cache file build");

	return success;
}

long collision_surface_get_sector(long surface_index, long object_index, unsigned long bsp_reference, real_point3d const *point)
{
	scenario *scenario = global_scenario_get();
	pathfinding_data *pf_data = NULL;
	collision_bsp const *collision_bsp = NULL;
	long sector_index;
	bool transform = false;
	real_matrix4x3 object_matrix;

	sector_index = NONE;

	if (global_structure_bsp_index < scenario->ai_pathfinding_data.count)
	{
		pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);

		if (object_index != NONE)
		{
			long node_index;
			collision_model_instance instance;

			if (collision_model_instance_new(&instance, object_index))
			{
				collision_bsp = collision_model_get_bsp(&instance, bsp_reference);
				node_index = collision_model_get_bsp_node_index(&instance, bsp_reference);
				object_matrix = instance.matrices[node_index];
				transform = true;
			}
		}
		else
		{
			collision_bsp = global_collision_bsp_get();
		}
	}

	if (pf_data != NULL && collision_bsp != NULL && surface_index != NONE)
	{
		bsp2d_ref const *bsp2d_ref = pathfinding_find_bsp2d_ref(pf_data, surface_index, object_index, bsp_reference);

		if (bsp2d_ref != NULL)
		{
			small_collision_surface *surface = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, surface_index, small_collision_surface);
			real_plane3d real_plane;
			real_point2d point2d;
			bool sign;
			short projection_axis;

			small_bsp3d_get_plane_from_designator((bsp3d const *)collision_bsp, surface->plane_designator, &real_plane);

			if (transform)
			{
				matrix4x3_transform_plane(&object_matrix, &real_plane, &real_plane);
			}

			projection_axis = projection_from_vector3d(&real_plane.n);
			sign = projection_sign_from_vector3d(&real_plane.n, projection_axis);
			project_point3d(point, projection_axis, sign, &point2d);
			sector_index = recursive_traverse_sector_bsp2d_node(bsp2d_ref->bsp2d_node_index, &point2d, pf_data);
		}
	}

	return sector_index;
}

static long recursive_traverse_sector_bsp2d_node(long ref, real_point2d const *point, pathfinding_data const *pf_data)
{
	if (!TEST_BIT(ref, LONG_BITS - 1))
	{
		return ref;
	}

	long decoded_ref = ref & 0x7FFFFFFF;
	if (decoded_ref >= 0 && decoded_ref < pf_data->bsp2d_nodes.count)
	{
		sector_bsp2d_node *bnode = TAG_BLOCK_GET_ELEMENT(&pf_data->bsp2d_nodes, decoded_ref, sector_bsp2d_node);

		match_assert(THIS_FILE, 2176, bnode != NULL);

		if (dot_product2d((real_vector2d const *)point, &bnode->plane.n) - bnode->plane.d > 0.0)
		{
			return recursive_traverse_sector_bsp2d_node(bnode->front_child, point, pf_data);
		}
		else
		{
			return recursive_traverse_sector_bsp2d_node(bnode->back_child, point, pf_data);
		}
	}
	return NONE;
}

bsp2d_ref const *pathfinding_find_bsp2d_ref(pathfinding_data const *pf_data, long surface_index, long object_index, unsigned long bsp_reference)
{
	bsp2d_ref const *result = NULL;

	match_assert(THIS_FILE, 2242, pf_data);
	match_assert(THIS_FILE, 2243, surface_index!=NONE);

	if (object_index == NONE)
	{
		if (surface_index >= 0 && surface_index < pf_data->bsp2d_refs.count)
		{
			result = TAG_BLOCK_GET_ELEMENT(&pf_data->bsp2d_refs, surface_index, bsp2d_ref);
		}
	}
	else
	{
		short object_ref_index = environment_object_get_object_ref_index(object_index);

		if (object_ref_index >= 0 && object_ref_index < pf_data->object_refs.count)
		{
			pathfinding_object_reference *object_ref = TAG_BLOCK_GET_ELEMENT(&pf_data->object_refs, object_ref_index, pathfinding_object_reference);
			environment_object_bsp_reference *bsp_ref = pathfinding_object_ref_find_bsp_ref(object_ref, bsp_reference);

			if (bsp_ref != NULL && surface_index >= 0 && surface_index < bsp_ref->bsp2d_refs.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&bsp_ref->bsp2d_refs, surface_index, bsp2d_ref);
			}
		}
	}

	return result;
}

static short environment_object_get_object_ref_index(long object_index)
{
	short result = NONE;
	object_datum *object = object_get(object_index);

	if (object->object.type == _object_type_scenery)
	{
		scenery_datum *scenery = (scenery_datum *)object;

		result = scenery->scenery.pathfinding_object_index;
	}

	return result;
}

static environment_object_bsp_reference *pathfinding_object_ref_find_bsp_ref(pathfinding_object_reference *object_ref, unsigned long bsp_reference)
{
	environment_object_bsp_reference *result = NULL;
	long bsp_index;

	for (bsp_index = 0; bsp_index < object_ref->bsps.count; bsp_index++)
	{
		environment_object_bsp_reference *bsp_ref = TAG_BLOCK_GET_ELEMENT(&object_ref->bsps, bsp_index, environment_object_bsp_reference);

		if (bsp_ref->bsp_reference == bsp_reference)
		{
			result = bsp_ref;
			break;
		}
	}

	return result;
}

void get_sector_normal(sector *sector, real_vector3d *normal)
{
	get_sector_flags_normal(sector->flags, normal);
}

void get_sector_flags_normal(long flags, real_vector3d *normal)
{
	if (TEST_BIT(flags, _sector_floor))
	{
		set_real_vector3d(normal, 0.0f, 0.0f, 1.0f);
	}
	else if (TEST_BIT(flags, _sector_ceiling))
	{
		set_real_vector3d(normal, 0.0f, 0.0f, -1.0f);
	}
	else if (TEST_BIT(flags, _sector_wall_north))
	{
		set_real_vector3d(normal, 0.0f, 1.0f, 0.0f);
	}
	else if (TEST_BIT(flags, _sector_wall_south))
	{
		set_real_vector3d(normal, 0.0f, -1.0f, 0.0f);
	}
	else if (TEST_BIT(flags, _sector_wall_east))
	{
		set_real_vector3d(normal, 1.0f, 0.0f, 0.0f);
	}
	else if (TEST_BIT(flags, _sector_wall_west))
	{
		set_real_vector3d(normal, -1.0f, 0.0f, 0.0f);
	}
	else
	{
		match_assert(THIS_FILE, 2305, false);
	}
}

void get_sector_normal(sector_constructor *sector, real_vector3d *normal)
{
	get_sector_flags_normal(sector->flags, normal);
}

void runtime_link_iterator_new(runtime_link_iterator *iterator, pathfinding_data const *pf_data, long sector_index, long first_link_index, bool include_hints)
{
	iterator->sector_index = sector_index;
	sector *sect = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, sector);
	iterator->link_index = NONE;
	iterator->vertex_index = NONE;
	iterator->next_link_index = first_link_index;
	iterator->first_link_index = first_link_index;
	iterator->pf_data = pf_data;
	if (pf_data->hints.count > 0 && include_hints)
	{
		iterator->next_hint_index = sect->hint_index;
	}
	else
	{
		iterator->next_hint_index = NONE;
	}
}

void runtime_link_iterator_new(runtime_link_iterator *iterator, pathfinding_data const *pf_data, long sector_index, bool include_hints)
{
	sector *sect = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, sector);
	runtime_link_iterator_new(iterator, pf_data, sector_index, sect->first_link_index, include_hints);
}

sector_link *runtime_link_iterator_next(runtime_link_iterator *iterator)
{
	sector_link *link = NULL;
	if (iterator->next_hint_index != NONE)
	{
		iterator->link_index = NONE;
		iterator->hint_index = iterator->next_hint_index;
		pathfinding_hint_data *hint = TAG_BLOCK_GET_ELEMENT(&iterator->pf_data->hints, iterator->hint_index, pathfinding_hint_data);
		iterator->next_hint_index = hint->next_hint;
		if (hint->type == _hint_type_intersection)
		{
			iterator->link_index = hint->intersection.link_index;
			link = TAG_BLOCK_GET_ELEMENT(&iterator->pf_data->sector_links, iterator->link_index, sector_link);
			iterator->reversed = link->sectors[1] == iterator->sector_index;
		}
		else
		{
			return runtime_link_iterator_next(iterator);
		}
	}
	else if (iterator->next_link_index != NONE)
	{
		iterator->link_index = iterator->next_link_index;
		link = TAG_BLOCK_GET_ELEMENT(&iterator->pf_data->sector_links, iterator->link_index, sector_link);
		iterator->reversed = link->sectors[1] == iterator->sector_index;
		iterator->next_link_index = link->links[iterator->reversed];
		if (iterator->next_link_index == iterator->first_link_index)
		{
			iterator->next_link_index = NONE;
		}
	}
	if (link != NULL)
	{
		if (iterator->reversed)
		{
			iterator->vertex_index = link->index;
		}
		else
		{
			iterator->vertex_index = link->index;
		}
	}
	return link;
}

void sector_bsps_debug_spray_proc(collision_result *collision, void *context)
{
	real_argb_color const *color_table[8] =
	{
		global_real_argb_red,
		global_real_argb_orange,
		global_real_argb_green,
		global_real_argb_blue,
		global_real_argb_lightblue,
		global_real_argb_green,
		global_real_argb_aqua,
		global_real_argb_darkgreen
	};
	long sector_index;

	if (collision->type == _collision_result_structure)
	{
		collision->object_index = NONE;
	}

	sector_index = collision_surface_get_sector(
		collision->surface_index,
		collision->object_index,
		collision->bsp_reference,
		&collision->point);

	if (sector_index != NONE)
	{
		real dist = distance3d(&render.camera.position, &collision->point);
		real radius = dist * 0.01;
		OLD_render_debug_point(true, &collision->point, radius, color_table[sector_index % 8]);
	}
}

void sector_bsps_debug(void)
{
	real_argb_color const *color_table[8] =
	{
		global_real_argb_red,
		global_real_argb_orange,
		global_real_argb_green,
		global_real_argb_blue,
		global_real_argb_lightblue,
		global_real_argb_green,
		global_real_argb_aqua,
		global_real_argb_darkgreen
	};
	unsigned long flags = 0;
	scenario *scenario;
	pathfinding_data *pf_data;
	real k_collision_debug_length;
	real_vector3d v;
	collision_result collision;

	SET_FLAG(flags, _collision_test_structure_bit, true);
	SET_FLAG(flags, _collision_test_objects_bit, true);
	SET_FLAG(flags, _collision_test_ignore_nonpathfindable_objects_bit, true);

	scenario = global_scenario_get();
	if (scenario->ai_pathfinding_data.count <= global_structure_bsp_index)
	{
		return;
	}
	pf_data = TAG_BLOCK_GET_ELEMENT(&scenario->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);

	render_debug_spray(sector_bsps_debug_spray_proc, flags, 60, 45, NULL);
	k_collision_debug_length = 100.0f;
	set_real_vector3d(&v, 0.0f, 0.0f, -k_collision_debug_length);
	matrix4x3_transform_vector(&render.projection.view_to_world, &v, &v);
	if (collision_test_vector(flags, &render.camera.position, &v, NONE, &collision))
	{
		long sector_index;
		char orientation_string[20];
		char textstring[100];

		if (collision.type == _collision_result_structure)
		{
			collision.object_index = NONE;
		}
		sector_index = collision_surface_get_sector(
			collision.surface_index,
			collision.object_index,
			collision.bsp_reference,
			&collision.point);
		if (sector_index != NONE)
		{
			sector *sect = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, sector);
			if (TEST_BIT(sect->flags, _sector_floor))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "Floor\n");
			}
			else if (TEST_BIT(sect->flags, _sector_ceiling))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "Ceiling\n");
			}
			else if (TEST_BIT(sect->flags, _sector_wall_north))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "North wall\n");
			}
			else if (TEST_BIT(sect->flags, _sector_wall_south))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "South wall\n");
			}
			else if (TEST_BIT(sect->flags, _sector_wall_east))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "East wall\n");
			}
			else if (TEST_BIT(sect->flags, _sector_wall_west))
			{
				_snprintf(orientation_string, sizeof(orientation_string), "West wall\n");
			}
		}
		else
		{
			_snprintf(orientation_string, sizeof(orientation_string), "");
		}
		if (sector_index != NONE)
		{
			_snprintf(textstring, sizeof(textstring), "Sector: %i %s", sector_index, orientation_string);
		}
		else
		{
			_snprintf(textstring, sizeof(textstring), "Sector: NONE\n%s", orientation_string);
		}
		OLD_render_debug_sphere(true, &collision.point, 0.1f, color_table[(sector_index + 1) % 8]);
		if (sector_index != NONE)
		{
			sector_render_debug(sector_index, pf_data);
		}
		OLD_render_debug_string(textstring);
	}
}

void sector_render_debug(long sector_index, pathfinding_data const *pf_data)
{
	sector_render_debug(sector_index, pf_data, NULL);
}

void sector_render_debug(long sector_index, pathfinding_data const *pf_data, real_argb_color const *color)
{
	sector *sect = TAG_BLOCK_GET_ELEMENT(&pf_data->sectors, sector_index, sector);
	long link_index = sect->first_link_index;
	sector_link *link;

	while (link_index != NONE)
	{
		link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
		bool rev = link->sectors[1] == sector_index;
		real_point3d *pt1;
		real_point3d *v1;

		match_assert(THIS_FILE, 2579, link->index != NONE);
		pt1 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, sector_vertex)->point;
		v1 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, sector_vertex)->point;
		if (color == NULL)
		{
			if (TEST_BIT(link->flags, _sector_link_bsp2d_creation_error))
			{
				OLD_render_debug_line(true, pt1, v1, global_real_argb_red);
			}
			else
			{
				OLD_render_debug_line(true, pt1, v1, global_real_argb_blue);
			}
		}
		else
		{
			OLD_render_debug_line(true, pt1, v1, color);
		}
		link_index = link->links[rev];
		if (link_index == sect->first_link_index)
		{
			link_index = NONE;
		}
	}
}

void sector_link_render_debug(long link_index, pathfinding_data const *pf_data)
{
	char string[20];
	short sphere_index;
	sector_link *link = TAG_BLOCK_GET_ELEMENT(&pf_data->sector_links, link_index, sector_link);
	real_point3d *v0 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, sector_vertex)->point;
	real_point3d *v1 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, sector_vertex)->point;
	real_vector3d vector;
	real_vector3d normal;
	real length;
	real_point3d center;

	vector_from_points3d(v0, v1, &vector);
	normal = vector;
	length = normalize3d(&normal);

	sector_render_debug(link->sectors[0], pf_data, global_real_argb_red);
	sector_render_debug(link->sectors[1], pf_data, global_real_argb_blue);

	for (sphere_index = 1; sphere_index < 4; sphere_index++)
	{
		point_from_line3d(v0, &normal, length - sphere_index * length / 20.0f, &center);
		OLD_render_debug_sphere(true, &center, sphere_index * length / 40.0f, global_real_argb_green);
	}

	OLD_render_debug_line(true, v0, v1, global_real_argb_green);
	point_from_line3d(v0, &normal, length / 2.0f, &center);
	OLD_render_debug_string_at_point(&center, csprintf(string, "Link %i", link_index), global_real_argb_green);
}

void sector_render_links(pathfinding_data const *pf_data)
{
	real collision_debug_length = 100.0f;
	unsigned long flags;
	real_vector3d v;
	collision_result collision;
	real_rectangle2d frustum_bounds = render.projection.projection_bounds;

	frustum_bounds.x0 /= 2.0f;
	frustum_bounds.x1 /= 2.0f;
	frustum_bounds.y0 /= 2.0f;
	frustum_bounds.y1 /= 2.0f;

	set_real_vector3d(&v, collision_debug_length * frustum_bounds.x0, collision_debug_length * frustum_bounds.y0, -collision_debug_length);
	matrix4x3_transform_vector(&render.projection.view_to_world, &v, &v);

	flags = 0;
	SET_FLAG(flags, _collision_test_structure_bit, true);
	SET_FLAG(flags, _collision_test_objects_bit, true);
	SET_FLAG(flags, _collision_test_ignore_nonpathfindable_objects_bit, true);

	if (collision_test_vector(flags, &render.camera.position, &v, NONE, &collision))
	{
		long sector_index;

		if (collision.type == _collision_result_structure)
		{
			collision.object_index = NONE;
		}
		sector_index = collision_surface_get_sector(
			collision.surface_index,
			collision.object_index,
			collision.bsp_reference,
			&collision.point);
		if (sector_index != NONE)
		{
			OLD_render_debug_sphere(true, &collision.point, 0.1f, global_real_argb_white);

			real closest_distance = REAL_MAX;
			long best_link_index = NONE;
			runtime_link_iterator iterator;
			sector_link *link;
			real_point3d *v0;
			real_point3d *v1;

			runtime_link_iterator_new(&iterator, pf_data, sector_index, false);
			while ((link = runtime_link_iterator_next(&iterator)) != NULL)
			{
				v0 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index, sector_vertex)->point;
				v1 = &TAG_BLOCK_GET_ELEMENT(&pf_data->sector_vertices, link->index2, sector_vertex)->point;
				real_vector3d line;
				real distance;

				vector_from_points3d(v0, v1, &line);
				distance = point_to_line_distance_squared3d(&collision.point, v0, &line);
				if (distance < closest_distance)
				{
					closest_distance = distance;
					best_link_index = iterator.link_index;
				}
			}
			if (best_link_index != NONE)
			{
				sector_link_render_debug(best_link_index, pf_data);
			}
		}
	}
}

long sector_link_between(long sector_index0, long sector_index1)
{
	long result = NONE;
	pathfinding_data *path_data = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_pathfinding_data, global_structure_bsp_index, pathfinding_data);
	long link_index;
	sector *sect = TAG_BLOCK_GET_ELEMENT(&path_data->sectors, sector_index0, sector);
	sector_link *link;

	link_index = sect->first_link_index;

	while (true)
	{
		bool rev;

		link = TAG_BLOCK_GET_ELEMENT(&path_data->sector_links, link_index, sector_link);

		if ((link->sectors[0] == sector_index0 && link->sectors[1] == sector_index1) ||
			(link->sectors[1] == sector_index0 && link->sectors[0] == sector_index1))
		{
			result = link_index;
			break;
		}

		rev = link->sectors[1] == sector_index0;
		link_index = link->links[rev];

		if (link_index == sect->first_link_index)
		{
			break;
		}
	}

	if (result == NONE)
	{
		short hint_index = sect->hint_index;

		while (hint_index != NONE)
		{
			pathfinding_hint_data *hint = TAG_BLOCK_GET_ELEMENT(&path_data->hints, hint_index, pathfinding_hint_data);

			if (hint->type == _hint_type_intersection)
			{
				long hint_link_index = hint->intersection.link_index;

				link = TAG_BLOCK_GET_ELEMENT(&path_data->sector_links, hint_link_index, sector_link);

				if ((link->sectors[0] == sector_index0 && link->sectors[1] == sector_index1) ||
					(link->sectors[1] == sector_index0 && link->sectors[0] == sector_index1))
				{
					result = hint_link_index;
					break;
				}
			}

			hint_index = hint->next_hint;
		}
	}

	return result;
}
