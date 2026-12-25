#ifndef __STRUCTURE_DETAIL_OBJECTS_H__
#define __STRUCTURE_DETAIL_OBJECTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

void structure_detail_objects_initialize(void);
void structure_detail_objects_initialize_for_new_map(void);
void structure_detail_objects_dispose_from_old_map(void);
void structure_detail_objects_dispose(void);
void structure_detail_objects_flush(void);
void structure_render_detail_objects(void);
void detail_object_offset(real offset);
void render_debug_detail_objects(void);

/* ---------- globals */

extern bool debug_detail_objects;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_vector4d;

real dot_product4d(real_vector4d const *a, real_vector4d const *b);

#endif // __STRUCTURE_DETAIL_OBJECTS_H__
