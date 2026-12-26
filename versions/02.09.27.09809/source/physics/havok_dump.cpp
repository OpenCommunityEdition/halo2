/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "physics/havok_dump.h"
#include "camera/observer.h"
#include "game/players.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/havok_component.h"
#include "physics/havok_math.h"
#include "physics/havok_shape_collection.h"
#include "physics/havok_utilities.h"
#include "physics/physics_model_definitions.h"
#include "scenario/scenario.h"

#include <hkbase/hkBase.h>
#include <hkmath2/hkMath.h>
#include <hkcollide2/shape/bv/hkBvShape.h>
#include <hkcollide2/shape/capsule/hkCapsuleShape.h>
#include <hkcollide2/shape/convexvertices/hkConvexVerticesShape.h>
#include <hkcollide2/shape/list/hkListShape.h>
#include <hkcollide2/shape/mopp/hkMoppBvTreeShape.h>
#include <hkdynamics2/entity/hkRigidBody.h>
#include <hkdynamics2/entity/hkRigidBodyCinfo.h>
#include <hkutilities2/simulation/hkConvexSweepShape.h>

#include <float.h>
#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\physics\\havok_dump.cpp"

#define HAVOK_DUMP_DIRECTORY ""
#define HAVOK_DUMP_NEW_LINE "\r\n"

enum
{
	k_havok_dump_bytes_per_line = 30,
	k_vertices_per_triangle_count = 3
};

/* ---------- structures */

struct s_havok_dump_globals
{
	FILE *state_file;
	FILE *movie_file;
	short indentation;
};

struct s_havok_dump_surface_shape
{
	long m_point_count;
	long unused[3];
	real_vector4d m_points[MAXIMUM_VERTICES_PER_COLLISION_SURFACE];
};

struct s_havok_dump_surface_shapes
{
	long surface_count;
	s_havok_dump_surface_shape surface_shapes[1];
};

/* ---------- prototypes */

static void havok_dump_indent();
static void havok_dump_begin(char const *name);
static void havok_dump_end(char const *name);
static void havok_dump_camera();
static void havok_dump_collision_bsp(collision_bsp const *bsp);
static void havok_dump_shape(hkShape const *shape);
static void havok_dump_construction_info(hkRigidBody const *rigid_body);
static void havok_dump_data(long size, void const *data);

/* ---------- globals */

static s_havok_dump_globals g_havok_dump_globals = { NULL, NULL, 0 };

/* ---------- public code */

void havok_dump_world(char const *file_name, bool record_movie)
{
	match_assert(THIS_FILE, 62, file_name != NULL);

	_control87(_MCW_EM | _PC_53, _MCW_EM);

	g_havok_dump_globals.state_file = fopen(csnzprintf(temporary, sizeof(temporary), "%s%s.txt", HAVOK_DUMP_DIRECTORY, file_name), "w");
	g_havok_dump_globals.indentation = 0;
	if (g_havok_dump_globals.state_file)
	{
		c_data_iterator<c_havok_component> iterator;

		havok_dump_camera();

		havok_dump_begin("environment");
		havok_dump_begin("polygons");
		havok_dump_collision_bsp(global_collision_bsp_get());
		havok_dump_end("polygons");
		havok_dump_end("environment");

		iterator.begin(g_havok_component_data);
		while (iterator.next())
		{
			c_havok_component *havok_component = iterator.get_datum();

			if (havok_component->is_connected_to_world())
			{
				for (long rigid_body_index = 0; rigid_body_index < havok_component->get_rigid_body_count(); rigid_body_index++)
				{
					hkRigidBody *rigid_body = havok_component->DEBUG_get_rigid_body(rigid_body_index);
					long havok_component_index = iterator.get_index();

					havok_dump_begin("rigid_body");

					havok_dump_begin("construction_info");
					havok_dump_construction_info(rigid_body);
					havok_dump_end("construction_info");

					havok_dump_begin("shape");
					havok_dump_shape(rigid_body->getCollidable()->getShape());
					havok_dump_end("shape");

					havok_dump_begin("index");
					havok_dump_data(sizeof(havok_component_index), &havok_component_index);
					havok_dump_data(sizeof(rigid_body_index), &rigid_body_index);
					havok_dump_end("index");

					havok_dump_begin("velocity");
					havok_dump_data(sizeof(hkVector4), &rigid_body->getLinearVelocity());
					havok_dump_data(sizeof(hkVector4), &rigid_body->getAngularVelocity());
					havok_dump_end("velocity");

					havok_dump_end("rigid_body");
				}
			}
		}

		fclose(g_havok_dump_globals.state_file);
		g_havok_dump_globals.state_file = NULL;
	}

	_clearfp();
	real_math_reset_precision();

	if (record_movie)
	{
		havok_dump_world_close_movie();
		match_assert(THIS_FILE, 135, g_havok_dump_globals.movie_file == NULL);
		g_havok_dump_globals.movie_file = fopen(csnzprintf(temporary, sizeof(temporary), "%s%s%s.txt", HAVOK_DUMP_DIRECTORY, file_name, "_movie"), "w");
	}
}

