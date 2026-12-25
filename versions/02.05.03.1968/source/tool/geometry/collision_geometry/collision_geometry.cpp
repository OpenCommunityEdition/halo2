/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tool/geometry/collision_geometry/collision_geometry.h"

/* ---------- code */

collision_geometry::collision_geometry()
{
	csstrnzcpy(name, "", sizeof(name));
	geometry = NULL;
	error_state = NULL;
	status_flags = 0;
	parameter_flags = 0;
}

collision_geometry::~collision_geometry()
{
}

void collision_geometry::assert_bsp_valid() const
{
}

void collision_geometry::assert_geometry_valid() const
{
}

void collision_geometry::assert_plane_mappings_valid() const
{
}
