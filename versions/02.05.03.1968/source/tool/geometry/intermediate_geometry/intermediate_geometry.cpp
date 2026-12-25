/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/geometry/intermediate_geometry/intermediate_geometry.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE "geometry\\intermediate_geometry\\intermediate_geometry.cpp"

/* ---------- code */

intermediate_geometry::intermediate_geometry(error_report_state *error_state, unsigned long flags)
{
	match_assert(THIS_FILE, 50, VALID_FLAGS(flags, NUMBER_OF_INTERMEDIATE_GEOMETRY_FLAGS));
	match_assert(THIS_FILE, 51, error_state);

	csmemset(name, 0, sizeof(name));
	this->flags = flags;
	this->error_state = error_state;
	parse_string_ptr = NULL;
}

intermediate_geometry::~intermediate_geometry()
{
	materials.clear();
	nodes.clear();
	markers.clear();
	vertices.clear();
	triangles.clear();
}
