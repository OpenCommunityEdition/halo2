#ifndef __MISC_HELPERS_H__
#define __MISC_HELPERS_H__
#pragma once

/* ---------- prototypes */

char const *path_add_parent_directory(char const *original_path, char const *stripped_path);

#ifdef TAG_BUILD
bool string_to_color(char const *string, union real_argb_color *out_color);
#endif

#endif // __MISC_HELPERS_H__
