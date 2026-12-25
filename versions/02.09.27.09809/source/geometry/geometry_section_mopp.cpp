/* ---------- headers */

#include "cseries/cseries.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "physics/havok_shape_collection.h"
#include "physics/havok_utilities.h"
#include "tag_files/tag_groups.h"

#include <hkbase/hkBase.h>
#include <hkcollide2/hkCollide2.h>
#include <hkcollide2/algorithms/util/hkAabbUtil.h>
#include <hkcollide2/shape/triangle/hkTriangleShape.h>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\geometry\\geometry_section_mopp.cpp"

enum e_geometry_section_shape_type
{
	_geometry_section_shape_type_subpart = 0,
	_geometry_section_shape_type_part,
	k_number_of_geometry_section_shape_types
};

/* ---------- classes */

/* The mopp code that finds the visible parts or subparts of a section is built from these shapes. The names of the classes are
   guesses, from the assertions and from what they contain. */
class c_geometry_section_shape :
	public hkShapeCollection
{
public:
	c_geometry_section_shape(geometry_section const *section, geometry_section_info const *section_info, e_geometry_section_shape_type type) :
		hkShapeCollection(),
		m_section(section),
		m_section_info(section_info),
		m_type(type)
	{
	}

	virtual ~c_geometry_section_shape()
	{
	}

	virtual void getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const;
	virtual int getNumChildShapes() const;

	virtual hkShapeKey getFirstKey() const
	{
		return getNumChildShapes() > 0 ? 0 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShapeKey getNextKey(hkShapeKey old_key) const
	{
		return old_key != HK_INVALID_SHAPE_KEY && old_key < (hkShapeKey)(getNumChildShapes() - 1) ? old_key + 1 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShape const *getChildShape(hkShapeKey key, AllocBuffer &buffer) const;

	virtual bool is_valid_key(hkShapeKey key) const
	{
		return CEILING(key, (hkShapeKey)(getNumChildShapes() - 1)) == key;
	}

protected:
	geometry_section const *m_section;
	geometry_section_info const *m_section_info;
	e_geometry_section_shape_type m_type;
};

/* the triangles of a subpart */
class c_geometry_section_subpart_shape :
	public c_geometry_section_shape
{
public:
	c_geometry_section_subpart_shape(geometry_section const *section, geometry_section_info const *section_info, long index) :
		c_geometry_section_shape(section, section_info, _geometry_section_shape_type_subpart),
		m_index(index)
	{
	}

	virtual void getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const;
	virtual int getNumChildShapes() const;

	virtual hkShapeKey getFirstKey() const
	{
		return getNumChildShapes() > 0 ? 0 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShapeKey getNextKey(hkShapeKey old_key) const
	{
		return old_key != HK_INVALID_SHAPE_KEY && old_key < (hkShapeKey)(getNumChildShapes() - 1) ? old_key + 1 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShape const *getChildShape(hkShapeKey key, AllocBuffer &buffer) const;

	virtual bool is_valid_key(hkShapeKey key) const
	{
		return CEILING(key, (hkShapeKey)(getNumChildShapes() - 1)) == key;
	}

protected:
	long m_index;
};

/* the triangles of a part */
class c_geometry_section_part_shape :
	public c_geometry_section_shape
{
public:
	c_geometry_section_part_shape(geometry_section const *section, geometry_section_info const *section_info, long index) :
		c_geometry_section_shape(section, section_info, _geometry_section_shape_type_part),
		m_index(index)
	{
	}

	virtual void getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const;
	virtual int getNumChildShapes() const;

	virtual hkShapeKey getFirstKey() const
	{
		return getNumChildShapes() > 0 ? 0 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShapeKey getNextKey(hkShapeKey old_key) const
	{
		return old_key != HK_INVALID_SHAPE_KEY && old_key < (hkShapeKey)(getNumChildShapes() - 1) ? old_key + 1 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShape const *getChildShape(hkShapeKey key, AllocBuffer &buffer) const;

	virtual bool is_valid_key(hkShapeKey key) const
	{
		return CEILING(key, (hkShapeKey)(getNumChildShapes() - 1)) == key;
	}

protected:
	long m_index;
};

/* the subparts of a part */
class c_geometry_section_part_subparts_shape :
	public c_geometry_section_shape
{
public:
	c_geometry_section_part_subparts_shape(geometry_section const *section, geometry_section_info const *section_info, long index) :
		c_geometry_section_shape(section, section_info, _geometry_section_shape_type_subpart),
		m_index(index)
	{
	}

	virtual void getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const;
	virtual int getNumChildShapes() const;

	virtual hkShapeKey getFirstKey() const
	{
		return getNumChildShapes() > 0 ? 0 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShapeKey getNextKey(hkShapeKey old_key) const
	{
		return old_key != HK_INVALID_SHAPE_KEY && old_key < (hkShapeKey)(getNumChildShapes() - 1) ? old_key + 1 : HK_INVALID_SHAPE_KEY;
	}

	virtual hkShape const *getChildShape(hkShapeKey key, AllocBuffer &buffer) const;

	virtual bool is_valid_key(hkShapeKey key) const
	{
		return CEILING(key, (hkShapeKey)(getNumChildShapes() - 1)) == key;
	}

protected:
	long m_index;
};

/* ---------- inline functions */

inline real_rectangle3d const *geometry_part_get_bounds(geometry_part const *part)
{
	return (real_rectangle3d const *)part->unknown30;
}

/* ---------- public code */

void c_geometry_section_shape::getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const
{
	real_rectangle3d bounds = *global_null_rectangle3d;
	hkVector4 center;
	hkVector4 half_extent;

	for (long part_index = 0; part_index < m_section->parts.count; part_index++)
	{
		real_rectangle3d_enclose_rectangle(&bounds, geometry_part_get_bounds(TAG_BLOCK_GET_ELEMENT(&m_section->parts, part_index, geometry_part)));
	}

	center.set((bounds.x1 + bounds.x0) * 0.5f, (bounds.y1 + bounds.y0) * 0.5f, (bounds.z1 + bounds.z0) * 0.5f);
	half_extent.set((bounds.x1 - bounds.x0) * 0.5f, (bounds.y1 - bounds.y0) * 0.5f, (bounds.z1 - bounds.z0) * 0.5f);
	match_assert(THIS_FILE, 45, IN_RANGE(half_extent(_x), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 46, IN_RANGE(half_extent(_y), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 47, IN_RANGE(half_extent(_z), _real_epsilon, 10000.0f));

	hkAabbUtil::calcAabb(local_to_world, half_extent, center, tolerance, out);
}

int c_geometry_section_shape::getNumChildShapes() const
{
	match_assert(THIS_FILE, 55, m_type>=0 && m_type<k_number_of_geometry_section_shape_types);

	if (m_type == _geometry_section_shape_type_subpart)
	{
		match_assert(THIS_FILE, 58, m_section->subparts.count>0);
		return m_section->subparts.count;
	}
	else
	{
		match_assert(THIS_FILE, 63, m_type==_geometry_section_shape_type_part);
		match_assert(THIS_FILE, 64, m_section->parts.count>0);
		return m_section->parts.count;
	}
}

hkShape const *c_geometry_section_shape::getChildShape(hkShapeKey key, AllocBuffer &buffer) const
{
	match_assert(THIS_FILE, 91, m_type>=0 && m_type<k_number_of_geometry_section_shape_types);

	if (m_type == _geometry_section_shape_type_subpart)
	{
		return new (buffer) c_geometry_section_subpart_shape(m_section, m_section_info, key);
	}
	else
	{
		match_assert(THIS_FILE, 98, m_type==_geometry_section_shape_type_part);
		return new (buffer) c_geometry_section_part_shape(m_section, m_section_info, key);
	}
}

void c_geometry_section_subpart_shape::getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const
{
	geometry_subpart const *subpart = TAG_BLOCK_GET_ELEMENT(&m_section->subparts, m_index, geometry_subpart);
	geometry_visibility_bounds const *visibility_bounds = TAG_BLOCK_GET_ELEMENT(&m_section->visibility_bounds, subpart->visibility_bounds_index, geometry_visibility_bounds);
	hkVector4 center;
	hkVector4 half_extent;

	center.set(visibility_bounds->position.x, visibility_bounds->position.y, visibility_bounds->position.z);
	half_extent.set(visibility_bounds->radius, visibility_bounds->radius, visibility_bounds->radius);
	match_assert(THIS_FILE, 126, IN_RANGE(half_extent(_x), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 127, IN_RANGE(half_extent(_y), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 128, IN_RANGE(half_extent(_z), _real_epsilon, 10000.0f));

	hkAabbUtil::calcAabb(local_to_world, half_extent, center, tolerance, out);
}

int c_geometry_section_subpart_shape::getNumChildShapes() const
{
	geometry_subpart const *subpart = TAG_BLOCK_GET_ELEMENT(&m_section->subparts, m_index, geometry_subpart);

	match_vassert(THIS_FILE, 137, subpart->strip_length>0, "subpart->indices_length>0");

	return subpart->strip_length / 3;
}

hkShape const *c_geometry_section_subpart_shape::getChildShape(hkShapeKey key, AllocBuffer &buffer) const
{
	word starting_index = (word)(TAG_BLOCK_GET_ELEMENT(&m_section->subparts, m_index, geometry_subpart)->strip_start_index + 3 * (short)key);
	word triangle_indices[3];
	hkVector4 vertices[3];

	match_assert(THIS_FILE, 165, starting_index>=0 && starting_index<m_section->indices.count-2);
	triangle_indices[0] = ((word const *)m_section->indices.address)[starting_index];
	triangle_indices[1] = ((word const *)m_section->indices.address)[starting_index + 1];
	triangle_indices[2] = ((word const *)m_section->indices.address)[starting_index + 2];

	for (long vertex_index = 0; vertex_index < 3; vertex_index++)
	{
		real_point3d const *vertex = &TAG_BLOCK_GET_ELEMENT(&m_section->raw_vertices, triangle_indices[vertex_index], geometry_raw_vertex)->position;

		match_assert_valid_real_point3d(THIS_FILE, 197, vertex);
		match_assert(THIS_FILE, 199, IN_RANGE(vertex->x, -10000.f, 10000.0f));
		match_assert(THIS_FILE, 200, IN_RANGE(vertex->y, -10000.f, 10000.0f));
		match_assert(THIS_FILE, 201, IN_RANGE(vertex->z, -10000.f, 10000.0f));

		vertices[vertex_index].set(vertex->x, vertex->y, vertex->z);
	}

	return new (buffer) hkTriangleShape(vertices[0], vertices[1], vertices[2]);
}

void c_geometry_section_part_shape::getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const
{
	geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part);
	real_rectangle3d const *bounds = geometry_part_get_bounds(part);
	hkVector4 center;
	hkVector4 half_extent;

	center.set(part->position.x, part->position.y, part->position.z);

	/* This is the center of the bounds, not their extent, but it is what the original has. */
	half_extent.set(
		(bounds->x1 - bounds->x0) * 0.5f + bounds->x0,
		(bounds->y1 - bounds->y0) * 0.5f + bounds->y0,
		(bounds->z1 - bounds->z0) * 0.5f + bounds->z0);
	match_assert(THIS_FILE, 234, IN_RANGE(half_extent(_x), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 235, IN_RANGE(half_extent(_y), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 236, IN_RANGE(half_extent(_z), _real_epsilon, 10000.0f));

	hkAabbUtil::calcAabb(local_to_world, half_extent, center, tolerance, out);
}

int c_geometry_section_part_shape::getNumChildShapes() const
{
	geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part);

	match_vassert(THIS_FILE, 245, part->strip_length>0, "part->indices_length>0");

	return part->strip_length / 3;
}

hkShape const *c_geometry_section_part_shape::getChildShape(hkShapeKey key, AllocBuffer &buffer) const
{
	word starting_index = (word)(TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part)->strip_start_index + 3 * (short)key);
	word triangle_indices[3];
	hkVector4 vertices[3];

	match_assert(THIS_FILE, 273, starting_index>=0 && starting_index<m_section->indices.count-2);
	triangle_indices[0] = ((word const *)m_section->indices.address)[starting_index];
	triangle_indices[1] = ((word const *)m_section->indices.address)[starting_index + 1];
	triangle_indices[2] = ((word const *)m_section->indices.address)[starting_index + 2];

	for (long vertex_index = 0; vertex_index < 3; vertex_index++)
	{
		real_point3d const *vertex = &TAG_BLOCK_GET_ELEMENT(&m_section->raw_vertices, triangle_indices[vertex_index], geometry_raw_vertex)->position;

		match_assert_valid_real_point3d(THIS_FILE, 305, vertex);
		match_assert(THIS_FILE, 307, IN_RANGE(vertex->x, -10000.f, 10000.0f));
		match_assert(THIS_FILE, 308, IN_RANGE(vertex->y, -10000.f, 10000.0f));
		match_assert(THIS_FILE, 309, IN_RANGE(vertex->z, -10000.f, 10000.0f));

		vertices[vertex_index].set(vertex->x, vertex->y, vertex->z);
	}

	return new (buffer) hkTriangleShape(vertices[0], vertices[1], vertices[2]);
}

void c_geometry_section_part_subparts_shape::getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const
{
	geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part);
	real_rectangle3d const *bounds = geometry_part_get_bounds(part);
	hkVector4 center;
	hkVector4 half_extent;

	center.set(part->position.x, part->position.y, part->position.z);

	/* This is the center of the bounds, not their extent, but it is what the original has. */
	half_extent.set(
		(bounds->x1 - bounds->x0) * 0.5f + bounds->x0,
		(bounds->y1 - bounds->y0) * 0.5f + bounds->y0,
		(bounds->z1 - bounds->z0) * 0.5f + bounds->z0);
	match_assert(THIS_FILE, 342, IN_RANGE(half_extent(_x), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 343, IN_RANGE(half_extent(_y), _real_epsilon, 10000.0f));
	match_assert(THIS_FILE, 344, IN_RANGE(half_extent(_z), _real_epsilon, 10000.0f));

	hkAabbUtil::calcAabb(local_to_world, half_extent, center, tolerance, out);
}

int c_geometry_section_part_subparts_shape::getNumChildShapes() const
{
	return TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part)->subpart_count;
}

hkShape const *c_geometry_section_part_subparts_shape::getChildShape(hkShapeKey key, AllocBuffer &buffer) const
{
	geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&m_section->parts, m_index, geometry_part);

	return new (buffer) c_geometry_section_subpart_shape(m_section, m_section_info, key + part->first_subpart_index);
}
