#ifndef __RASTERIZER_OCCLUSION_H__
#define __RASTERIZER_OCCLUSION_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_rasterizer_occlusion_attachment_type
{
	_rasterizer_occlusion_attachment_type_object = 0,
	_rasterizer_occlusion_attachment_type_effect,
	_rasterizer_occlusion_attachment_type_light,
	_rasterizer_occlusion_attachment_type_sky,
	_rasterizer_occlusion_attachment_type_lens_flare_inner,
	_rasterizer_occlusion_attachment_type_water,
	k_rasterizer_occlusion_attachment_type_count
};

/* ---------- types */

struct s_rasterizer_occlusion_attachment_info
{
	bool first_person;
	long player_window_index;
	long type;
	long index;
	long subindex;
};

struct s_rasterizer_occlusion_result
{
	long total_pixel_count;
	real persistent_occlusion_fraction;
	bool stale;
};

/* ---------- prototypes */

#endif // __RASTERIZER_OCCLUSION_H__
