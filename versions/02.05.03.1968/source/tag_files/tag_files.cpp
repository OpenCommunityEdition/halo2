/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_files.h"
#include <string.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\tag_files\\tag_files.cpp"

/* ---------- public code */

char const *tag_name_strip_path(char const *name)
{
	char const *name_without_path;

	match_assert(THIS_FILE, 484, name);

	name_without_path = strrchr(name, '\\');
	if (name_without_path)
	{
		name_without_path++;
	}
	else
	{
		name_without_path = name;
	}

	return name_without_path;
}

bool tag_file_report_error(bool fatal, long *worst_error, long error)
{
	bool failed = false;

	if (worst_error)
	{
		*worst_error = MAX(*worst_error, error);
		failed = true;
	}

	return !failed;
}
