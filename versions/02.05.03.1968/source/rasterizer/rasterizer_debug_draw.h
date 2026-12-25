#ifndef __RASTERIZER_DEBUG_DRAW_H__
#define __RASTERIZER_DEBUG_DRAW_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_error_report_model_begin(void);
void rasterizer_error_report_model_section_draw(void);
void rasterizer_error_report_model_end(void);
void rasterizer_draw_environment_error_report(void);

#endif // __RASTERIZER_DEBUG_DRAW_H__
