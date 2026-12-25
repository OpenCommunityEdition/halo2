#ifndef __RASTERIZER_XBOX_SCREEN_EFFECT_H__
#define __RASTERIZER_XBOX_SCREEN_EFFECT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void rasterizer_screen_flash(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct rasterizer_screen_effect_parameters;

void rasterizer_screen_effect(rasterizer_screen_effect_parameters const *parameters);

#endif // __RASTERIZER_XBOX_SCREEN_EFFECT_H__
