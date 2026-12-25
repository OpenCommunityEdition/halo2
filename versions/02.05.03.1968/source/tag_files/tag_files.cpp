/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_files.h"
#include <string.h>

/* ---------- public code */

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
