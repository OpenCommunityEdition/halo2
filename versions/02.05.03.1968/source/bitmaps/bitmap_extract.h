#ifndef __BITMAP_EXTRACT_H__
#define __BITMAP_EXTRACT_H__
#pragma once

/* ---------- forward declarations */

struct bitmap_data;
struct bitmap_group;

/* ---------- prototypes */

bool bitmaps_extract(bitmap_group *group, char const *debug_plate_name);
bool bitmaps_extract_from_plate(bitmap_data const *plate, bitmap_group *group, char const *debug_plate_name);

#endif // __BITMAP_EXTRACT_H__
