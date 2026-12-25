#ifndef __LIGHTMAP_PROXY_H__
#define __LIGHTMAP_PROXY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"
#include "tool/lightmaps/nu_grid.h"

/* ---------- types */

class c_parameterized_geometry;
class c_section_proxy;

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
	virtual void select_photon_map(long photon_map_index);
	virtual void unknown6();
};

class c_structure_proxy : public c_lightmap_proxy
{
public:
	c_lightmap_vector<c_section_proxy *> m_sections;
	c_lightmap_vector<void *> unknown14;
	c_lightmap_vector<void *> unknown24;
	c_parameterized_geometry *m_parameterized_geometry;
	c_lightmap_intermediate_geometry *m_intermediate_geometry;
	c_nu_grid *m_grid;
};

/* An object of the level that gets light. */
class c_scenery_object_proxy : public c_lightmap_proxy
{
public:
	byte unknown04[60];
	c_nu_grid_element *m_grid_element;
	byte unknown44[3];

	/* it is in the way of the light only while there are light probes to compute */
	bool m_only_for_light_probes;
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
	c_lightmap_vector<void *> unknown54;
	c_lightmap_vector<void *> unknown64;
	c_lightmap_vector<c_scenery_object_proxy *> m_scenery_objects;
	c_lightmap_vector<void *> unknown84;
	c_lightmap_vector<void *> unknown94;
	c_lightmap_vector<void *> unknowna4;
};

#endif // __LIGHTMAP_PROXY_H__
