#ifndef __AI_HINT_DEFINITIONS_H__
#define __AI_HINT_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_hint_constants.h"
#include "ai/ai_reference_frame.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- forward declarations */

struct object_marker;
struct path_state;
struct pathfinding_data;
union real_argb_color;

/* ---------- types */

struct special_movement_definition
{
	dword flags;
};

/* what an actor may do to get past an obstacle */
struct special_movement
{
	dword flags;
	dword hint_type_flags;
	long jump_height_flags;
	bool jump_infinite;
	short ignore_size;
	short swipable_size;
	short leapable_size_min;
	short leapable_size_max;
	long ignored_obstacle_object_index;
};

struct hint_intersection_data
{
	long link_index;
	long environment_link_index;
	long adjacent_object_links[2];
};

struct hint_jump_data
{
	word point_index0;
	word point_index1;
	word point_index2;
	word point_index3;
	char control_flags;
	char flags;
	word destination_sector_index;
	short reference_frame0;
	short reference_frame1;
};

struct hint_climb_data
{
	word sector_index;
	word point_index;
	word normal_index;
	short mode;
};

struct hint_hoist_data
{
	word sector_index;
	word point_index0;
	word point_index1;
	word normal_index;
	short flags;
};

struct hint_breakable_data
{
	long surface_index;
	long instanced_geometry_index;
};

struct pathfinding_hint_data
{
	short type;
	short next_hint;
	union
	{
		hint_intersection_data intersection;
		hint_jump_data jump;
		hint_climb_data climb;
		hint_hoist_data hoist;
		hint_breakable_data breakable;
	};
};

struct user_hint_point
{
	ai_point3d point;
};

struct user_hint_ray
{
	ai_point3d point;
	real_vector3d vector;
};

struct user_hint_line_segment
{
	long flags;
	ai_point3d point0;
	ai_point3d point1;
};

struct user_hint_parallelogram
{
	long flags;
	ai_point3d point0;
	ai_point3d point1;
	ai_point3d point2;
	ai_point3d point3;
};

struct user_hint_polygon
{
	long flags;
	tag_block points;                             /* user_hint_point */
};

struct user_hint_well_point
{
	short type;
	ai_point3d position;
	long sector_index;
	real_euler_angles2d normal;
};

struct user_hint_well
{
	long flags;
	tag_block points;                             /* user_hint_well_point */
};

struct user_hint_flight_point
{
	real_point3d point;
};

struct user_flight_hint
{
	tag_block points;                             /* user_hint_flight_point */
};

struct user_hint_data
{
	tag_block point_geometry;                     /* user_hint_point */
	tag_block ray_geometry;                       /* user_hint_ray */
	tag_block line_segment_geometry;              /* user_hint_line_segment */
	tag_block parallelogram_geometry;             /* user_hint_parallelogram */
	tag_block polygon_geometry;                   /* user_hint_polygon */
	tag_block jump_hints;
	tag_block climb_hints;
	tag_block well_hints;                         /* user_hint_well */
	tag_block flight_hints;                       /* user_flight_hint */
};

/* ---------- prototypes */

#endif // __AI_HINT_DEFINITIONS_H__
