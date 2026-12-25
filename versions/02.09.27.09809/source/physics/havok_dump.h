#ifndef __HAVOK_DUMP_H__
#define __HAVOK_DUMP_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void havok_dump_world(char const *file_name, bool record_movie);
void havok_dump_world_close_movie();
#ifdef DEBUG
void havok_dump_components(char const *file_name, long const *havok_component_indices, long havok_component_count);
void havok_dump_world_record_frame();
#else
#define havok_dump_world_record_frame() ((void)0)
#endif

#endif // __HAVOK_DUMP_H__