void havok_dump_components(char const *file_name, long const *havok_component_indices, long havok_component_count)
{
	match_assert(THIS_FILE, 146, file_name != NULL);

	_control87(_MCW_EM | _PC_53, _MCW_EM);

	g_havok_dump_globals.state_file = fopen(csnzprintf(temporary, sizeof(temporary), "%s%s.txt", HAVOK_DUMP_DIRECTORY, file_name), "w");
	g_havok_dump_globals.indentation = 0;
	if (g_havok_dump_globals.state_file)
	{
		havok_dump_camera();

		for (long index = 0; index < havok_component_count; index++)
		{
			long havok_component_index = havok_component_indices[index];
			c_havok_component *havok_component = havok_component_get(havok_component_index);

			if (havok_component->is_connected_to_world())
			{
				for (long rigid_body_index = 0; rigid_body_index < havok_component->get_rigid_body_count(); rigid_body_index++)
				{
					hkRigidBody *rigid_body = havok_component->DEBUG_get_rigid_body(rigid_body_index);

					havok_dump_begin("rigid_body");

					havok_dump_begin("construction_info");
					havok_dump_construction_info(rigid_body);
					havok_dump_end("construction_info");

					havok_dump_begin("shape");
					havok_dump_shape(rigid_body->getCollidable()->getShape());
					havok_dump_end("shape");

					havok_dump_begin("index");
					havok_dump_data(sizeof(havok_component_index), &havok_component_index);
					havok_dump_data(sizeof(rigid_body_index), &rigid_body_index);
					havok_dump_end("index");

					havok_dump_begin("velocity");
					havok_dump_data(sizeof(hkVector4), &rigid_body->getLinearVelocity());
					havok_dump_data(sizeof(hkVector4), &rigid_body->getAngularVelocity());
					havok_dump_end("velocity");

					havok_dump_end("rigid_body");
				}
			}
		}

		fclose(g_havok_dump_globals.state_file);
		g_havok_dump_globals.state_file = NULL;
	}

	_clearfp();
	real_math_reset_precision();
}

void havok_dump_world_close_movie()
{
	if (g_havok_dump_globals.movie_file)
	{
		fclose(g_havok_dump_globals.movie_file);
	}
}

void havok_dump_world_record_frame()
{
	if (g_havok_dump_globals.movie_file)
	{
		c_data_iterator<c_havok_component> iterator;

		iterator.begin(g_havok_component_data);

		g_havok_dump_globals.indentation = 0;
		match_assert(THIS_FILE, 221, g_havok_dump_globals.state_file == NULL);
		g_havok_dump_globals.state_file = g_havok_dump_globals.movie_file;

		havok_dump_begin("frame");
		havok_dump_camera();

		while (iterator.next())
		{
			c_havok_component *havok_component = iterator.get_datum();

			if (havok_component->is_connected_to_world())
			{
				for (long rigid_body_index = 0; rigid_body_index < havok_component->get_rigid_body_count(); rigid_body_index++)
				{
					hkRigidBody *rigid_body = havok_component->DEBUG_get_rigid_body(rigid_body_index);
					long havok_component_index = iterator.get_index();

					havok_dump_begin("update_rigid_body");

					havok_dump_begin("index");
					havok_dump_data(sizeof(havok_component_index), &havok_component_index);
					havok_dump_data(sizeof(rigid_body_index), &rigid_body_index);
					havok_dump_end("index");

					havok_dump_begin("velocity");
					havok_dump_data(sizeof(hkVector4), &rigid_body->getLinearVelocity());
					havok_dump_data(sizeof(hkVector4), &rigid_body->getAngularVelocity());
					havok_dump_end("velocity");

					havok_dump_end("update_rigid_body");
				}
			}
		}

		havok_dump_end("frame");
		g_havok_dump_globals.state_file = NULL;
	}
}

