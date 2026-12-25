/* ---------- headers */

#include <stdio.h>
#include "cseries/cseries.h"
#include "render/render_submit.h"

/* ---------- globals */

unsigned long g_render_submit_profile[k_renders_submit_profile_type_count][k_render_submit_geometry_type_count][k_render_submit_attribute_count];

/* ---------- code */

void render_submit_profile_reset(void)
{
	csmemset(g_render_submit_profile, 0, sizeof(g_render_submit_profile));
}
