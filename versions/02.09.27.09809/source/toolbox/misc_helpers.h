#ifndef __MISC_HELPERS_H__
#define __MISC_HELPERS_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"

/* ---------- prototypes */

bool string_to_color(char const *string, real_argb_color *out_color);
char const *path_add_parent_directory(char const *original_path, char const *stripped_path);

#ifndef _XBOX
/* the names of these are not known */
void xbox_reboot_cold(void);
void xbox_reboot_warm(void);
void xbox_reboot_to_tag_build(void);
void xbox_reboot_to_cache_build(void);
#endif

#endif // __MISC_HELPERS_H__
