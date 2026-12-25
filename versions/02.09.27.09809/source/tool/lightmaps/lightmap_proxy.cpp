/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cseries/progress.h"
#include "cseries/track_memory.h"
#include "geometry/geometry_block.h"
#include "geometry/geometry_definitions_new.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "structures/structures.h"
#include "scenario/scenario.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"
#include "tool/lightmaps/lightmap_proxy.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/NEUQUANT.h"
#include "tool/lightmaps/nu_grid.h"
#include "tool/lightmaps/parametrized_geometry.h"
#include "tool/lightmaps/photon_map.h"
#include "tool/lightmaps/texture_atlas.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

#define THIS_FILE ".\\lightmaps\\lightmap_proxy.cpp"

enum
{
	k_maximum_section_palettes = 32,
	k_colors_per_palette = 256,
	k_expected_photon_count = 500000,
	k_radiance_bitmap_dimension = 512,
	k_incident_lights_per_bitmap = k_radiance_bitmap_dimension * k_radiance_bitmap_dimension * sizeof(unsigned long) / sizeof(s_vertex_incident_light),
	k_radiances_per_bitmap = k_radiance_bitmap_dimension * k_radiance_bitmap_dimension * sizeof(unsigned long) / sizeof(s_vertex_radiance),
	k_maximum_clusters_near_object = 512
};

/* how far a point is moved away from its surface, so that the surface is not in its way */
static real const k_surface_offset = 0.001f;

static real const k_bucket_cluster_radius = 4.0f;

/* ---------- structures */

/* A vertex of the section becomes more than one if it is on the texture more than once. */
struct vertex_lookup_datum
{
	long chart_index;
	long subchart_index;
	long parameterized_vertex_index;
	long vertex_index;
};

/* An element of structure_lightmap_geometry_bucket.raw_vertices. */
struct lightmap_bucket_vertex
{
	real_rgb_color color;
	real_vector3d incident_direction;
};

/* ---------- prototypes */

/* lightmaps.cpp: false if the point is inside of something */
bool lightmap_point_is_valid(real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal);
void radiance_to_output_color(real_rgb_radiance const *radiance, real_linear_rgb_color *color);

static void copy_section_without_lightmap(geometry_section_info const *source_info, lightmap_geometry_section *section, geometry_section const *source_section, structure_lightmap_render_info *render_info, short additional_vertex_count);
static real get_maximum_error_increase(c_lightmap_vector<real> const *errors, c_lightmap_vector<real> const *original_errors);
static void share_incident_light(c_lightmap_intermediate_geometry const *geometry, c_vertex_incident_lights *incident_lights, unsigned long *visited_vertices, long vertex_index, long pass);
static void share_incident_lights(c_lightmap_intermediate_geometry const *geometry, c_vertex_incident_lights *incident_lights);
static void fill_invalid_geometry_vertices(c_lightmap_intermediate_geometry const *geometry, c_vertex_radiances *radiances, c_vertex_incident_lights *incident_lights);
static void compute_vertex_radiance(c_lightmap_proxy *proxy, c_lightmap_intermediate_geometry const *geometry, long material_index, real_point3d const *point, real_vector3d const *normal, long const *vertex_indices, real const *weights, real_rgb_radiance *radiance);

/* ---------- code */

void s_vertex_incident_light::add(real_vector3d const *incident_direction, real scale)
{
	real_vector3d vector = *incident_direction;
	real magnitude = normalize3d(&vector);

	direction.i += vector.i * scale;
	direction.j += vector.j * scale;
	direction.k += vector.k * scale;
	luminance += magnitude * scale;
	weight += scale;
}

void s_vertex_radiance::add(s_vertex_radiance const *other)
{
	if (weight > -1.0f && weight > _real_epsilon || other->weight > -1.0f)
	{
		if (weight > -1.0f)
		{
			if (other->weight > -1.0f)
			{
				radiance.red += other->radiance.red;
				radiance.green += other->radiance.green;
				radiance.blue += other->radiance.blue;
				weight += other->weight;
			}
		}
		else
		{
			*this = *other;
		}
	}
	else
	{
		radiance.red = 1.0f;
		radiance.green = 1.0f;
		radiance.blue = 1.0f;
		weight = -1.0f;
	}
}

void s_vertex_radiance::get_output_color(real_rgb_color *color) const
{
	if (weight > _real_epsilon && weight > -1.0f)
	{
		real scale = 1.0f / weight;
		real_rgb_radiance mean;
		real_linear_rgb_color linear_color;

		mean.red = scale * radiance.red;
		mean.green = scale * radiance.green;
		mean.blue = scale * radiance.blue;
		radiance_to_output_color(&mean, &linear_color);
		color_regamma(&linear_color, color);
		color->red = PIN(color->red, 0.0f, 1.0f);
		color->green = PIN(color->green, 0.0f, 1.0f);
		color->blue = PIN(color->blue, 0.0f, 1.0f);
	}
	else
	{
		color->red = color->green = color->blue = 0.0f;
	}
}

