#ifndef __TAG_FILES_XBOX_H__
#define __TAG_FILES_XBOX_H__
#pragma once

/* ---------- constants */

enum
{
	_tag_files_xbox_synchronize_clean_bit = 0,
	_tag_files_xbox_synchronize_robust_bit,
	_tag_files_xbox_synchronize_misc_bit,
	NUMBER_OF_TAG_FILES_XBOX_SYNCHRONIZE_FLAGS
};

/* ---------- prototypes */

void tag_files_xbox_load_index_file(void);
void tag_files_xbox_unload_index_file(void);
char const *tag_files_xbox_long_name_to_short_name(unsigned long group_tag, char const *long_name);
bool tag_files_xbox_synchronize_xbox_with_pc(unsigned long flags);
void tag_files_xbox_reload_changed_tags(void);

#endif // __TAG_FILES_XBOX_H__
