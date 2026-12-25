#ifndef __TAG_FILES_XBOX_H__
#define __TAG_FILES_XBOX_H__
#pragma once

/* ---------- types */

/* ---------- prototypes/TAG_FILES_XBOX.CPP */

void tag_files_xbox_load_index_file(void);
void tag_files_xbox_unload_index_file(void);
char const *tag_files_xbox_long_name_to_short_name(unsigned long, char const *);
bool tag_files_xbox_synchronize_xbox_with_pc(unsigned long);
void tag_files_xbox_reload_changed_tags(void);

#endif // __TAG_FILES_XBOX_H__