static void copy_section_without_lightmap(geometry_section_info const *source_info, lightmap_geometry_section *section, geometry_section const *source_section, structure_lightmap_render_info *render_info, short additional_vertex_count)
{
	geometry_section *destination_section;
	geometry_section *source = (geometry_section *)source_section;

	tag_block_resize(&section->section_data, 1);
	destination_section = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, geometry_section);
	render_info->bitmap_index = NONE;
	render_info->palette_index = NONE;

	section->section_info.total_vertex_count = source_info->total_vertex_count + additional_vertex_count;
	section->section_info.total_triangle_count = source_info->total_triangle_count;
	section->section_info.total_part_count = source_info->total_part_count;
	section->section_info.shadow_casting_triangle_count = source_info->shadow_casting_triangle_count;
	section->section_info.shadow_casting_part_count = source_info->shadow_casting_part_count;
	section->section_info.opaque_point_count = source_info->opaque_point_count;
	section->section_info.opaque_vertex_count = source_info->opaque_vertex_count;
	section->section_info.opaque_part_count = source_info->opaque_part_count;
	section->section_info.opaque_maximum_nodes_per_vertex = source_info->opaque_maximum_nodes_per_vertex;
	section->section_info.transparent_maximum_nodes_per_vertex = source_info->transparent_maximum_nodes_per_vertex;
	section->section_info.shadow_casting_rigid_triangle_count = source_info->shadow_casting_rigid_triangle_count;
	section->section_info.geometry_classification = source_info->geometry_classification;
	section->section_info.geometry_compression_flags = source_info->geometry_compression_flags;
	tag_block_delete_all_elements(&section->section_info.compression_info);
	tag_block_move(&section->section_info.compression_info, (tag_block *)&source_info->compression_info);
	section->section_info.hardware_node_count = source_info->hardware_node_count;
	section->section_info.node_map_size = source_info->node_map_size;
	section->section_info.software_plane_count = source_info->software_plane_count;
	section->section_info.total_subpart_count = source_info->total_subpart_count;
	section->section_info.section_lighting_flags = source_info->section_lighting_flags;

	tag_block_delete_all_elements(&destination_section->parts);
	tag_block_move(&destination_section->parts, &source->parts);
	tag_block_delete_all_elements(&destination_section->subparts);
	tag_block_move(&destination_section->subparts, &source->subparts);
	tag_block_delete_all_elements(&destination_section->visibility_bounds);
	tag_block_move(&destination_section->visibility_bounds, &source->visibility_bounds);
	tag_block_delete_all_elements(&destination_section->raw_vertices);
	tag_block_move(&destination_section->raw_vertices, &source->raw_vertices);
	tag_block_delete_all_elements(&destination_section->indices);
	tag_block_move(&destination_section->indices, &source->indices);
	tag_block_delete_all_elements(&destination_section->mopp_reorder_table);
	tag_block_move(&destination_section->mopp_reorder_table, &source->mopp_reorder_table);
	tag_block_delete_all_elements(&destination_section->vertex_buffers);
	tag_block_move(&destination_section->vertex_buffers, &source->vertex_buffers);
	tag_data_free(&destination_section->visibility_mopp_code);
	reassign_tag_data_and_memory(&destination_section->visibility_mopp_code, &source->visibility_mopp_code);
}

bool c_section_proxy::unknown0(long unused0, long unused1)
{
	return m_structure_proxy->unknown0(unused0, unused1);
}

bool c_section_proxy::get_indirect_illumination(s_nu_grid_hit const *hit, real_rgb_radiance *radiance)
{
	return m_structure_proxy->get_indirect_illumination(hit, radiance);
}

bool c_section_proxy::get_geometry(s_nu_grid_hit const *hit, c_lightmap_intermediate_geometry const **geometry)
{
	return m_structure_proxy->get_geometry(hit, geometry);
}

bool c_section_proxy::is_unlit(s_nu_grid_hit const *hit)
{
	return m_structure_proxy->is_unlit(hit);
}

bool c_section_proxy::is_culled(s_nu_grid_hit const *hit)
{
	return m_structure_proxy->is_culled(hit);
}

void c_section_proxy::add_light_sample(real_vector3d const *incident_direction, real luminance, long const *vertex_indices, real const *weights)
{
	m_structure_proxy->add_light_sample(incident_direction, luminance, vertex_indices, weights);
}

bool c_structure_proxy::get_indirect_illumination(s_nu_grid_hit const *hit, real_rgb_radiance *radiance)
{
	if (m_parameterized_geometry)
	{
		m_parameterized_geometry->m_intermediate_geometry->get_indirect_illumination(&m_indirect_illumination_entries, hit->triangle_index, hit->u, hit->v, (long)global_identity4x3, radiance);
	}
	else
	{
		m_intermediate_geometry->get_indirect_illumination(&m_indirect_illumination_entries, hit->triangle_index, hit->u, hit->v, (long)global_identity4x3, radiance);
	}

	return true;
}

bool c_structure_proxy::get_geometry(s_nu_grid_hit const *hit, c_lightmap_intermediate_geometry const **geometry)
{
	if (m_parameterized_geometry)
	{
		*geometry = m_parameterized_geometry->m_intermediate_geometry;
	}
	else
	{
		*geometry = m_intermediate_geometry;
	}

	return true;
}

bool c_structure_proxy::is_unlit(s_nu_grid_hit const *hit)
{
	if (m_parameterized_geometry)
	{
		return m_parameterized_geometry->m_intermediate_geometry->m_mesh_triangles[hit->triangle_index].test_flag(c_lightmap_mesh_triangle::_unlit_bit);
	}
	else
	{
		return m_intermediate_geometry->m_mesh_triangles[hit->triangle_index].test_flag(c_lightmap_mesh_triangle::_unlit_bit);
	}
}

bool c_structure_proxy::is_culled(s_nu_grid_hit const *hit)
{
	if (m_parameterized_geometry)
	{
		return m_parameterized_geometry->m_intermediate_geometry->m_mesh_triangles[hit->triangle_index].test_flag(c_lightmap_mesh_triangle::_culled_bit);
	}
	else
	{
		return m_intermediate_geometry->m_mesh_triangles[hit->triangle_index].test_flag(c_lightmap_mesh_triangle::_culled_bit);
	}
}

bool c_instanced_geometry_proxy::is_unlit(s_nu_grid_hit const *hit)
{
	return m_unlit;
}

bool c_instanced_geometry_proxy::is_culled(s_nu_grid_hit const *hit)
{
	return m_culled;
}

bool c_scenery_object_proxy::get_indirect_illumination(s_nu_grid_hit const *hit, real_rgb_radiance *radiance)
{
	m_intermediate_geometry->get_indirect_illumination(&m_indirect_illumination_entries, hit->triangle_index, hit->u, hit->v, (long)global_identity4x3, radiance);

	return true;
}

bool c_scenery_object_proxy::get_geometry(s_nu_grid_hit const *hit, c_lightmap_intermediate_geometry const **geometry)
{
	*geometry = m_intermediate_geometry;

	return true;
}

bool c_scenery_object_proxy::is_unlit(s_nu_grid_hit const *hit)
{
	return lightmap_cluster_is_unlit(m_cluster_index);
}

bool c_scenery_object_proxy::is_culled(s_nu_grid_hit const *hit)
{
	return lightmap_cluster_is_culled(m_cluster_index);
}

