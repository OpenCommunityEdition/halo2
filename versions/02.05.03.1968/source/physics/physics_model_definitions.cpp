/* ---------- headers */

#include "cseries/cseries.h"
#include "physics/havok_sdk_shapes.h"
#include "physics/physics_model_definitions.h"
#include "cache/cache_files.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\physics\\physics_model_definitions.cpp"

/* ---------- types */

/* What a pointer to a shape is in a tag before it is fixed up. */
struct s_shape_reference
{
	s_shape_reference(short shape_type, short shape_index);
	s_shape_reference(hkShape const *shape);

	void assert_valid();

	union
	{
		struct
		{
			short shape_type;
			short shape_index;
		};
		hkShape const *shape;
	};
};

/* ---------- public code */

void physics_model_fixup(long physics_model_definition_index, bool vtables_only)
{
	s_physics_model_definition *physics_model = physics_model_definition_get(physics_model_definition_index);

	if (!vtables_only)
	{
		for (long rigid_body_index = 0; rigid_body_index < physics_model->rigid_bodies.count; rigid_body_index++)
		{
			s_physics_model_rigid_body *rigid_body = TAG_BLOCK_GET_ELEMENT(&physics_model->rigid_bodies, rigid_body_index, s_physics_model_rigid_body);

			rigid_body->shape = physics_model_fixup_shape_pointer(physics_model, rigid_body->shape);
		}
	}

	for (long sphere_index = 0; sphere_index < physics_model->spheres.count; sphere_index++)
	{
		s_physics_model_sphere *sphere = TAG_BLOCK_GET_ELEMENT(&physics_model->spheres, sphere_index, s_physics_model_sphere);

		if (vtables_only)
		{
			new (&sphere->sphere_shape) hkSphereShape(true);
			new (&sphere->transform_shape) hkTransformShape(true);
		}
		else
		{
			new (&sphere->sphere_shape) hkSphereShape(true, sphere);
			new (&sphere->transform_shape) hkTransformShape(true, NULL, &sphere->sphere_shape);
		}
	}

	for (long pill_index = 0; pill_index < physics_model->pills.count; pill_index++)
	{
		s_physics_model_pill *pill = TAG_BLOCK_GET_ELEMENT(&physics_model->pills, pill_index, s_physics_model_pill);

		if (vtables_only)
		{
			new (&pill->pill_shape) hkLineSegmentShape(true);
		}
		else
		{
			new (&pill->pill_shape) hkLineSegmentShape(true, pill);
		}
	}

	for (long box_index = 0; box_index < physics_model->boxes.count; box_index++)
	{
		s_physics_model_box *box = TAG_BLOCK_GET_ELEMENT(&physics_model->boxes, box_index, s_physics_model_box);

		if (vtables_only)
		{
			new (&box->box_shape) hkBoxShape(true);
			new (&box->transform_shape) hkTransformShape(true);
		}
		else
		{
			new (&box->box_shape) hkBoxShape(true, box);
			new (&box->transform_shape) hkTransformShape(true, NULL, &box->box_shape);
		}
	}

	for (long triangle_index = 0; triangle_index < physics_model->triangles.count; triangle_index++)
	{
		s_physics_model_triangle *triangle = TAG_BLOCK_GET_ELEMENT(&physics_model->triangles, triangle_index, s_physics_model_triangle);

		if (vtables_only)
		{
			new (&triangle->triangle_shape) hkTriangleShape(true);
		}
		else
		{
			new (&triangle->triangle_shape) hkTriangleShape(true, triangle);
		}
	}

	{
		long polyhedron_index;
		long vertices_index = 0;
		long planes_index = 0;

		for (polyhedron_index = 0; polyhedron_index < physics_model->polyhedra.count; polyhedron_index++)
		{
			s_physics_model_polyhedron *polyhedron = TAG_BLOCK_GET_ELEMENT(&physics_model->polyhedra, polyhedron_index, s_physics_model_polyhedron);
			hkConvexVerticesShape *polyhedron_shape = &polyhedron->polyhedron_shape;

			if (vtables_only)
			{
				new (polyhedron_shape) hkConvexVerticesShape(true);
			}
			else
			{
				bool uses_internal_storage = polyhedron_shape->m_rotatedVertices.usesInternalStorage();
				hkConvexVerticesShape::FourVectors *vertices = uses_internal_storage ? polyhedron_shape->m_rotatedVertices.getInternalStorage() : TAG_BLOCK_GET_ELEMENT(&physics_model->polyhedron_vertices, vertices_index, hkConvexVerticesShape::FourVectors);
				hkVector4 *planes = TAG_BLOCK_GET_ELEMENT(&physics_model->polyhedron_planes, planes_index, hkVector4);

				new (polyhedron_shape) hkConvexVerticesShape(true, polyhedron, vertices, planes);

				vertices_index += uses_internal_storage ? 0 : polyhedron_shape->m_rotatedVertices.getSize();
				planes_index += polyhedron_shape->m_planeEquations.getSize();
			}
		}

		if (!vtables_only)
		{
			match_assert(THIS_FILE, 812, vertices_index==physics_model->polyhedron_vertices.count);
			match_assert(THIS_FILE, 813, planes_index==physics_model->polyhedron_planes.count);
		}
	}

	{
		long list_index;
		long shapes_index = 0;

		for (list_index = 0; list_index < physics_model->lists.count; list_index++)
		{
			hkListShape *list_shape = TAG_BLOCK_GET_ELEMENT(&physics_model->lists, list_index, hkListShape);

			if (vtables_only)
			{
				new (list_shape) hkListShape(true);
			}
			else
			{
				bool uses_internal_storage = list_shape->m_childShapes.usesInternalStorage();
				hkShape **shapes = uses_internal_storage ? list_shape->m_childShapes.getInternalStorage() : TAG_BLOCK_GET_ELEMENT(&physics_model->list_shapes, shapes_index, hkShape *);

				new (list_shape) hkListShape(true, NULL, shapes);

				for (long child_shape_index = 0; child_shape_index < list_shape->getNumChildShapes(); child_shape_index++)
				{
					shapes[child_shape_index] = physics_model_fixup_shape_pointer(physics_model, shapes[child_shape_index]);
				}

				shapes_index += uses_internal_storage ? 0 : list_shape->m_childShapes.getSize();
			}
		}

		if (!vtables_only)
		{
			match_assert(THIS_FILE, 851, shapes_index==physics_model->list_shapes.count);
		}
	}

	{
		long mopp_index;
		long mopp_code_offset = 0;

		for (mopp_index = 0; mopp_index < physics_model->mopps.count; mopp_index++)
		{
			hkMoppBvTreeShape *mopp_shape = TAG_BLOCK_GET_ELEMENT(&physics_model->mopps, mopp_index, hkMoppBvTreeShape);

			if (vtables_only)
			{
				new (mopp_shape) hkMoppBvTreeShape(true);
			}
			else
			{
				hkShapeCollection *shape_collection = TAG_BLOCK_GET_ELEMENT(&physics_model->lists, shape_index_from_pointer(mopp_shape->getShapeCollection()), hkListShape);
				hkMoppCode *mopp_code = TAG_DATA_GET_POINTER(&physics_model->mopp_codes, mopp_code_offset * sizeof(hkMoppCode), sizeof(hkMoppCode), hkMoppCode);

				new (mopp_shape) hkMoppBvTreeShape(true, NULL, shape_collection, mopp_code);

				mopp_code_offset += align_address(mopp_code->getSize(), 4);
			}
		}

		if (!vtables_only)
		{
			match_assert(THIS_FILE, 884, mopp_code_offset==physics_model->mopp_codes.size);
		}
	}
}

