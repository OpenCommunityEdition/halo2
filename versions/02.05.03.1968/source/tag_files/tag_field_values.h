#ifndef __TAG_FIELD_VALUES_H__
#define __TAG_FIELD_VALUES_H__
#pragma once

/* ---------- headers */

#include "tag_files/tag_groups.h"

/* ---------- prototypes */

real tag_field_get_real(tag_field const *field, void const *address, long index, bool fatal);
void tag_field_set_real(tag_field const *field, void *address, long index, real value, bool fatal);
void tag_field_get_color(tag_field const *field, void const *address, real_argb_color *color, bool fatal);
void tag_field_set_color(tag_field const *field, void *address, real_argb_color const *color, bool fatal);

#endif // __TAG_FIELD_VALUES_H__
