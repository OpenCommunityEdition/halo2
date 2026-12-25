/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/geometry/connected_geometry/process/connected_geometry_plane_builder.h"

/* ---------- constants */

#define THIS_FILE "geometry\\connected_geometry\\process\\connected_geometry_plane_builder.cpp"

enum
{
	MAXIMUM_PLANE_BUILDER_ITERATIONS = 200,
	MAXIMUM_PLANE_BUILDER_FRAGMENTS = 200
};

static real const _plane_normal_precise_epsilon = 1e-12f;
static real const _plane_normal_robust_epsilon = 1e-6f;
static real const _plane_point_tolerance = 1.0f / 4096.0f;
static real const _add_point_distance_scale = 5.0f;
static real const _least_squares_damping = 0.005f;
static real const _move_point_error_scale = 5.0f;
static real const _move_point_tolerance_scale = 2.0f;

static real const _plane_point_converged_tolerance = 0.1f * _plane_point_tolerance;

/* ---------- macros */

#define PLANE_POINT_DESIGNATOR(point_index, on_triangle) (((point_index) & LONG_MAX) | ((on_triangle) ? LONG_MIN : 0))
#define PLANE_POINT_DESIGNATOR_INDEX(designator) ((designator) & LONG_MAX)
#define PLANE_POINT_DESIGNATOR_ONTRIANGLE(designator) (((designator) & LONG_MIN) != 0)

/* ---------- code */

// part 1

// part 2
