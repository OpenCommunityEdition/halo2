/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/files.h"
#include <xtl.h>

/* ---------- constants */

enum
{
	DIRECTORY_SEPARATOR = '\\',
	EXTENSION_SEPARATOR = '.',
	MAXIMUM_SEARCH_DEPTH = 16
};

/* ---------- code */

bool file_location_is_valid(short location)
{
	return true;
}

void file_path_remove_name(char *out_path)
{
	short index;

	for (index = strlen(out_path); index > 0 && out_path[index] != DIRECTORY_SEPARATOR; index--)
	{
	}

	out_path[index] = '\0';
}

void file_path_split(char *path, char **directory, char **parent_directory, char **filename, char **extension, bool has_filename)
{
	short index = strlen(path);

	*directory = &path[index];
	*parent_directory = &path[index];
	*filename = &path[index];
	*extension = &path[index];

	for (; index > 0; index--)
	{
		char character = path[index];

		if (character == EXTENSION_SEPARATOR)
		{
			if (has_filename && **filename == '\0' && **extension == '\0')
			{
				path[index] = '\0';
				*extension = &path[index + 1];
			}
		}
		else if (character == DIRECTORY_SEPARATOR)
		{
			if (has_filename && **filename == '\0')
			{
				path[index] = '\0';
				*filename = &path[index + 1];
			}
			else if (**parent_directory == '\0')
			{
				*parent_directory = &path[index + 1];
			}
		}
	}

	if (has_filename && **filename == '\0')
	{
		*filename = path;
	}

	if (*filename != path)
	{
		*directory = path;
	}
}

void file_activity_debug_render(void)
{
}
