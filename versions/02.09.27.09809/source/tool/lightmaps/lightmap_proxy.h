#ifndef __LIGHTMAP_PROXY_H__
#define __LIGHTMAP_PROXY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "objects/objects.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"
#include "tool/lightmaps/nu_grid.h"

/* ---------- types */

class c_parameterized_geometry;
struct geometry_section;
class c_section_proxy;
class c_structure_proxy;
class c_photon_map;
class c_texture_atlas;
class c_texture_chart;

/* ---------- classes */

/* Something that gets a lightmap. */
class c_lightmap_proxy
{
public:
	virtual bool unknown0();
	virtual bool get_indirect_illumination(s_nu_grid_hit const *hit, real_rgb_radiance *radiance);
	virtual bool get_geometry(s_nu_grid_hit const *hit, c_lightmap_intermediate_geometry const **geometry);
	virtual bool is_unlit(s_nu_grid_hit const *hit);
	virtual bool is_culled(s_nu_grid_hit const *hit);
	virtual c_photon_map *get_photon_map(long photon_map_index);
	virtual void add_light_sample(real_vector3d const *incident_direction, real luminance, long const *vertex_indices, real const *vertex_weights);
};

struct c_texture_chart_reference
{
	c_texture_chart *m_chart;
};

/* The colors of the vertices, or the pixels, of a part of a geometry. */
struct s_section_lightmap
{
	/* for every part of the section, NULL if it has no lightmap */
	c_lightmap_vector<c_texture_chart_reference *> m_chart_references;
	c_texture_atlas *m_atlas;
};

/* A cluster of the structure. */
class c_section_proxy : public c_lightmap_proxy
{
public:
	c_section_proxy(c_structure_proxy *structure_proxy);
	~c_section_proxy();

	s_section_lightmap *m_lightmap;
	c_nu_grid *m_grid;
	c_structure_proxy *m_structure_proxy;
	c_lightmap_vector<void *> unknown10;
};

struct s_rasterized_vertex
{
	real_rgb_radiance radiance;
	byte unknown0c[12];
	real_vector3d incident_direction;

	/* in m_intermediate_vertices of the geometry */
	long vertex_index;
};

/* A section of a render model, which is lit at its vertices. */
class c_render_model_section_proxy
{
public:
	c_render_model_section_proxy()
	{
		m_lightmap = match_new("..\\..\\source\\tool\\lightmaps\\lightmap_proxy.h", 346, s_section_lightmap);
	}

	s_section_lightmap *m_lightmap;
	long m_section_index;
};

class c_structure_proxy : public c_lightmap_proxy
{
public:
	c_lightmap_vector<c_section_proxy *> m_sections;
	c_lightmap_vector<c_render_model_section_proxy *> m_render_model_sections;
	c_lightmap_vector<c_lightmap_vector<s_rasterized_vertex> *> m_render_model_section_vertices;
	c_parameterized_geometry *m_parameterized_geometry;
	c_lightmap_intermediate_geometry *m_intermediate_geometry;
	c_nu_grid *m_grid;
};

/* A piece of geometry that is in the structure more than once. */
class c_instanced_geometry_proxy : public c_lightmap_proxy
{
public:
	c_instanced_geometry_proxy();
	~c_instanced_geometry_proxy();

	long m_definition_index;
	s_section_lightmap *m_lightmap;
	real_matrix4x3 m_transform;
	c_transformed_nu_grid *m_grid_element;
	bool m_culled;
	bool m_unlit;
	bool m_per_vertex;

	/* it is in the way of the light only while there are light probes to compute */
	bool m_only_for_light_probes;
	byte unknown48[8];

	/* the light at the vertices */
	c_lightmap_block_array<s_indirect_illumination_entry> unknown50;
	c_lightmap_block_array<s_indirect_illumination_entry> unknown68;
	c_lightmap_block_array<s_indirect_illumination_entry> unknown80;
	c_lightmap_vector<long> m_cluster_indices;
	c_lightmap_vector<void *> unknowna8;
};

