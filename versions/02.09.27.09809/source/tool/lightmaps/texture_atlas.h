#ifndef __TEXTURE_ATLAS_H__
#define __TEXTURE_ATLAS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"

/* ---------- types */

class c_parameterized_geometry;
class c_texture_atlas;

struct s_texture_chart_vertex
{
	real_point2d point;
	long parameterized_vertex_index;
};

/* ---------- classes */

class c_texture_chart_triangle
{
public:
	c_texture_chart_triangle()
	{
		m_neighbor_indices[0] = NONE;
		m_neighbor_indices[1] = NONE;
		m_neighbor_indices[2] = NONE;
	}

	long m_parameterized_triangle_index;
	long m_strip_index;
	long m_section_solid_triangle_index;
	long unknown0c;
	long m_vertex_indices[k_vertices_per_triangle_count];
	long m_neighbor_indices[k_vertices_per_triangle_count];

	/* texture_atlas.cpp fills these in */
	byte unknown28[48];
};

/* The triangles of a part of a section on the texture. */
class c_texture_chart
{
public:
	void build();

	c_lightmap_block_array<long> unknown00;
	c_lightmap_block_array<s_texture_chart_vertex> m_vertices;
	c_lightmap_block_array<c_texture_chart_triangle> m_triangles;
	c_texture_atlas *m_atlas;
	long m_material_index;
	c_parameterized_geometry *m_parameterized_geometry;

	/* for every triangle of the parameterized geometry */
	c_lightmap_vector<long> m_parameterized_triangle_triangle_indices;
};

/* The charts of a section. */
class c_texture_atlas
{
public:
	c_texture_atlas()
	{
		m_section_index = NONE;
		m_parameterized_geometry = NULL;
	}

	c_lightmap_vector<c_texture_chart *> m_charts;
	byte unknown10[8];
	c_parameterized_geometry *m_parameterized_geometry;
	long m_object_index;
	long m_section_index;
	byte unknown24[8];
};

#endif // __TEXTURE_ATLAS_H__
