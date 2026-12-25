#ifndef __TAG_FILES_H__
#define __TAG_FILES_H__
#pragma once

/* ---------- constants */

enum
{
	TAG_STRING_LENGTH = 31
};

/* ---------- forward declarations */

enum string_id;

/* ---------- types */

class c_single_tag_file
{
private:
	static long const k_max_buffer_size;
};

/* ---------- prototypes */

bool tag_file_report_error(bool fatal, long *worst_error, long error);
char const *tag_name_strip_path(char const *name);

#endif // __TAG_FILES_H__
