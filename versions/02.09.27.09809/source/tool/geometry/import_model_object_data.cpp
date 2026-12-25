/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "errors/error_report.h"
#include "models/model_definitions.h"
#include "tag_files/files.h"
#include "tool/geometry/import_model_object_data.h"
#include "tool/geometry/intermediate_geometry/intermediate_geometry.h"
#include "tool/tool.h"

/* ---------- prototypes */

static bool import_model_object_data_callback(intermediate_geometry const *geometry, void *user_data);

/* ---------- code */

static bool import_model_object_data_callback(intermediate_geometry const *geometry, void *user_data)
{
	s_model_object_data *object_data = (s_model_object_data *)user_data;
	s_model_object_data const *geometry_data = (s_model_object_data const *)&geometry->bounding_sphere;

	if (geometry_data->bounding_sphere_type)
	{
		/* the smaller of two spheres of one type wins, and type 1 wins over type 2 */
		if (!object_data->bounding_sphere_type ||
			(object_data->bounding_sphere_type == geometry_data->bounding_sphere_type ?
				object_data->bounding_sphere_radius > geometry_data->bounding_sphere_radius :
				geometry_data->bounding_sphere_type == 1 && object_data->bounding_sphere_type == 2))
		{
			csmemcpy(object_data, geometry_data, sizeof(*object_data));
		}
	}

	return true;
}

bool import_model_object_data(bool verbose, char const *model_path, s_model_object_data *object_data)
{
	bool success;
	s_file_reference directory;
	char tag_directory_name[256];
	char tag_name[256];
	error_report_state report_state(verbose);

	object_data->bounding_sphere_type = 0;

	if (tool_build_paths(model_path, "render", &directory, tag_directory_name, tag_name))
	{
		success = intermediate_geometry_enumerate_directory(&directory, import_model_object_data_callback, object_data, &report_state, verbose);
	}
	else
	{
		error(_error_silent, "### ERROR unable to find 'render' data directory for '%s'", model_path);
		success = false;
	}

	return success;
}

void verify_collision_directory(char **arguments)
{
	s_file_reference directory;
	char tag_directory_name[256];
	char tag_name[256];

	if (!tool_build_paths(arguments[0], "collision", &directory, tag_directory_name, tag_name))
	{
		error(_error_silent, "### ERROR unable to find 'collision' data directory for '%s'", arguments[0]);
	}
}
