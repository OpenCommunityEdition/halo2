/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "tag_files/files.h"
#include "tool/bulk_import/bulk_import_framework.h"
#include "tool/string_parser.h"

#include <stdio.h>

/* ---------- constants */

#define THIS_FILE ".\\bulk_import\\bulk_import_framework.cpp"

enum
{
	k_newest_unsupported_jmi_version = 8207
};

/* ---------- code */

bool bulk_import(char const *jmi_path, bulk_import_proc import)
{
	bool success = true;
	s_file_reference file;
	char directory[256];
	char name[256];
	char path[256];
	char data_path[256];
	unsigned long size;
	char *text;

	file_reference_create_from_path(&file, jmi_path, false);
	file_reference_get_name(&file, FLAG(_name_directory_bit), directory);
	file_reference_get_name(&file, FLAG(_name_filename_bit), name);
	csnzprintf(path, sizeof(path), "%s\\%s", directory, name);
	csnzprintf(data_path, sizeof(data_path), "data\\%s", jmi_path);
	file_reference_create_from_path(&file, data_path, false);

	c_string_parser parser;

	text = (char *)file_read_into_memory(&file, &size);
	if (text)
	{
		long version;
		bool parsed;

		text[size - 1] = '\0';
		parser.set_text(text);
		parsed = parser.get_count("VERSION NUMBER", &version);
		if (parsed)
		{
			if (version > k_newest_unsupported_jmi_version)
			{
				long object_count;

				parser.get_count("TOTAL OBJECTS", &object_count);
				for (long object_index = 0; object_index < object_count && parsed && success; object_index++)
				{
					char object_name[256];

					parsed = parser.get_string(object_name, sizeof(object_name));
					if (parsed)
					{
						char object_path[256];
						char message[256];

						csstrnzcpy(object_path, directory, sizeof(object_path));
						csstrnzcat(object_path, object_name, sizeof(object_path));
						csmemset(message, 0, sizeof(message));
						printf("\n>>> BULK IMPORTING #%i of %i: %s\n", object_index + 1, object_count, object_name);
						success = import(directory, object_name, message);
						if (message[0])
						{
							printf(message);
						}
					}
				}
				if (!success)
				{
					error(_error_silent, "### BULK IMPORT ABORTED");
				}
				if (success)
				{
					success = true;
				}
				else
				{
					success = false;
				}
			}
			else
			{
				error(_error_silent, "### ERROR unknown JMI version (%i)", version);
			}
		}
		match_free(THIS_FILE, 133, text);
		if (!parsed)
		{
			error(_error_silent, "### ERROR %s", parser.error);
		}
	}

	return success;
}
