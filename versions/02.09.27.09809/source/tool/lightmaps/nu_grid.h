#ifndef __NU_GRID_H__
#define __NU_GRID_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

enum e_nu_grid_hit_type
{
	_nu_grid_hit_type_opaque = 0,
	_nu_grid_hit_type_alpha_tested,
	_nu_grid_hit_type_transparent,
	_nu_grid_hit_type_sky
};

/* ---------- types */

class c_lightmap_proxy;
class c_nu_grid;
class c_nu_grid_element;

struct s_nu_grid_ray
{
	real_point3d position;
	real_vector3d direction;
	real minimum_distance;
	real maximum_distance;

	/* only triangles that face the ray */
	bool ignore_backfaces;

	/* the first hit is as good as the nearest */
	bool any_hit;

	/* NONE for a ray that can hit everything, else it hits only this region of the sky */
	long sky_region_index;
};

struct s_nu_grid_hit
{
	real distance;
	real_point3d position;
	real_vector3d geometric_normal;
	real_vector3d normal;
	real_point2d texcoord;
	c_nu_grid_element *element;
	long triangle_index;
	real u;
	real v;
	long type;                                                 /* e_nu_grid_hit_type */
};

/* The cell where the rays from one point begin. */
struct s_nu_grid_ray_origin
{
	c_nu_grid const *initializer;
	long nug_designator;
};

/* ---------- classes */

/* What can be in the grid: triangles, or another grid. */
class c_nu_grid_element
{
public:
	virtual ~c_nu_grid_element();
	virtual bool test_ray(s_nu_grid_ray *ray, s_nu_grid_hit *hit) = 0;
	virtual bool get_bounds(real_rectangle3d *bounds) = 0;
	virtual c_lightmap_proxy *get_owner() = 0;
	virtual void set_active(bool active) = 0;
	virtual bool is_active() = 0;
};

class c_nu_grid
{
public:
	virtual ~c_nu_grid();
	virtual bool test_ray(s_nu_grid_ray *ray, s_nu_grid_hit *hit);

	bool build(bool print_statistics);
};

/* ---------- prototypes */

void nug_designator_get_coordinates(long nug_designator, long *x, long *y, long *z);

#endif // __NU_GRID_H__
