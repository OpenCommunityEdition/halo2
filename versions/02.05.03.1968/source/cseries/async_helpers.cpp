/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/async_helpers.h"
#include "cseries/cseries_errors.h"
#include "cseries/profile.h"
#include "tag_files/files.h"
#include <xtl.h>

/* ---------- types */

/* Every task is filled up to the size of an s_async_task. */
struct s_close_file_task
{
	void *file;
	long unused[9];
};

struct s_get_file_size_task
{
	void *file;
	unsigned long volatile *file_size;
	long unused[8];
};

/* ---------- prototypes */

e_async_completion close_file_callback(s_async_task *in_task);
e_async_completion get_file_size_callback(s_async_task *in_task);

/* ---------- code */

e_async_completion close_file_callback(s_async_task *in_task) // static, but nothing calls it yet
{
	s_close_file_task *task = (s_close_file_task *)in_task;

	CloseHandle(task->file);

	return _async_completion_done;
}

e_async_completion get_file_size_callback(s_async_task *in_task) // static, but nothing calls it yet
{
	s_get_file_size_task *task = (s_get_file_size_task *)in_task;

	*task->file_size = GetFileSize(task->file, NULL);

	return _async_completion_done;
}
