#ifndef __RASTERIZER_DX9_MAIN_H__
#define __RASTERIZER_DX9_MAIN_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "rasterizer/dx9/d3d9_interfaces.h"

/* ---------- prototypes */

/* All names here are ours. */
UINT rasterizer_get_adapter(void);
bool rasterizer_is_windowed(void);
DWORD rasterizer_get_window_style(long display_mode, DWORD *ex_style);
void rasterizer_set_resolution(long width, long height);
bool rasterizer_reset_device(bool unused);

/* ---------- globals */

extern D3DMULTISAMPLE_TYPE g_rasterizer_multisample_type;
extern DWORD g_rasterizer_multisample_quality;

#endif // __RASTERIZER_DX9_MAIN_H__
