/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_platform.h"
#include "cseries/file_change_watch.h"
#include "wtl/atlmisc.h"
#include "math/real_math.h"
#include "tag_files/files.h"

/* ---------- constants */

enum
{
	/* A renamed file gives two entries: its old name and its new one. */
	k_file_change_buffer_size = 2 * (sizeof(FILE_NOTIFY_INFORMATION) + MAX_PATH * sizeof(wchar_t))
};

/* ---------- types */

typedef BOOL (__stdcall *read_directory_changes_proc)(HANDLE directory, void *buffer, unsigned long buffer_size, BOOL watch_subtree, unsigned long notify_filter, unsigned long *bytes_returned, OVERLAPPED *overlapped, void (__stdcall *completion_routine)(unsigned long error_code, unsigned long bytes_transferred, OVERLAPPED *overlapped));

class file_change_watch_datum
{
public:
	file_change_watch_datum(file_reference const *directory, HANDLE directory_handle, HANDLE event);

	void reset_watch(void);
	bool wait_for_change(bool wait) const;

	file_reference m_directory;
	OVERLAPPED m_overlapped;
	HANDLE m_event;
	HANDLE m_directory_handle;
	unsigned char m_buffer[k_file_change_buffer_size];
};

/* ---------- globals */

unsigned char file_change_buffer[k_file_change_buffer_size];
HANDLE tags_directory;
HANDLE file_change_event;
OVERLAPPED file_change_overlapped;
read_directory_changes_proc ReadDirectoryChangesWFunc;

static HANDLE console_input;

/* ---------- inline code */

inline file_change_watch_datum::file_change_watch_datum(file_reference const *directory, HANDLE directory_handle, HANDLE event)
{
	m_event = event;
	m_directory_handle = directory_handle;
	file_reference_copy(&m_directory, directory);
	reset_watch();
}

inline void file_change_watch_datum::reset_watch(void)
{
	csmemset(m_buffer, 0, sizeof(m_buffer));
	csmemset(&m_overlapped, 0, sizeof(m_overlapped));
	ResetEvent(m_event);
	m_overlapped.hEvent = m_event;
	ReadDirectoryChangesWFunc(m_directory_handle, m_buffer, sizeof(m_buffer), TRUE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE, NULL, &m_overlapped, NULL);
}

/* A key in the console ends the wait as well. */
inline bool file_change_watch_datum::wait_for_change(bool wait) const
{
	HANDLE handles[2];

	handles[0] = m_overlapped.hEvent;
	handles[1] = console_input;

	return WaitForMultipleObjects(NUMBEROF(handles), handles, FALSE, wait ? INFINITE : 0) == WAIT_OBJECT_0;
}

/* ---------- code */

void file_change_watch_initialize(void)
{
	/* Windows 98 does not have the function */
	HMODULE module = LoadLibrary("Kernel32.dll");

	if (module != INVALID_HANDLE_VALUE)
	{
		ReadDirectoryChangesWFunc = (read_directory_changes_proc)GetProcAddress(module, "ReadDirectoryChangesW");
		FreeLibrary(module);

		if (ReadDirectoryChangesWFunc)
		{
			file_change_event = CreateEvent(NULL, TRUE, FALSE, NULL);
			tags_directory = CreateFile("tags", FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL);
			csmemset(&file_change_overlapped, 0, sizeof(file_change_overlapped));
			file_change_overlapped.hEvent = file_change_event;
			ReadDirectoryChangesWFunc(tags_directory, file_change_buffer, sizeof(file_change_buffer), TRUE, FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_LAST_WRITE, NULL, &file_change_overlapped, NULL);
		}

		console_input = CreateFile("CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	}
}

void file_change_watch_dispose(void)
{
	CloseHandle(file_change_event);
	CloseHandle(tags_directory);
}

unsigned long file_change_watch_create(file_reference const *directory)
{
	unsigned long watch = NONE;

	if (ReadDirectoryChangesWFunc && file_exists(directory))
	{
		char name[MAX_PATH + 1];
		HANDLE directory_handle;
		HANDLE event;

		file_reference_get_name(directory, FLAG(_name_directory_bit), name);
		directory_handle = CreateFile(name, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL);
		event = CreateEvent(NULL, TRUE, FALSE, NULL);

		if (directory_handle != INVALID_HANDLE_VALUE && event != INVALID_HANDLE_VALUE)
		{
			watch = (unsigned long)new file_change_watch_datum(directory, directory_handle, event);
		}
		else
		{
			CloseHandle(directory_handle);
			CloseHandle(event);
		}
	}

	return watch;
}

void file_change_watch_delete(unsigned long watch)
{
	file_change_watch_datum *datum = (file_change_watch_datum *)watch;

	if (datum)
	{
		CloseHandle(datum->m_directory_handle);
		CloseHandle(datum->m_event);
		delete datum;
	}
}

void file_change_watch_do_work(unsigned long watch, file_change_callback callback, void *context, bool wait, bool *enter_pressed)
{
	file_change_watch_datum *datum = (file_change_watch_datum *)watch;

	if (datum->wait_for_change(wait))
	{
		FILE_NOTIFY_INFORMATION *information = (FILE_NOTIFY_INFORMATION *)datum->m_buffer;
		unsigned long next_offset = 0;

		do
		{
			information = (FILE_NOTIFY_INFORMATION *)((unsigned char *)information + next_offset);
			next_offset = information->NextEntryOffset;

			wchar_t wide_name[MAX_PATH + 1];
			unsigned long length = MIN(MAX_PATH, information->FileNameLength / sizeof(wchar_t));

			wcsncpy(wide_name, information->FileName, length);
			wide_name[length] = 0;

			WTL::CString name(wide_name);
			file_change_type type = _file_change_type_none;

			switch (information->Action)
			{
			case FILE_ACTION_ADDED:
				type = _file_change_type_added;
				break;
			case FILE_ACTION_REMOVED:
				type = _file_change_type_removed;
				break;
			case FILE_ACTION_MODIFIED:
				type = _file_change_type_modified;
				break;
			case FILE_ACTION_RENAMED_OLD_NAME:
				type = _file_change_type_renamed_from;
				break;
			case FILE_ACTION_RENAMED_NEW_NAME:
				type = _file_change_type_renamed_to;
				break;
			}

			if (type != _file_change_type_none)
			{
				file_reference file;

				file_reference_copy(&file, &datum->m_directory);
				file_reference_set_name(&file, name);

				if (file_exists(&file))
				{
					callback(context, type, &file);
				}
			}
		}
		while (next_offset);

		datum->reset_watch();
	}

	if (enter_pressed && wait)
	{
		INPUT_RECORD input;
		unsigned long count;

		if (PeekConsoleInput(console_input, &input, 1, &count) && count == 1 &&
			ReadConsoleInput(console_input, &input, 1, &count) && input.EventType == KEY_EVENT && input.Event.KeyEvent.bKeyDown)
		{
			*enter_pressed = input.Event.KeyEvent.wVirtualKeyCode == VK_RETURN;
		}
	}
}
