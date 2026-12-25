#ifndef __COLLISION_BSP_DEFINITIONS_H__
#define __COLLISION_BSP_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_VERTICES_PER_COLLISION_SURFACE = 8,
	MAXIMUM_EDGES_PER_COLLISION_SURFACE = 8
};

/* collision_leaf.flags */
enum
{
	_collision_leaf_contains_two_sided_bit = 0,

	NUMBER_OF_COLLISION_LEAF_FLAGS
};

/* collision_surface.flags */
enum
{
	_collision_surface_two_sided_bit = 0,
	_collision_surface_invisible_bit,
	_collision_surface_climbable_bit,
	_collision_surface_breakable_bit,
	_collision_surface_invalid_bit,
	_collision_surface_conveyor_bit,

	NUMBER_OF_COLLISION_SURFACE_FLAGS
};

/* ---------- types */

struct bsp3d
{
	tag_block nodes;
	tag_block planes;
};

/* The highest bit of a child marks a leaf, and NONE is outside of the bsp. */
struct small_bsp3d_node
{
	short plane_index;
	word pad;
	short child_indices[2];
};

struct large_bsp3d_node
{
	long plane_index;
	long child_indices[2];
};

struct bsp2d
{
	tag_block nodes;
};

struct small_bsp2d_node
{
	real_plane2d plane;
	short child_indices[2];
};

struct large_bsp2d_node
{
	real_plane2d plane;
	long child_indices[2];
};

struct collision_bsp
{
	struct bsp3d bsp3d;
	tag_block leaves;
	tag_block bsp2d_references;
	struct bsp2d bsp2d;
	tag_block surfaces;
	tag_block edges;
	tag_block vertices;
};

struct collision_leaf
{
	byte flags;
	byte bsp2d_reference_count;
	word first_bsp2d_reference_index;
};

struct bsp2d_reference
{
	short plane_designator;
	short root_index;
};

struct collision_surface
{
	short plane_designator;
	word first_edge_index;
	byte flags;
	byte breakable_surface_index;
	short material_index;
};

struct collision_edge
{
	word vertex_indices[2];
	word edge_indices[2];
	short surface_indices[2];
	long unknown_0C;
};

struct collision_vertex
{
	real_point3d point;
	word first_edge_index;
	short sink;
};

#endif // __COLLISION_BSP_DEFINITIONS_H__