/* What all instances of a geometry have in common. */
struct s_instanced_geometry_definition
{
	s_instanced_geometry_definition()
	{
		m_parameterized_geometry = NULL;
		m_grid = NULL;
		m_section = NULL;
		unknown0c = false;
		m_has_per_pixel_instance = false;
	}

	c_parameterized_geometry *m_parameterized_geometry;
	geometry_section const *m_section;
	long unknown08;
	bool unknown0c;
	c_nu_grid *m_grid;
	bool m_has_per_pixel_instance;
};

/* A section of the render model of a scenery object. */
struct s_scenery_section
{
	short region_index;
	word level_of_detail_flags;
	word permutation_flags;
	short section_index;
};

class c_scenery_object_proxy : public c_lightmap_proxy
{
public:
	c_scenery_object_proxy();
	~c_scenery_object_proxy();

	s_scenery_section *find_section(long section_index);
	void set_bounds_from_geometry();

	c_object_identifier m_object_identifier;
	long m_render_model_checksum;
	c_lightmap_vector<void *> unknown10;
	real_point3d m_position;
	long m_cluster_index;
	long m_scenery_object_index;
	long m_import_info_checksum;
	long m_render_model_section_count;
	c_lightmap_vector<s_scenery_section> m_sections;
	c_lightmap_vector<s_section_lightmap *> m_lightmaps;
	c_lightmap_vector<c_lightmap_vector<s_rasterized_vertex> *> m_vertices;
	c_lightmap_vector<c_nu_grid *> m_section_grids;
	c_lightmap_intermediate_geometry *m_intermediate_geometry;
	c_nu_grid *m_grid;
	c_lightmap_block_array<s_indirect_illumination_entry> unknown84;
	c_lightmap_block_array<s_indirect_illumination_entry> unknown9c;
	c_lightmap_vector<void *> unknownb4;
};

/* Everything in the level that gets light. */
class c_world_proxy
{
public:
	c_world_proxy();
	~c_world_proxy();

	void prepare_photon_maps();
	void compute_indirect_illumination_entries();
	void prepare_rasterization();
	void rasterize();
	void finish_rasterization();
	void create_radiance_bitmaps(long bitmap_group_index);
	void write_radiance_bitmaps(long bitmap_group_index);
	void read_radiance_bitmaps(long bitmap_group_index, long *unused);
	void write_truecolor_bitmaps(long bitmap_group_index);
	void palettize();
	void write_output_bitmaps();
	void write_to_tag(long structure_lightmap_index);

	/* the section, or the structure for a triangle that belongs to none */
	c_lightmap_proxy *get_section_proxy(long section_index)
	{
		long section_count = m_structure_proxy->m_sections.size();
		c_lightmap_proxy *proxy;

		if (section_index < section_count)
		{
			proxy = (c_lightmap_proxy *)m_structure_proxy->m_sections[section_index];
		}
		else
		{
			proxy = m_structure_proxy;
		}

		return proxy;
	}

	/* sets the bits of the lights that have photons near the point */
	void find_lights_near_point(long photon_map_index, real search_distance, real_point3d const *point, unsigned long *light_bit_vector);

	c_structure_proxy *m_structure_proxy;
	byte unknown04[80];
	c_lightmap_vector<c_scenery_object_proxy *> m_scenery_objects;
	c_lightmap_vector<s_instanced_geometry_definition *> m_instanced_geometry_definitions;
	c_lightmap_vector<c_instanced_geometry_proxy *> m_instanced_geometries;
	c_lightmap_vector<void *> unknown84;

	/* of the objects that are only in the way of the light */
	c_lightmap_vector<c_nu_grid *> m_blocking_grids;
	c_lightmap_vector<c_lightmap_intermediate_geometry *> m_blocking_geometries;
};

#endif // __LIGHTMAP_PROXY_H__
