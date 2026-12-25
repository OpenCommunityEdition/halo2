#ifndef __AI_REFERENCE_FRAME_H__
#define __AI_REFERENCE_FRAME_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	k_maximum_reference_frames_per_map = 100
};

/* ---------- forward declarations */

struct collision_bsp;
struct pathfinding_data;

/* ---------- types */

/* a point in the space of the object that carries it */
struct ai_point3d
{
	real_point3d point;
	short reference_frame;
	short bsp_index;
};

struct ai_reference_frame
{
	long object_index;
	byte unknown4[0x2];
	short node_index;
	byte unknown8[0x2];
	char projection_axis;
	bool projection_sign;
	byte unknownC[0x4];
};

/* ---------- prototypes */

/* ---------- globals */

extern ai_reference_frame *g_ai_reference_frame_data;

#endif // __AI_REFERENCE_FRAME_H__
