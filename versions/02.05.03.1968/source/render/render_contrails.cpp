/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/contrail_definitions.h"
#include "render/render_contrails.h"

/* ---------- prototypes */

void render_contrails(unsigned long render_type_flags); // static, not matched yet

/* ---------- public code */

void render_contrails_ground_mapped(void)
{
	render_contrails(FLAG(_contrail_render_type_ground));
}

void render_contrails_media_mapped(void)
{
	render_contrails(FLAG(_contrail_render_type_media));
}

void render_contrails_normal(void)
{
	render_contrails(~(FLAG(_contrail_render_type_media) | FLAG(_contrail_render_type_ground)));
}
