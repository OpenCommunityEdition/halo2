#ifndef __RASTERIZER_LENS_FLARES_H__
#define __RASTERIZER_LENS_FLARES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer_occlusion.h"

/* ---------- prototypes */

struct rasterizer_lens_flare_submit_parameters;

/* attachment_type is an e_rasterizer_occlusion_attachment_type */
void rasterizer_lens_flare_submit(rasterizer_lens_flare_submit_parameters const *parameters);
void rasterizer_lens_flares_submit_occlusion_tests(void);
void rasterizer_lens_flares_draw(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_lens_flares_reset_for_new_map(void);
void rasterizer_lens_flares_begin_for_new_frame(void);

#endif // __RASTERIZER_LENS_FLARES_H__
