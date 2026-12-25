#ifndef __BITMAP_DRAWING_H__
#define __BITMAP_DRAWING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	_bitmap_copy_blend_bit = 0,
	_bitmap_copy_modulate_bit,
	NUMBER_OF_BITMAP_COPY_FLAGS
};

/* ---------- forward declarations */

struct bitmap_data;
union point2d;
union rectangle2d;

/* ---------- prototypes */

void bitmap_copy(bitmap_data *destination, point2d const *destination_point, rectangle2d const *destination_clip_rectangle, bitmap_data const *source, rectangle2d const *source_rectangle, unsigned long color, short flags);

#endif // __BITMAP_DRAWING_H__