void c_world_proxy::compute_indirect_illumination_entries()
{
	long scenery_object_count;
	long instance_count;
	char description[100];

	m_structure_proxy->get_intermediate_geometry()->compute_indirect_illumination_entries(NULL, &m_structure_proxy->m_indirect_illumination_entries, global_identity4x3, "structure", false);

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object;

		sprintf(description, "object %d of %d", scenery_object_index, scenery_object_count);
		scenery_object = m_scenery_objects[scenery_object_index];
		if (scenery_object)
		{
			bool culled = lightmap_cluster_is_culled(scenery_object->m_cluster_index);

			scenery_object->m_intermediate_geometry->compute_indirect_illumination_entries(scenery_object, &scenery_object->m_indirect_illumination_entries, global_identity4x3, description, culled);
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance;

		sprintf(description, "poop %d of %d", instance_index, instance_count);
		instance = m_instanced_geometries[instance_index];
		if (instance && instance->m_lightmap)
		{
			s_instanced_geometry_definition *definition = m_instanced_geometry_definitions[instance->m_definition_index];

			if (definition)
			{
				definition->m_parameterized_geometry->m_intermediate_geometry->compute_indirect_illumination_entries(instance, &instance->m_indirect_illumination_entries, &instance->m_transform, description, instance->m_culled);
			}
		}
	}
}

void c_world_proxy::create_radiance_bitmaps(long bitmap_group_index)
{
	long section_count = m_structure_proxy->m_sections.size();
	long chart_index = 0;
	long instance_count;
	long incident_light_count;
	long radiance_count = 0;
	long scenery_object_count;
	long bitmap_count;

	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			long reference_count = section->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = section->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->create_radiance_bitmap(bitmap_group_index, chart_index);
					chart_index++;
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && !instance->m_per_vertex)
		{
			long reference_count = instance->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = instance->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->create_radiance_bitmap(bitmap_group_index, chart_index);
					chart_index++;
				}
			}
		}
	}

	incident_light_count = m_structure_proxy->m_incident_lights.size();
	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		if (m_scenery_objects[scenery_object_index])
		{
			incident_light_count += m_scenery_objects[scenery_object_index]->m_incident_lights.size();
		}
	}
	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap)
		{
			incident_light_count += instance->m_incident_lights.size();
		}
	}

	bitmap_count = incident_light_count / k_incident_lights_per_bitmap + 1;
	for (long bitmap_index = 0; bitmap_index < bitmap_count; bitmap_index++)
	{
		if (bitmap_group_add_bitmap_without_pixels(bitmap_group_get(bitmap_group_index), k_radiance_bitmap_dimension, k_radiance_bitmap_dimension, 1, 0, _bitmap_format_x8r8g8b8, 0) == NONE)
		{
			printf("ERROR: lightmapper ran out of memory!  you sick bastard!\n");
			exit(-1);
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap && instance->m_per_vertex)
		{
			radiance_count += instance->m_vertex_radiances.size();
		}
	}

	bitmap_count = radiance_count / k_radiances_per_bitmap + 1;
	for (long bitmap_index = 0; bitmap_index < bitmap_count; bitmap_index++)
	{
		if (bitmap_group_add_bitmap_without_pixels(bitmap_group_get(bitmap_group_index), k_radiance_bitmap_dimension, k_radiance_bitmap_dimension, 1, 0, _bitmap_format_a8r8g8b8, 0) == NONE)
		{
			printf("ERROR: lightmapper ran out of memory!  you sick bastard!\n");
			exit(-1);
		}
	}
}

void c_world_proxy::write_truecolor_bitmaps(long bitmap_group_index)
{
	long section_count = m_structure_proxy->m_sections.size();
	long render_model_section_count;
	long instance_count;

	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			c_texture_atlas *atlas = section->m_lightmap->m_atlas;

			atlas->analyze_subcharts(true);
			atlas->pack(true);
			atlas->m_bitmap_index = atlas->rasterize(bitmap_group_index);
		}
	}

	render_model_section_count = m_structure_proxy->m_render_model_sections.size();
	for (long section_index = 0; section_index < render_model_section_count; section_index++)
	{
		c_render_model_section_proxy *section = m_structure_proxy->m_render_model_sections[section_index];

		if (section)
		{
			c_texture_atlas *atlas = section->m_lightmap->m_atlas;

			atlas->analyze_subcharts(true);
			atlas->pack(true);
			atlas->m_bitmap_index = atlas->rasterize(bitmap_group_index);
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap && instance->m_lightmap->m_atlas && !instance->m_per_vertex)
		{
			c_texture_atlas *atlas = instance->m_lightmap->m_atlas;

			atlas->analyze_subcharts(false);
			atlas->pack(true);
			atlas->m_bitmap_index = atlas->rasterize(bitmap_group_index);
		}
	}
}

void c_world_proxy::find_lights_near_point(long photon_map_index, real search_distance, real_point3d const *point, unsigned long *light_bit_vector)
{
	long section_count = m_structure_proxy->m_sections.size();
	long instance_count;
	long scenery_object_count;

	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			c_photon_map *photon_map = section->get_photon_map(photon_map_index);

			if (sphere_intersects_rectangle3d(point, search_distance, photon_map->get_bounds()))
			{
				photon_map->find_lights_near_point(search_distance, point, light_bit_vector);
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance)
		{
			c_photon_map *photon_map = instance->get_photon_map(photon_map_index);

			if (sphere_intersects_rectangle3d(point, search_distance, photon_map->get_bounds()))
			{
				photon_map->find_lights_near_point(search_distance, point, light_bit_vector);
			}
		}
	}

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object = m_scenery_objects[scenery_object_index];

		if (scenery_object)
		{
			c_photon_map *photon_map = scenery_object->get_photon_map(photon_map_index);

			if (sphere_intersects_rectangle3d(point, search_distance, photon_map->get_bounds()))
			{
				photon_map->find_lights_near_point(search_distance, point, light_bit_vector);
			}
		}
	}
}

bool c_section_palette::has_cluster(c_lightmap_vector<long> const *cluster_indices) const
{
	long count = cluster_indices->size();
	bool result = false;

	for (long index = 0; index < count; index++)
	{
		long cluster_count = m_cluster_indices.size();

		for (long cluster_num = 0; cluster_num < cluster_count; cluster_num++)
		{
			if (m_cluster_indices[cluster_num] == (*cluster_indices)[index])
			{
				result = true;
				break;
			}
		}
	}

	return result;
}