/* ---------- private code */

static void havok_dump_indent()
{
	s_havok_dump_globals const *globals = &g_havok_dump_globals;

	for (short index = 0; index < globals->indentation; index++)
	{
		fprintf(globals->state_file, "\t");
	}
}

static void havok_dump_begin(char const *name)
{
	havok_dump_indent();
	fprintf(g_havok_dump_globals.state_file, "<%s>%s", name, HAVOK_DUMP_NEW_LINE);
	g_havok_dump_globals.indentation++;
}

static void havok_dump_end(char const *name)
{
	g_havok_dump_globals.indentation--;
	havok_dump_indent();
	fprintf(g_havok_dump_globals.state_file, "</%s>%s", name, HAVOK_DUMP_NEW_LINE);
}

static void havok_dump_camera()
{
	hkVector4 position;
	hkVector4 forward;
	hkVector4 up;

	havok_dump_begin("camera");

	s_observer_result const *camera = observer_get_camera(players_first_active_user());

	hkVector4_from_real_point3d(&position, &camera->position);
	hkVector4_from_real_vector3d(&forward, &camera->forward);
	hkVector4_from_real_vector3d(&up, &camera->up);

	havok_dump_data(sizeof(position), &position);
	havok_dump_data(sizeof(forward), &forward);
	havok_dump_data(sizeof(up), &up);

	havok_dump_end("camera");
}

static void havok_dump_collision_bsp(collision_bsp const *bsp)
{
	match_assert(THIS_FILE, 314, bsp);

	long surface_count = bsp->surfaces.count;
	s_havok_dump_surface_shape *surface_shapes = NULL;

	if (bsp->surfaces.count > 0)
	{
		collision_surface const *last_surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, bsp->surfaces.count - 1, collision_surface);

		if (TEST_BIT(last_surface->flags, _collision_surface_invalid_bit))
		{
			surface_count--;
		}
	}

	if (surface_count > 0)
	{
		long size = sizeof(long) + surface_count * sizeof(s_havok_dump_surface_shape);
		s_havok_dump_surface_shapes *dump = (s_havok_dump_surface_shapes *)match_malloc(THIS_FILE, 333, size);
		surface_shapes = dump->surface_shapes;

		dump->surface_count = surface_count;
		match_assert(THIS_FILE, 337, surface_shapes != NULL);

		for (long surface_index = 0; surface_index < surface_count; surface_index++)
		{
			collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, surface_index, collision_surface);
			s_havok_dump_surface_shape *surface_shape = &surface_shapes[surface_index];

			match_assert(THIS_FILE, 344, !TEST_BIT(surface->flags, _collision_surface_invalid_bit));

			long first_edge_index = surface->first_edge_index;
			long edge_index = first_edge_index;

			surface_shape->m_point_count = 0;

			do
			{
				collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, collision_edge);
				bool side = edge->surface_indices[1] == surface_index;
				collision_vertex const *vertex = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, edge->vertex_indices[side], collision_vertex);

				match_assert(THIS_FILE, 357, surface_shape->m_point_count<MAXIMUM_VERTICES_PER_COLLISION_SURFACE);

				real_vector4d *point = &surface_shape->m_points[surface_shape->m_point_count++];

				point->i = vertex->point.x;
				point->j = vertex->point.y;
				point->k = vertex->point.z;
				point->l = 0.0f;

				edge_index = edge->edge_indices[side];
			}
			while (edge_index != first_edge_index);

			match_assert(THIS_FILE, 370, surface_shape->m_point_count >= k_vertices_per_triangle_count);
		}

		havok_dump_data(size, dump);
		match_free(THIS_FILE, 375, dump);
	}
}

