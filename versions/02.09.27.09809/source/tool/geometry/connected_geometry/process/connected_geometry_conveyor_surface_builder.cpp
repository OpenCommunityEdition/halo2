/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/progress.h"
#include "math/real_math.h"
#include "tool/geometry/connected_geometry/connected_geometry.h"
#include "tool/geometry/connected_geometry/process/connected_geometry_conveyor_surface_builder.h"

/* ---------- constants */

#define THIS_FILE ".\\geometry\\connected_geometry\\process\\connected_geometry_conveyor_surface_builder.cpp"

/* ---------- code */

connected_conveyor_surface_builder::connected_conveyor_surface_builder(connected_geometry *geometry)
{
	this->geometry = geometry;
	match_assert(THIS_FILE, 19, geometry);
}

connected_conveyor_surface_builder::~connected_conveyor_surface_builder(void)
{
}

/* A conveyor moves along the axes of its texture: every direction of them gets a material of its own. */
bool connected_conveyor_surface_builder::build(void)
{
	match_assert(THIS_FILE, 29, TEST_BIT(geometry->status_flags, _connected_geometry_status_built_geometry_bit));
	match_assert(THIS_FILE, 30, TEST_BIT(geometry->status_flags, _connected_geometry_status_built_planes_bit));
	match_assert(THIS_FILE, 31, !TEST_BIT(geometry->status_flags, _connected_geometry_status_built_conveyor_surfaces_bit));

	if (geometry->triangles.count > 0)
	{
		array_template<array_template<long> > new_material_indices;

		new_material_indices.resize(geometry->materials.count);
		for (long triangle_index = 0; triangle_index < geometry->triangles.count; triangle_index++)
		{
			connected_triangle *triangle = geometry->triangles.get_element(triangle_index);

			if (TEST_FLAG(geometry->materials.get_element(triangle->material_index)->flags, _connected_material_collision_conveyor_bit))
			{
				connected_vertex *vertex0 = geometry->vertices.get_element(triangle->vertex_indices[0]);
				connected_vertex *vertex1 = geometry->vertices.get_element(triangle->vertex_indices[1]);
				connected_vertex *vertex2 = geometry->vertices.get_element(triangle->vertex_indices[2]);
				connected_point *point0 = geometry->points.get_element(vertex0->point_index);
				connected_point *point1 = geometry->points.get_element(vertex1->point_index);
				connected_point *point2 = geometry->points.get_element(vertex2->point_index);
				real_vector2d texcoord_edge1;
				real_vector2d texcoord_edge2;
				real_vector3d edge1;
				real_vector3d edge2;
				real_vector3d conveyor_u;
				real_vector3d conveyor_v;
				real determinant;
				array_template<long> *indices;
				long new_material_index = NONE;

				vector_from_points2d(&vertex0->texcoords[0], &vertex1->texcoords[0], &texcoord_edge1);
				vector_from_points2d(&vertex0->texcoords[0], &vertex2->texcoords[0], &texcoord_edge2);
				vector_from_points3d(&point0->position, &point1->position, &edge1);
				vector_from_points3d(&point0->position, &point2->position, &edge2);
				determinant = cross_product2d(&texcoord_edge1, &texcoord_edge2);
				if (!(fabs(determinant) < 0.0001f))
				{
					real scale = 1.0f / determinant;

					conveyor_u.i = (texcoord_edge2.j * edge1.i - texcoord_edge1.j * edge2.i) * scale;
					conveyor_v.i = (texcoord_edge1.i * edge2.i - texcoord_edge2.i * edge1.i) * scale;
					conveyor_u.j = (texcoord_edge2.j * edge1.j - texcoord_edge1.j * edge2.j) * scale;
					conveyor_v.j = (texcoord_edge1.i * edge2.j - texcoord_edge2.i * edge1.j) * scale;
					conveyor_u.k = (texcoord_edge2.j * edge1.k - texcoord_edge1.j * edge2.k) * scale;
					conveyor_v.k = (texcoord_edge1.i * edge2.k - texcoord_edge2.i * edge1.k) * scale;
				}
				else
				{
					error(_error_silent, "### WARNING conveyor triangle using material %s isn't mapped nicely (if at all?)", geometry->materials.get_element(triangle->material_index)->name);
					conveyor_u = *global_zero_vector3d;
					conveyor_v = *global_zero_vector3d;
				}

				indices = new_material_indices.get_element(triangle->material_index);
				for (long index = 0; index < indices->count; index++)
				{
					long material_index = *indices->get_element(index);
					connected_material *material = geometry->materials.get_element(material_index);

					if (fabs(material->conveyor_u.i - conveyor_u.i) < 0.001f &&
						fabs(material->conveyor_u.j - conveyor_u.j) < 0.001f &&
						fabs(material->conveyor_u.k - conveyor_u.k) < 0.001f &&
						fabs(material->conveyor_v.i - conveyor_v.i) < 0.001f &&
						fabs(material->conveyor_v.j - conveyor_v.j) < 0.001f &&
						fabs(material->conveyor_v.k - conveyor_v.k) < 0.001f)
					{
						new_material_index = material_index;
						break;
					}
				}

				if (new_material_index == NONE)
				{
					connected_material *new_material;
					connected_material *material;

					new_material_index = geometry->materials.new_element_index();
					new_material = geometry->materials.get_element(new_material_index);
					material = geometry->materials.get_element(triangle->material_index);
					geometry->copy_material_data(new_material, material);
					new_material->breakable_surface_index = material->breakable_surface_index;
					new_material->conveyor_u = conveyor_u;
					new_material->conveyor_v = conveyor_v;
					indices->new_element() = new_material_index;
				}
				triangle->material_index = new_material_index;
			}
		}

		progress_new("reassigning vertex material indices");
		for (long vertex_index = 0; vertex_index < geometry->vertices.count; vertex_index++)
		{
			connected_vertex *vertex = geometry->vertices.get_element(vertex_index);

			progress_update(vertex_index, geometry->vertices.count);
			vertex->material_index = geometry->compute_vertex_material_index(vertex_index);
		}
		progress_done();
	}

	SET_FLAG(geometry->status_flags, _connected_geometry_status_built_conveyor_surfaces_bit, true);

	return true;
}
