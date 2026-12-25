/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/files.h"
#include "tool/geometry/monitor_geometry_changes.h"

/* ---------- constants */

#define THIS_FILE ".\\geometry\\monitor_geometry_changes.cpp"

/* ---------- code */

bool import_changed_file(s_file_reference const *file, file_importer_table const *file_import_table)
{
	bool result = false;
	char name[256];

	file_reference_get_name(file, FLAG(_name_parent_directory_bit), name);

	match_assert(THIS_FILE, 109, file_import_table);

	for (long importer_index = 0; importer_index < file_import_table->count; importer_index++)
	{
		file_importer const *file_importer = &file_import_table->importers[importer_index];

		if (csstricmp(name, file_importer->directory_name) == 0)
		{
			char fullpath[256];
			char argument[256];

			match_assert(THIS_FILE, 118, file_importer->extract_argument_function);
			match_assert(THIS_FILE, 119, file_importer->import_function);

			file_reference_get_fullpath(file, fullpath);

			result = file_importer->extract_argument_function(fullpath, argument, sizeof(argument));

			if (result)
			{
				char *arguments = argument;

				file_importer->import_function(&arguments);
			}
		}
	}

	return result;
}
