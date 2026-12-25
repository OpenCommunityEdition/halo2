#ifndef __HAVOK_UTILITIES_H__
#define __HAVOK_UTILITIES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/materials.h"
#include "math/real_math.h"
#include "physics/havok_math.h"

/* ---------- constants */

#define HAVOK_UTILITIES_H "..\\..\\source\\physics\\havok_utilities.h"

enum
{
	k_maximum_havok_user_data_index = 16
};

/* ---------- macros */

/* The user data of a shape is a pointer to its s_physics_model_primitive, or a small index. */
#define HAVOK_USER_DATA_IS_INDEX(user_data) IN_RANGE(user_data, 1, k_maximum_havok_user_data_index)

/* ---------- forward declarations */

class hkAabb;
class hkAabbPhantom;
class hkMatrix3;
class hkMoppCode;
class hkQuaternion;
class hkRigidBody;
class hkShape;
class hkTransform;
class hkVector4;
struct tag_data;

/* ---------- types */

struct s_havok_ray_test
{
	real_point3d start_point;
	real_vector3d vector;
	real t;
	real_vector3d collision_normal;
};

/* The result for one sphere of the phantom shape of a vehicle. */
struct s_havok_sphere_test
{
	bool hit;
	real distance;
	s_global_material_index global_material_type;
	real_point3d collision_point;
	real_vector3d collision_normal;
	long havok_component_index;
	long rigid_body_index;
	bool is_moving_surface;
	real_vector3d moving_surface_velocity;
};

/* ---------- classes */

/* node_index can be NONE, for the rigid bodies that are in object space. */
class c_runtime_node_to_physics_model_rigid_body_index_mapping
{
public:
	struct s_node_to_rigid_body_mapping
	{
		char rigid_body_indices[64];
		long rigid_body_count;
	};

	c_runtime_node_to_physics_model_rigid_body_index_mapping(long object_index, bool include_all_permutations);

	long get_node_count() const
	{
		match_assert(HAVOK_UTILITIES_H, 217, IN_RANGE(m_node_count, 0, static_cast<long>(NUMBEROF(m_node_to_rigid_body_mapping))));

		return m_node_count;
	}

	long get_rigid_body_count(long node_index) const
	{
		match_assert(HAVOK_UTILITIES_H, 225, node_index==NONE||IN_RANGE(node_index, 0, get_node_count()-1));

		return node_index == NONE ? m_object_space_node_to_rigid_body_mapping.rigid_body_count : m_node_to_rigid_body_mapping[node_index].rigid_body_count;
	}

	long get_rigid_body_index(long node_index, long node_rigid_body_index) const
	{
		match_assert(HAVOK_UTILITIES_H, 234, IN_RANGE(node_rigid_body_index, 0, get_rigid_body_count(node_index)));

		return node_index == NONE ? m_object_space_node_to_rigid_body_mapping.rigid_body_indices[node_rigid_body_index] : m_node_to_rigid_body_mapping[node_index].rigid_body_indices[node_rigid_body_index];
	}

private:
	long m_node_count;
	s_node_to_rigid_body_mapping m_node_to_rigid_body_mapping[256];
	s_node_to_rigid_body_mapping m_object_space_node_to_rigid_body_mapping;
};

class c_runtime_node_to_havok_component_rigid_body_index_mapping
{
public:
	c_runtime_node_to_havok_component_rigid_body_index_mapping(long object_index);

	long get_node_count() const
	{
		match_assert(HAVOK_UTILITIES_H, 242, IN_RANGE(m_node_count, 0, static_cast<long>(NUMBEROF(m_node_to_rigid_body_mapping))));

		return m_node_count;
	}

	long get_rigid_body_index(long node_index) const
	{
		match_assert(HAVOK_UTILITIES_H, 250, node_index==NONE || IN_RANGE(node_index, 0, get_node_count()-1));

		return node_index == NONE ? m_object_space_node_to_rigid_body_mapping : m_node_to_rigid_body_mapping[node_index];
	}

private:
	long m_node_count;
	char m_node_to_rigid_body_mapping[256];
	char m_object_space_node_to_rigid_body_mapping;
};

/* ---------- prototypes */

void real_point3d_from_hkVector4(real_point3d *p, hkVector4 const *v);
void real_vector3d_from_hkVector4(real_vector3d *v, hkVector4 const *w);
void real_rectangle3d_from_hkVector4_half_extents(real_rectangle3d *b, hkVector4 const *v);
void real_rectangle3d_from_hkAabb(real_rectangle3d *bounds, hkAabb const *aabb);
void matrix4x3_from_hkTransform(real_matrix4x3 *matrix, hkTransform const *transform);
void hkVector4_from_real_point3d(hkVector4 *v, real_point3d const *p);
void hkVector4_from_real_vector3d(hkVector4 *v, real_vector3d const *w);
void hkVector4_from_real_rectangle3d_center(hkVector4 *v, real_rectangle3d const *b);
void hkVector4_from_real_rectangle3d_half_extents(hkVector4 *v, real_rectangle3d const *b);
void hkAabb_from_real_rectangle3d(hkAabb *aabb, real_rectangle3d const *bounds);
void hkTransform_from_matrix4x3(hkTransform *transform, real_matrix4x3 const *matrix);

hkMoppCode *mopp_code_data_get_mopp_code(tag_data *data, long offset);

/* ---------- inline code */

inline real_point3d const *real_point3d_from_hkVector4_in_place(hkVector4 const *v)
{
	match_assert(HAVOK_UTILITIES_H, 203, v!=NULL);

	return (real_point3d const *)v;
}

inline real_vector3d const *real_vector3d_from_hkVector4_in_place(hkVector4 const *v)
{
	match_assert(HAVOK_UTILITIES_H, 210, v!=NULL);

	return (real_vector3d const *)v;
}

#endif // __HAVOK_UTILITIES_H__
