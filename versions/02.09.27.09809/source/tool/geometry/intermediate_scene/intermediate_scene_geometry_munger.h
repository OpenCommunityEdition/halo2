#ifndef __INTERMEDIATE_SCENE_GEOMETRY_MUNGER_H__
#define __INTERMEDIATE_SCENE_GEOMETRY_MUNGER_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "memory/array.h"

/* ---------- types */

class intermediate_geometry;
class intermediate_scene;

/* Adds objects of a scene to an intermediate geometry. */
class intermediate_scene_geometry_munger
{
public:
	intermediate_scene_geometry_munger(intermediate_scene const *scene, intermediate_geometry *geometry);

	long add_node(real_orientation const *orientation, char const *name, long parent_node_index);
	long add_object_node(long object_index, char const *name, long parent_node_index);
	void add_marker(long object_index, char const *name, long node_index);
	void add_instance(long object_index, char const *name);
	bool add_object(long object_index, char const *name, long node_index, bool unknown);

	intermediate_scene const *scene;
	intermediate_geometry *geometry;
	array_template<long> unknown8;
	array_template<long> unknown14;
};

#endif // __INTERMEDIATE_SCENE_GEOMETRY_MUNGER_H__
