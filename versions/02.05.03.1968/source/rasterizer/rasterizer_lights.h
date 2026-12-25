#ifndef __RASTERIZER_LIGHTS_H__
#define __RASTERIZER_LIGHTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct light_definition;
struct light_geometry;
struct light_state;

/* ---------- prototypes */

void rasterizer_light_begin(long, light_state const *, light_definition const *, light_geometry const *, real);
void rasterizer_light_end(void);
bool rasterizer_light_visible(long light_index, light_state const *state, light_definition const *definition, light_geometry const *geometry);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_lights_begin(void);
void rasterizer_lights_end(void);

#endif // __RASTERIZER_LIGHTS_H__