s_scenery_section *c_scenery_object_proxy::find_section(long section_index)
{
	long section_count = m_sections.size();
	s_scenery_section *result = NULL;

	for (long section_num = 0; section_num < section_count; section_num++)
	{
		if (m_sections[section_num].section_index == (short)section_index)
		{
			result = &m_sections[section_num];
			break;
		}
	}

	return result;
}

/* set_active(true) takes a grid out of the way of the rays. */
void c_scenery_object_proxy::activate_default_grids()
{
	long section_count = m_sections.size();

	for (long section_num = 0; section_num < section_count; section_num++)
	{
		s_scenery_section const *section = &m_sections[section_num];
		bool visible = false;

		if (TEST_FLAG(section->level_of_detail_flags, 5))
		{
			visible = TEST_FLAG(section->permutation_flags, 0);
		}
		if (m_section_grids[section_num])
		{
			m_section_grids[section_num]->set_active(!visible);
		}
	}
}

void c_scenery_object_proxy::activate_section_grids(long section_num)
{
	s_scenery_section const *section = &m_sections[section_num];
	long section_count = m_sections.size();

	activate_default_grids();
	m_section_grids[section_num]->set_active(false);
	for (long other_section_num = 0; other_section_num < section_count; other_section_num++)
	{
		if (other_section_num != section_num && m_sections[other_section_num].region_index == section->region_index)
		{
			m_section_grids[other_section_num]->set_active(true);
		}
	}
}

structure_lightmap_scenery_object_info c_scenery_object_proxy::write_to_tag(structure_lightmap_bucket_reference *bucket_reference)
{
	long render_model_section_count = m_render_model_section_count;
	long section_count = m_sections.size();
	structure_lightmap_scenery_object_info info;

	if (!tag_block_resize(&bucket_reference->section_offsets, render_model_section_count))
	{
		match_vassert(THIS_FILE, 3596, false, "c_scenario_object_proxy::write_to_tag - tag_block_resize failed");
	}
	for (long section_index = 0; section_index < render_model_section_count; section_index++)
	{
		*TAG_BLOCK_GET_ELEMENT(&bucket_reference->section_offsets, section_index, short) = NONE;
	}
	for (long section_num = 0; section_num < section_count; section_num++)
	{
		short *section_offset = TAG_BLOCK_GET_ELEMENT(&bucket_reference->section_offsets, m_sections[section_num].section_index, short);
		s_scenery_section_bucket_reference const *reference = m_bucket_references[section_num];

		if (reference)
		{
			bucket_reference->bucket_index = (word)reference->bucket_index;
			*section_offset = (short)reference->first_vertex_index;
		}
		else
		{
			*section_offset = NONE;
		}
	}
	info.object_identifier = m_object_identifier;
	info.render_model_checksum = m_render_model_checksum;

	return info;
}

void c_world_proxy::prepare_photon_maps()
{
	long photon_map_count = m_structure_proxy->m_photon_maps.size();
	long section_count;
	long instance_count;
	long scenery_object_count;

	for (long photon_map_index = 0; photon_map_index < photon_map_count; photon_map_index++)
	{
		m_structure_proxy->m_photon_maps[photon_map_index]->balance();
	}

	section_count = m_structure_proxy->m_sections.size();
	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			photon_map_count = section->m_photon_maps.size();
			for (long photon_map_index = 0; photon_map_index < photon_map_count; photon_map_index++)
			{
				if (section->m_photon_maps[photon_map_index])
				{
					section->m_photon_maps[photon_map_index]->balance();
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance)
		{
			photon_map_count = instance->m_photon_maps.size();
			for (long photon_map_index = 0; photon_map_index < photon_map_count; photon_map_index++)
			{
				if (instance->m_photon_maps[photon_map_index])
				{
					instance->m_photon_maps[photon_map_index]->balance();
				}
			}
		}
	}

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object = m_scenery_objects[scenery_object_index];

		if (scenery_object)
		{
			photon_map_count = scenery_object->m_photon_maps.size();
			for (long photon_map_index = 0; photon_map_index < photon_map_count; photon_map_index++)
			{
				if (scenery_object->m_photon_maps[photon_map_index])
				{
					scenery_object->m_photon_maps[photon_map_index]->balance();
				}
			}
		}
	}
}

bool c_instanced_geometry_proxy::get_indirect_illumination(s_nu_grid_hit const *hit, real_rgb_radiance *radiance)
{
	if (m_culled)
	{
		radiance->red = radiance->green = radiance->blue = 0.0f;
	}
	else
	{
		s_instanced_geometry_definition const *definition = global_lightmap_control.world_proxy->m_instanced_geometry_definitions[m_definition_index];

		if (definition)
		{
			definition->m_parameterized_geometry->m_intermediate_geometry->get_indirect_illumination(&m_indirect_illumination_entries, hit->triangle_index, hit->u, hit->v, (long)&m_transform, radiance);
		}
	}

	return true;
}

bool c_instanced_geometry_proxy::get_geometry(s_nu_grid_hit const *hit, c_lightmap_intermediate_geometry const **geometry)
{
	s_instanced_geometry_definition const *definition = global_lightmap_control.world_proxy->m_instanced_geometry_definitions[m_definition_index];
	bool result = false;

	if (definition)
	{
		*geometry = definition->m_parameterized_geometry->m_intermediate_geometry;
		result = true;
	}

	return result;
}

/* How much worse the errors of the atlases of a palette have become. */
static real get_maximum_error_increase(c_lightmap_vector<real> const *errors, c_lightmap_vector<real> const *original_errors)
{
	long count = MIN(errors->size(), original_errors->size());
	real maximum_increase = 0.0f;

	for (long index = 0; index < count; index++)
	{
		real increase = (*errors)[index] - (*original_errors)[index];

		maximum_increase = MAX(maximum_increase, increase);
	}

	return maximum_increase;
}

