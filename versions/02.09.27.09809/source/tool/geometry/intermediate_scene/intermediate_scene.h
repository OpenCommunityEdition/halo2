#ifndef __INTERMEDIATE_SCENE_H__
#define __INTERMEDIATE_SCENE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "memory/array.h"

/* ---------- constants */

/* intermediate_object.type; 1, 2 and 3 are asserted by intermediate_scene.cpp as sphere, box and capsule */
enum
{
	_intermediate_object_type_node = 0,
	_intermediate_object_type_sphere,
	_intermediate_object_type_box,
	_intermediate_object_type_capsule,
	_intermediate_object_type_mesh
};

/* ---------- types */

struct s_file_reference;

/* What several objects of a scene can share. */
struct intermediate_object_definition
{
	long type;
	char xref_path[256];
};

struct intermediate_object
{
	char name[256];
	long type;
	long unknown104;
	long definition_index;
	long parent_object_index;
	array_template<long> child_object_indices;
	byte unknown11C[36];
	real_orientation orientation;                 /* relative to the parent */
	byte unknown160[32];
	real_orientation scene_orientation;
};

/* Only what other files use so far; the members of the class are not written yet. */
class intermediate_scene
{
public:
	intermediate_scene();
	~intermediate_scene();

	bool parse(s_file_reference const *file);
	void connect_objects();
	intermediate_object_definition const *get_definition(long definition_index) const;
	intermediate_object const *get_object(long object_index) const;
	long get_definition_count() const;
	long get_object_count() const;

private:
	byte unknown[1148];                           /* ten arrays, after the version and four strings */
};

#endif // __INTERMEDIATE_SCENE_H__
