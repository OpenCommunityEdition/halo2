#ifndef __RENDER_SKY_H__
#define __RENDER_SKY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_vector3d;
struct real_matrix4x3;

/* ---------- prototypes */

void render_sky_prepare_for_window(void);
void render_sky(void);
void render_sky_submit_lens_flares(void);

#endif // __RENDER_SKY_H__
