#ifndef __MISC_HELPERS_H__
#define __MISC_HELPERS_H__
#pragma once

/* ---------- types */

union real_argb_color;

/* ---------- prototypes */

char const *path_add_parent_directory(char const *original_path, char const *stripped_path);
bool string_to_color(char const *string, real_argb_color *out_color);

#endif // __MISC_HELPERS_H__
