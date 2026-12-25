#ifndef __LOADING_H__
#define __LOADING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_map_load_type
{
	_map_load_type_precache = 0,
	_map_load_type_pending,
	_map_load_type_immediate
};

enum e_map_load_status
{
	_map_load_status_none = 0,
	_map_load_status_loading,
	_map_load_status_loaded,
	_map_load_status_failed_to_load
};

/* ---------- prototypes */

bool main_load_map(char const *map_name, e_map_load_type map_load_type);
bool main_blocking_load_in_progress(real *progress);
void main_tag_load_begin(long, char const *);
void main_tag_load_end(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void rasterizer_progress_bar_begin(bool);
void rasterizer_progress_bar_end(void);

#endif // __LOADING_H__