static void havok_dump_shape(hkShape const *shape)
{
	match_assert(THIS_FILE, 382, shape != NULL);

	switch (shape->getType())
	{
	case HK_SHAPE_UTILITY_CONVEX_SWEEP:
		{
			hkConvexSweepShape const *convex_sweep_shape = static_cast<hkConvexSweepShape const *>(shape);

			havok_dump_shape(convex_sweep_shape->getChildShape());
		}
		break;

	case HK_SHAPE_BV_TREE:
		{
			hkBvTreeShape const *mopp_shape = static_cast<hkBvTreeShape const *>(shape);

			havok_dump_begin("mopp_shape");
			havok_dump_shape(mopp_shape->getShapeCollection());
			havok_dump_end("mopp_shape");
		}
		break;

	case HK_SHAPE_LIST:
		{
			hkShapeCollection const *list_shape = static_cast<hkShapeCollection const *>(shape);

			havok_dump_begin("list_shape");
			for (hkShapeKey key = list_shape->getFirstKey(); key != HK_INVALID_SHAPE_KEY; key = list_shape->getNextKey(key))
			{
				hkShapeCollection::AllocBuffer buffer;

				havok_dump_shape(list_shape->getChildShape(key, buffer));
			}
			havok_dump_end("list_shape");
		}
		break;

	case HK_SHAPE_CONVEX_VERTICES:
		{
			hkConvexVerticesShape const *convex_vertices_shape = static_cast<hkConvexVerticesShape const *>(shape);

			havok_dump_begin("convex_vertices_shape");
			match_assert(THIS_FILE, 419, convex_vertices_shape->m_planeEquations.getSize() > 0);
			match_assert(THIS_FILE, 420, convex_vertices_shape->m_rotatedVertices.getSize() > 0);
			havok_dump_data(sizeof(hkConvexVerticesShape), convex_vertices_shape);
			havok_dump_data(convex_vertices_shape->m_planeEquations.getSize() * sizeof(hkVector4), &convex_vertices_shape->m_planeEquations[0]);
			havok_dump_data(convex_vertices_shape->m_rotatedVertices.getSize() * sizeof(hkConvexVerticesShape::FourVectors), &convex_vertices_shape->m_rotatedVertices[0]);
			havok_dump_end("convex_vertices_shape");
		}
		break;

	case HK_SHAPE_CAPSULE:
		{
			hkCapsuleShape const *line_segment_shape = static_cast<hkCapsuleShape const *>(shape);

			havok_dump_begin("line_segment_shape");
			havok_dump_data(sizeof(hkCapsuleShape), line_segment_shape);
			havok_dump_end("line_segment_shape");
		}
		break;

	case HK_SHAPE_BV:
		{
			hkBvShape const *bv_shape = static_cast<hkBvShape const *>(shape);

			havok_dump_begin("bv_shape");
			havok_dump_shape(bv_shape->m_boundingVolumeShape);
			havok_dump_end("bv_shape");
		}
		break;

	default:
		match_unreachable(THIS_FILE, 459);
		break;
	}
}

static void havok_dump_construction_info(hkRigidBody const *rigid_body)
{
	match_assert(THIS_FILE, 467, rigid_body != NULL);

	hkRigidBodyCinfo construction_info;

	rigid_body->getCinfo(construction_info);
	havok_dump_data(sizeof(construction_info), &construction_info);
}

static void havok_dump_data(long size, void const *data)
{
	for (long line_offset = 0; line_offset < size; line_offset += k_havok_dump_bytes_per_line)
	{
		havok_dump_indent();

		for (long byte_index = 0; byte_index < k_havok_dump_bytes_per_line; byte_index++)
		{
			char hex[3];

			if (line_offset + byte_index >= size)
			{
				break;
			}

			long value = ((char const *)data)[line_offset + byte_index];

			hex[0] = value & 0xf;
			hex[1] = (value >> 4) & 0xf;
			hex[2] = 0;

			match_assert(THIS_FILE, 493, IN_RANGE(hex[0], 0, 15));
			match_assert(THIS_FILE, 494, IN_RANGE(hex[1], 0, 15));

			hex[0] += (hex[0] >= 10) ? 'a' - 10 : '0';
			hex[1] += (hex[1] >= 10) ? 'a' - 10 : '0';

			fprintf(g_havok_dump_globals.state_file, "%s", hex);
		}

		fprintf(g_havok_dump_globals.state_file, "%s", HAVOK_DUMP_NEW_LINE);
	}
}
