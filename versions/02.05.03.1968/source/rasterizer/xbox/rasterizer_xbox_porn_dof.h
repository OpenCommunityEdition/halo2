#ifndef __RASTERIZER_XBOX_PORN_DOF_H__
#define __RASTERIZER_XBOX_PORN_DOF_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void rasterizer_bloom(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_dof_blur_near_field(real, real);
void rasterizer_dof_blur_far_field(real);
void rasterizer_dof_bloom(real, real, real);
void rasterizer_dof_prepare_fake_far_plane(real);
void rasterizer_dof_begin_far_region(real);
void rasterizer_dof_end_far_region(void);
void rasterizer_dof_begin_near_region(real);
void rasterizer_dof_end_near_region(void);
void rasterizer_dof_restore(void);
void rasterizer_dof_composite(void);

#endif // __RASTERIZER_XBOX_PORN_DOF_H__