hkShape *physics_model_fixup_shape_pointer(s_physics_model_definition const *physics_model, hkShape const *shape)
{
	short shape_type = shape_type_from_pointer(shape);
	short shape_index = shape_index_from_pointer(shape);

	return physics_model_get_shape_from_type_and_index(physics_model, shape_type, shape_index);
}

hkShape *physics_model_get_shape_from_type_and_index(s_physics_model_definition const *physics_model, short shape_type, short shape_index)
{
	hkShape *shape = NULL;

	match_assert(THIS_FILE, 910, shape_type>=0 && shape_type<k_physics_shape_type_count);

	switch (shape_type)
	{
	case _physics_shape_type_sphere:
		shape = &TAG_BLOCK_GET_ELEMENT(&physics_model->spheres, shape_index, s_physics_model_sphere)->transform_shape;
		break;
	case _physics_shape_type_pill:
		shape = &TAG_BLOCK_GET_ELEMENT(&physics_model->pills, shape_index, s_physics_model_pill)->pill_shape;
		break;
	case _physics_shape_type_box:
		shape = &TAG_BLOCK_GET_ELEMENT(&physics_model->boxes, shape_index, s_physics_model_box)->transform_shape;
		break;
	case _physics_shape_type_triangle:
		shape = &TAG_BLOCK_GET_ELEMENT(&physics_model->triangles, shape_index, s_physics_model_triangle)->triangle_shape;
		break;
	case _physics_shape_type_polyhedron:
		shape = &TAG_BLOCK_GET_ELEMENT(&physics_model->polyhedra, shape_index, s_physics_model_polyhedron)->polyhedron_shape;
		break;
	case _physics_shape_type_list:
		shape = TAG_BLOCK_GET_ELEMENT(&physics_model->lists, shape_index, hkListShape);
		break;
	case _physics_shape_type_mopp:
		shape = TAG_BLOCK_GET_ELEMENT(&physics_model->mopps, shape_index, hkMoppBvTreeShape);
		break;
	}

	match_assert(THIS_FILE, 923, shape!=NULL);

	return shape;
}

hkShape const *shape_pointer_from_type_and_index(short shape_type, short shape_index)
{
	return s_shape_reference(shape_type, shape_index).shape;
}

inline s_shape_reference::s_shape_reference(short shape_type, short shape_index)
{
	this->shape_type = shape_type;
	this->shape_index = shape_index;

	assert_valid();
}

inline void s_shape_reference::assert_valid()
{
	match_assert(THIS_FILE, 936, shape_type>=0 && shape_type<k_physics_shape_type_count);
	match_assert(THIS_FILE, 936, shape_index>=0 && shape_index<k_maximum_shapes_per_physics_model);
}

short shape_type_from_pointer(hkShape const *shape)
{
	return s_shape_reference(shape).shape_type;
}

inline s_shape_reference::s_shape_reference(hkShape const *shape)
{
	this->shape = shape;

	assert_valid();
}

short shape_index_from_pointer(hkShape const *shape)
{
	return s_shape_reference(shape).shape_index;
}
