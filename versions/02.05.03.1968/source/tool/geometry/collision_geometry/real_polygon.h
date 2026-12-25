#ifndef __REAL_POLYGON_H__
#define __REAL_POLYGON_H__
#pragma once

/* ---------- headers */

#include "math/real_math_types.h"
#include "memory/array.h"

/* ---------- types */

struct real_polygon3d : public array_template<real_point3d>
{
	real area(real_plane3d const &plane) const;
	void distance(real_plane3d const &plane, real &minimum, real &maximum) const;
	long clip(real_plane3d const &plane, bool front, real epsilon, bool exact_clip, real_polygon3d &result) const;
	long clip(real_plane3d const &plane, bool front, real epsilon, bool exact_clip);
};

#endif // __REAL_POLYGON_H__
