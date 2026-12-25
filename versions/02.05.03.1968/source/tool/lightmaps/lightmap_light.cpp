/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/lightmaps/lightmap_light.h"

/* ---------- constants */

#define THIS_FILE "lightmaps\\lightmap_light.cpp"

/* ---------- code */

void c_lightmap_light::light_sees_cluster(long cluster_index)
{
	if (cluster_index != NONE)
	{
		BIT_VECTOR_SET_FLAG(m_visible_clusters, cluster_index, true);
	}
}

void c_point_light_lightmap_light::dynamic_direct_radiance_at_point(real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, long cluster_index, real_rgb_color *radiance)
{
	internal_direct_radiance_at_point(point, normal, geometric_normal, cluster_index, false, radiance);
}

void c_point_light_lightmap_light::direct_radiance_at_point(real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, long cluster_index, real_rgb_color *radiance)
{
	internal_direct_radiance_at_point(point, normal, geometric_normal, cluster_index, true, radiance);
}

void c_sky_lightmap_light::direct_radiance_at_point(real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, long cluster_index, real_rgb_color *radiance)
{
	match_vassert(THIS_FILE, 1130, false, "sky lights never cast direct illumination");
}

void c_lightmap_light_glowing_surface_builder::end_glowing_material()
{
}