void c_world_proxy::read_radiance_bitmaps(long bitmap_group_index, long *next_bitmap_index)
{
	long section_count = m_structure_proxy->m_sections.size();
	long instance_count;
	long scenery_object_count;
	bitmap_group *group;
	bitmap_data *current_bitmap;
	long bitmap_index;
	long remaining_count;
	s_vertex_incident_light const *incident_light;
	s_vertex_radiance const *radiance;
	long incident_light_count;

	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			long reference_count = section->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = section->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->read_in_radiance_bitmaps(bitmap_group_index, next_bitmap_index);
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && !instance->m_per_vertex)
		{
			long reference_count = instance->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = instance->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->read_in_radiance_bitmaps(bitmap_group_index, next_bitmap_index);
				}
			}
		}
	}

	group = bitmap_group_get(bitmap_group_index);
	bitmap_index = *next_bitmap_index;
	current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
	bitmap_index++;
	incident_light = (s_vertex_incident_light const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
	remaining_count = k_incident_lights_per_bitmap;

	incident_light_count = m_structure_proxy->m_incident_lights.size();
	for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
	{
		m_structure_proxy->m_incident_lights[vertex_index] = *incident_light++;
		if (--remaining_count == 0)
		{
			current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
			incident_light = (s_vertex_incident_light const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
			remaining_count = k_incident_lights_per_bitmap;
			bitmap_index++;
		}
	}

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object = m_scenery_objects[scenery_object_index];

		if (scenery_object)
		{
			incident_light_count = scenery_object->m_incident_lights.size();
			for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
			{
				scenery_object->m_incident_lights[vertex_index] = *incident_light++;
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					incident_light = (s_vertex_incident_light const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_incident_lights_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap)
		{
			incident_light_count = instance->m_incident_lights.size();
			for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
			{
				instance->m_incident_lights[vertex_index] = *incident_light++;
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					incident_light = (s_vertex_incident_light const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_incident_lights_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}

	*next_bitmap_index = bitmap_index;
	group = bitmap_group_get(bitmap_group_index);
	bitmap_index = *next_bitmap_index;
	current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
	bitmap_index++;
	radiance = (s_vertex_radiance const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
	remaining_count = k_radiances_per_bitmap;
	if (current_bitmap->format != _bitmap_format_a8r8g8b8)
	{
		current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
		radiance = (s_vertex_radiance const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
		remaining_count = k_radiances_per_bitmap;
		bitmap_index++;
		match_assert(THIS_FILE, 757, current_bitmap->format==_bitmap_format_a8r8g8b8);
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap && instance->m_per_vertex)
		{
			/* there are as many as directions */
			long radiance_count = instance->m_incident_lights.size();

			for (long vertex_index = 0; vertex_index < radiance_count; vertex_index++)
			{
				instance->m_vertex_radiances[vertex_index] = *radiance++;
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					radiance = (s_vertex_radiance const *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_radiances_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}
}

void c_world_proxy::write_radiance_bitmaps(long bitmap_group_index)
{
	long section_count = m_structure_proxy->m_sections.size();
	long instance_count;
	long scenery_object_count;
	bitmap_group *group;
	bitmap_data *current_bitmap;
	long bitmap_index = 0;
	long remaining_count;
	s_vertex_incident_light *incident_light;
	s_vertex_radiance *radiance;
	long incident_light_count;

	for (long section_index = 0; section_index < section_count; section_index++)
	{
		c_section_proxy *section = m_structure_proxy->m_sections[section_index];

		if (section)
		{
			long reference_count = section->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = section->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->write_out_radiance_bitmap(bitmap_group_index, bitmap_index);
					bitmap_index++;
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && !instance->m_per_vertex)
		{
			long reference_count = instance->m_lightmap->m_chart_references.size();

			for (long reference_index = 0; reference_index < reference_count; reference_index++)
			{
				c_texture_chart_reference *reference = instance->m_lightmap->m_chart_references[reference_index];

				if (reference)
				{
					reference->m_chart->write_out_radiance_bitmap(bitmap_group_index, bitmap_index);
					bitmap_index++;
				}
			}
		}
	}

	group = bitmap_group_get(bitmap_group_index);
	current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
	bitmap_index++;
	incident_light = (s_vertex_incident_light *)bitmap_2d_address(current_bitmap, 0, 0, 0);
	remaining_count = k_incident_lights_per_bitmap;

	incident_light_count = m_structure_proxy->m_incident_lights.size();
	for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
	{
		*incident_light++ = m_structure_proxy->m_incident_lights[vertex_index];
		if (--remaining_count == 0)
		{
			current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
			incident_light = (s_vertex_incident_light *)bitmap_2d_address(current_bitmap, 0, 0, 0);
			remaining_count = k_incident_lights_per_bitmap;
			bitmap_index++;
		}
	}

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object = m_scenery_objects[scenery_object_index];

		if (scenery_object)
		{
			incident_light_count = scenery_object->m_incident_lights.size();
			for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
			{
				*incident_light++ = scenery_object->m_incident_lights[vertex_index];
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					incident_light = (s_vertex_incident_light *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_incident_lights_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap)
		{
			incident_light_count = instance->m_incident_lights.size();
			for (long vertex_index = 0; vertex_index < incident_light_count; vertex_index++)
			{
				*incident_light++ = instance->m_incident_lights[vertex_index];
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					incident_light = (s_vertex_incident_light *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_incident_lights_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}

	group = bitmap_group_get(bitmap_group_index);
	current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
	radiance = (s_vertex_radiance *)bitmap_2d_address(current_bitmap, 0, 0, 0);
	remaining_count = k_radiances_per_bitmap;
	if (current_bitmap->format != _bitmap_format_a8r8g8b8)
	{
		current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
		radiance = (s_vertex_radiance *)bitmap_2d_address(current_bitmap, 0, 0, 0);
		remaining_count = k_radiances_per_bitmap;
		bitmap_index++;
		match_assert(THIS_FILE, 1153, current_bitmap->format==_bitmap_format_a8r8g8b8);
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance = m_instanced_geometries[instance_index];

		if (instance && instance->m_lightmap && instance->m_per_vertex)
		{
			long radiance_count = instance->m_vertex_radiances.size();

			for (long vertex_index = 0; vertex_index < radiance_count; vertex_index++)
			{
				*radiance++ = instance->m_vertex_radiances[vertex_index];
				if (--remaining_count == 0)
				{
					current_bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data);
					radiance = (s_vertex_radiance *)bitmap_2d_address(current_bitmap, 0, 0, 0);
					remaining_count = k_radiances_per_bitmap;
					bitmap_index++;
				}
			}
		}
	}
}

void c_structure_proxy::add_light_sample(real_vector3d const *incident_direction, real luminance, long const *vertex_indices, real const *weights)
{
	for (long index = 0; index < k_vertices_per_triangle_count; index++)
	{
		if (vertex_indices[index] != NONE && weights[index] > _real_epsilon)
		{
			m_incident_lights[vertex_indices[index]].add(incident_direction, luminance * weights[index]);
		}
	}
}

void c_instanced_geometry_proxy::add_light_sample(real_vector3d const *incident_direction, real luminance, long const *vertex_indices, real const *weights)
{
	for (long index = 0; index < k_vertices_per_triangle_count; index++)
	{
		if (vertex_indices[index] != NONE && weights[index] > _real_epsilon)
		{
			m_incident_lights[vertex_indices[index]].add(incident_direction, luminance * weights[index]);
		}
	}
}

/* The light at a point, for the vertices that it belongs to. Foliage gets light from its other side, too. */
static void compute_vertex_radiance(c_lightmap_proxy *proxy, c_lightmap_intermediate_geometry const *geometry, long material_index, real_point3d const *point, real_vector3d const *normal, long const *vertex_indices, real const *weights, real_rgb_radiance *radiance)
{
	real_point3d offset_point;
	real_vector3d incident_direction;
	real_xyz_radiance xyz_radiance;

	point_from_line3d(point, normal, k_surface_offset, &offset_point);
	compute_light_value(NONE, &offset_point, normal, normal, radiance, 1, &incident_direction);
	rgb_radiance_to_xyz(radiance, &xyz_radiance);
	if (global_lightmap_control.current_proxy)
	{
		proxy->add_light_sample(&incident_direction, xyz_radiance.y, vertex_indices, weights);
	}
	if (material_index != NONE)
	{
		c_lightmap_material const *material = &geometry->m_materials[material_index];

		if (material->m_foliage_scale > 0.0f)
		{
			real_vector3d back_normal;
			real_rgb_radiance back_radiance;

			negate_vector3d(normal, &back_normal);
			point_from_line3d(point, &back_normal, k_surface_offset, &offset_point);
			compute_light_value(NONE, &offset_point, &back_normal, &back_normal, &back_radiance, 1, &incident_direction);
			radiance->red = (1.0f - material->m_foliage_scale) * radiance->red + back_radiance.red * material->m_foliage_scale;
			radiance->green = (1.0f - material->m_foliage_scale) * radiance->green + back_radiance.green * material->m_foliage_scale;
			radiance->blue = (1.0f - material->m_foliage_scale) * radiance->blue + back_radiance.blue * material->m_foliage_scale;
		}
	}
}

/* The slaves share the work: every one takes the points whose number fits. */
void c_instanced_geometry_proxy::rasterize_vertices(long *vertex_counter)
{
	c_lightmap_intermediate_geometry const *geometry = global_lightmap_control.world_proxy->m_instanced_geometry_definitions[m_definition_index]->m_parameterized_geometry->m_intermediate_geometry;
	long cluster_count = m_cluster_indices.size();
	bool unlit = true;
	long vertex_count;

	for (long cluster_num = 0; cluster_num < cluster_count; cluster_num++)
	{
		if (!lightmap_cluster_is_unlit(m_cluster_indices[cluster_num]))
		{
			unlit = false;
			break;
		}
	}

	vertex_count = geometry->m_intermediate_vertices.size();
	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		c_lightmap_intermediate_vertex const *intermediate_vertex = &geometry->m_intermediate_vertices[vertex_index];
		c_lightmap_mesh_vertex const *vertex = &geometry->m_vertices[vertex_index];
		real_point3d position;
		real_vector3d normal;

		matrix4x3_transform_point(&m_transform, &vertex->m_position, &position);
		matrix4x3_transform_normal(&m_transform, &vertex->m_normal, &normal);
		normalize3d(&normal);
		if (!unlit)
		{
			++*vertex_counter;
			if (global_lightmap_control.role != _lightmap_role_slave || *vertex_counter % global_lightmap_control.slave_count == global_lightmap_control.slave_index)
			{
				real_point3d point;

				point_from_line3d(&position, &normal, k_surface_offset, &point);
				if (lightmap_point_is_valid(&point, &normal, &normal))
				{
					long vertex_indices[k_vertices_per_triangle_count] = { vertex_index, NONE, NONE };
					real weights[k_vertices_per_triangle_count] = { 1.0f, 0.0f, 0.0f };
					real_rgb_radiance radiance;

					compute_vertex_radiance(this, geometry, intermediate_vertex->m_material_index, &position, &normal, vertex_indices, weights, &radiance);
					m_vertex_radiances[vertex_index].add(&radiance, 1.0f);
				}
				else
				{
					real_rgb_radiance white = { 1.0f, 1.0f, 1.0f };

					m_vertex_radiances[vertex_index].add(&white, -1.0f);
				}
			}
		}
	}

	/* the middle of every edge counts for both of its vertices */
	if (!unlit)
	{
		long edge_count = geometry->m_edges.size();

		for (long edge_index = 0; edge_index < edge_count; edge_index++)
		{
			++*vertex_counter;
			if (global_lightmap_control.role != _lightmap_role_slave || *vertex_counter % global_lightmap_control.slave_count == global_lightmap_control.slave_index)
			{
				c_lightmap_intermediate_edge const *edge = &geometry->m_edges[edge_index];
				c_lightmap_intermediate_vertex const *intermediate_vertex = &geometry->m_intermediate_vertices[edge->m_vertex_indices[0]];
				c_lightmap_mesh_vertex const *vertex0 = &geometry->m_vertices[edge->m_vertex_indices[0]];
				c_lightmap_mesh_vertex const *vertex1 = &geometry->m_vertices[edge->m_vertex_indices[1]];
				real_point3d position;
				real_vector3d normal;
				real_point3d point;

				midpoint3d(&vertex0->m_position, &vertex1->m_position, &position);
				add_vectors3d(&vertex0->m_normal, &vertex1->m_normal, &normal);
				scale_vector3d(&normal, 0.5f, &normal);
				matrix4x3_transform_point(&m_transform, &position, &position);
				matrix4x3_transform_normal(&m_transform, &normal, &normal);
				normalize3d(&normal);
				point_from_line3d(&position, &normal, k_surface_offset, &point);
				if (lightmap_point_is_valid(&point, &normal, &normal))
				{
					long vertex_indices[k_vertices_per_triangle_count] = { edge->m_vertex_indices[0], edge->m_vertex_indices[1], NONE };
					real weights[k_vertices_per_triangle_count] = { 0.5f, 0.5f, 0.0f };
					real_rgb_radiance radiance;

					compute_vertex_radiance(this, geometry, intermediate_vertex->m_material_index, &position, &normal, vertex_indices, weights, &radiance);
					if (!m_vertex_radiances[edge->m_vertex_indices[0]].is_valid())
					{
						m_vertex_radiances[edge->m_vertex_indices[0]].clear();
					}
					m_vertex_radiances[edge->m_vertex_indices[0]].add(&radiance, 0.5f);
					if (!m_vertex_radiances[edge->m_vertex_indices[1]].is_valid())
					{
						m_vertex_radiances[edge->m_vertex_indices[1]].clear();
					}
					m_vertex_radiances[edge->m_vertex_indices[1]].add(&radiance, 0.5f);
				}
			}
		}
	}
}

void c_scenery_object_proxy::add_light_sample(real_vector3d const *incident_direction, real luminance, long const *vertex_indices, real const *weights)
{
	for (long index = 0; index < k_vertices_per_triangle_count; index++)
	{
		if (vertex_indices[index] != NONE && weights[index] > _real_epsilon)
		{
			m_incident_lights[vertex_indices[index]].add(incident_direction, luminance * weights[index]);
		}
	}
}

/* The first pass gives a vertex the light of all vertices that are the same, the second gives it back to them. */
static void share_incident_light(c_lightmap_intermediate_geometry const *geometry, c_vertex_incident_lights *incident_lights, unsigned long *visited_vertices, long vertex_index, long pass)
{
	long edge_count = geometry->m_edges.size();

	if (!BIT_VECTOR_TEST_FLAG(visited_vertices, vertex_index))
	{
		BIT_VECTOR_SET_FLAG(visited_vertices, vertex_index, true);
		for (long edge_index = 0; edge_index < edge_count; edge_index++)
		{
			c_lightmap_intermediate_edge const *edge = &geometry->m_edges[edge_index];

			if (edge->m_shared_edge_index != NONE)
			{
				for (long side_index = 0; side_index < k_vertices_per_edge_count; side_index++)
				{
					if (!BIT_VECTOR_TEST_FLAG(visited_vertices, edge->m_vertex_indices[side_index]))
					{
						if (pass == 0)
						{
							if (geometry->vertices_match(edge->m_vertex_indices[side_index], vertex_index))
							{
								(*incident_lights)[vertex_index].add(&(*incident_lights)[edge->m_vertex_indices[side_index]]);
								BIT_VECTOR_SET_FLAG(visited_vertices, edge->m_vertex_indices[side_index], true);
							}
						}
						else if (pass == 1)
						{
							if (geometry->vertices_match(edge->m_vertex_indices[side_index], vertex_index))
							{
								(*incident_lights)[edge->m_vertex_indices[side_index]] = (*incident_lights)[vertex_index];
								BIT_VECTOR_SET_FLAG(visited_vertices, edge->m_vertex_indices[side_index], true);
							}
						}
					}
				}
			}
		}
	}
}

/* A vertex that is inside of something gets the light of the nearest vertex of its triangles that is not. */
static void fill_invalid_geometry_vertices(c_lightmap_intermediate_geometry const *geometry, c_vertex_radiances *radiances, c_vertex_incident_lights *incident_lights)
{
	unsigned long valid_vertices[BIT_VECTOR_SIZE_IN_LONGS(MAXIMUM_VERTICES_PER_GEOMETRY_SECTION + 1)];
	real nearest_distances_squared[MAXIMUM_VERTICES_PER_GEOMETRY_SECTION];
	long nearest_vertex_indices[MAXIMUM_VERTICES_PER_GEOMETRY_SECTION];
	long vertex_count = geometry->m_intermediate_vertices.size();
	long triangle_count;

	csmemset(valid_vertices, 0, sizeof(valid_vertices));
	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		nearest_distances_squared[vertex_index] = 1000000.0f;
		nearest_vertex_indices[vertex_index] = NONE;
	}
	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		if ((*radiances)[vertex_index].is_valid())
		{
			BIT_VECTOR_SET_FLAG(valid_vertices, vertex_index, true);
		}
	}

	triangle_count = geometry->m_triangles.size();
	for (long triangle_index = 0; triangle_index < triangle_count; triangle_index++)
	{
		c_lightmap_mesh_triangle const *triangle = &geometry->m_mesh_triangles[triangle_index];

		for (long corner_index = 0; corner_index < k_vertices_per_triangle_count; corner_index++)
		{
			long vertex_index = triangle->m_vertex_indices[corner_index];

			if (!BIT_VECTOR_TEST_FLAG(valid_vertices, vertex_index))
			{
				for (long other_corner_index = 0; other_corner_index < k_vertices_per_triangle_count; other_corner_index++)
				{
					long other_vertex_index = triangle->m_vertex_indices[other_corner_index];

					if (other_corner_index != corner_index && BIT_VECTOR_TEST_FLAG(valid_vertices, other_vertex_index))
					{
						real distance_squared = distance_squared3d(&geometry->m_vertices[vertex_index].m_position, &geometry->m_vertices[other_vertex_index].m_position);

						if (distance_squared < nearest_distances_squared[vertex_index])
						{
							nearest_distances_squared[vertex_index] = distance_squared;
							nearest_vertex_indices[vertex_index] = other_vertex_index;
						}
					}
				}
			}
		}
	}

	for (long vertex_index = 0; vertex_index < vertex_count; vertex_index++)
	{
		if (!BIT_VECTOR_TEST_FLAG(valid_vertices, vertex_index) && nearest_vertex_indices[vertex_index] != NONE)
		{
			long nearest_vertex_index = nearest_vertex_indices[vertex_index];

			(*radiances)[vertex_index].clear();
			(*radiances)[vertex_index].add(&(*radiances)[nearest_vertex_index]);
			(*incident_lights)[vertex_index] = s_vertex_incident_light();
			(*incident_lights)[vertex_index].add(&(*incident_lights)[nearest_vertex_index]);
		}
	}
}

void c_world_proxy::fill_invalid_vertices()
{
	long instance_count = m_instanced_geometries.size();
	char description[100];

	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance;

		sprintf(description, "poop %d of %d", instance_index, instance_count);
		instance = m_instanced_geometries[instance_index];
		if (instance && instance->m_lightmap && instance->m_per_vertex)
		{
			fill_invalid_geometry_vertices(m_instanced_geometry_definitions[instance->m_definition_index]->m_parameterized_geometry->m_intermediate_geometry, &instance->m_vertex_radiances, &instance->m_incident_lights);
		}
	}
}

static void share_incident_lights(c_lightmap_intermediate_geometry const *geometry, c_vertex_incident_lights *incident_lights)
{
	c_lightmap_vector<unsigned long> visited_vertices;
	long edge_count = geometry->m_edges.size();

	visited_vertices.resize(BIT_VECTOR_SIZE_IN_LONGS(geometry->m_intermediate_vertices.size()), 0);
	for (long pass = 0; pass < 2; pass++)
	{
		csmemset(&visited_vertices[0], 0, BIT_VECTOR_SIZE_IN_BYTES(geometry->m_intermediate_vertices.size()));
		for (long edge_index = 0; edge_index < edge_count; edge_index++)
		{
			if (geometry->m_edges[edge_index].m_shared_edge_index != NONE)
			{
				share_incident_light(geometry, incident_lights, &visited_vertices[0], geometry->m_edges[edge_index].m_vertex_indices[0], pass);
				share_incident_light(geometry, incident_lights, &visited_vertices[0], geometry->m_edges[edge_index].m_vertex_indices[1], pass);
			}
		}
	}
}

void c_world_proxy::finish_rasterization()
{
	long scenery_object_count;
	long instance_count;
	char description[100];

	share_incident_lights(m_structure_proxy->get_intermediate_geometry(), &m_structure_proxy->m_incident_lights);

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object;

		sprintf(description, "object %d of %d", scenery_object_index, scenery_object_count);
		scenery_object = m_scenery_objects[scenery_object_index];
		if (scenery_object)
		{
			share_incident_lights(scenery_object->m_intermediate_geometry, &scenery_object->m_incident_lights);
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance;

		sprintf(description, "poop %d of %d", instance_index, instance_count);
		instance = m_instanced_geometries[instance_index];
		if (instance && instance->m_lightmap)
		{
			share_incident_lights(m_instanced_geometry_definitions[instance->m_definition_index]->m_parameterized_geometry->m_intermediate_geometry, &instance->m_incident_lights);
		}
	}
}

void c_world_proxy::prepare_rasterization()
{
	long scenery_object_count;
	long instance_count;
	char description[100];

	m_structure_proxy->m_incident_lights.resize(m_structure_proxy->get_intermediate_geometry()->m_intermediate_vertices.size(), s_vertex_incident_light());

	scenery_object_count = m_scenery_objects.size();
	for (long scenery_object_index = 0; scenery_object_index < scenery_object_count; scenery_object_index++)
	{
		c_scenery_object_proxy *scenery_object;

		sprintf(description, "object %d of %d", scenery_object_index, scenery_object_count);
		scenery_object = m_scenery_objects[scenery_object_index];
		if (scenery_object)
		{
			scenery_object->m_incident_lights.resize(scenery_object->m_intermediate_geometry->m_intermediate_vertices.size(), s_vertex_incident_light());
		}
	}

	instance_count = m_instanced_geometries.size();
	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instance;

		sprintf(description, "poop %d of %d", instance_index, instance_count);
		instance = m_instanced_geometries[instance_index];
		if (instance && instance->m_lightmap)
		{
			s_instanced_geometry_definition const *definition = m_instanced_geometry_definitions[instance->m_definition_index];

			instance->m_incident_lights.resize(definition->m_parameterized_geometry->m_intermediate_geometry->m_intermediate_vertices.size(), s_vertex_incident_light());
			if (instance->m_per_vertex)
			{
				instance->m_vertex_radiances.resize(definition->m_parameterized_geometry->m_intermediate_geometry->m_intermediate_vertices.size(), s_vertex_radiance());
			}
		}
	}
}

c_photon_map *c_section_proxy::get_photon_map(long photon_map_index)
{
	while ((unsigned long)photon_map_index >= m_photon_maps.size())
	{
		m_photon_maps.push_back(NULL);
	}
	if (!m_photon_maps[photon_map_index])
	{
		m_photon_maps[photon_map_index] = match_new(THIS_FILE, 3691, c_photon_map)(k_expected_photon_count);
	}

	return m_photon_maps[photon_map_index];
}

c_photon_map *c_structure_proxy::get_photon_map(long photon_map_index)
{
	while ((unsigned long)photon_map_index >= m_photon_maps.size())
	{
		m_photon_maps.push_back(NULL);
	}
	if (!m_photon_maps[photon_map_index])
	{
		m_photon_maps[photon_map_index] = match_new(THIS_FILE, 4065, c_photon_map)(k_expected_photon_count);
	}

	return m_photon_maps[photon_map_index];
}

c_photon_map *c_instanced_geometry_proxy::get_photon_map(long photon_map_index)
{
	while ((unsigned long)photon_map_index >= m_photon_maps.size())
	{
		m_photon_maps.push_back(NULL);
	}
	if (!m_photon_maps[photon_map_index])
	{
		m_photon_maps[photon_map_index] = match_new(THIS_FILE, 4164, c_photon_map)(k_expected_photon_count);
	}

	return m_photon_maps[photon_map_index];
}

c_photon_map *c_scenery_object_proxy::get_photon_map(long photon_map_index)
{
	while ((unsigned long)photon_map_index >= m_photon_maps.size())
	{
		m_photon_maps.push_back(NULL);
	}
	if (!m_photon_maps[photon_map_index])
	{
		m_photon_maps[photon_map_index] = match_new(THIS_FILE, 4468, c_photon_map)(k_expected_photon_count);
	}

	return m_photon_maps[photon_map_index];
}
