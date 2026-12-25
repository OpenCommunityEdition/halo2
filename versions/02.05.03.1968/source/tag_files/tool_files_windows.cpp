/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "tag_files/files.h"
#include "tag_files/tool_files_windows.h"
#include "toolbox/file_parser.h"

#include <ctype.h>
#include <stdio.h>
#include "cseries/cseries_platform.h"
#include "../external_libraries/xdk/include/xboxdbg.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\tag_files\\tool_files_windows.cpp"

#define XBOX_DRIVE_NAME "xe:\\"
#define XBOX_COPY_FILE_DATASTORE_NAME "bin\\xbox_copy_file.dat"
#define MACHINE_LIST_SEPARATOR "---<"

enum
{
	DIRECTORY_SEPARATOR = '\\',
	MAXIMUM_XBOX_NAME_LENGTH = 128,
	MAXIMUM_XBOX_PATH_LENGTH = 512,
	XBOX_RETRY_DELAY = 1000
};

/* ---------- prototypes */

static void xbox_get_full_local_path(char const *file_name, char *full_path, long maximum_length);
static bool xbox_recursively_make_remote_directory_containing_file(char const *remote_path);
static bool xbox_copy_file_should_copy_file(char const *local_file_name);
static void xbox_copy_file_to_update(char const *local_file_name);
static bool file_is_source_safe_file(char const *file_name);
static char *xbdm_result_to_string(unsigned long result);

/* ---------- globals */

static PDM_CONNECTION xbox_connection;
static bool xbox_connection_initialized;
static char xbox_root_directory[MAXIMUM_FILENAME_LENGTH + 1] = "xe:\\halo\\";

/* ---------- public code */

bool xbox_initialize_connection(char const *xbox_name)
{
	if (!xbox_connection_initialized)
	{
		if (!xbox_name || DmSetXboxNameNoRegister(xbox_name) == XBDM_NOERR)
		{
			if (DmOpenConnection(&xbox_connection) == XBDM_NOERR)
			{
				xbox_connection_initialized = true;
			}
			else
			{
				error(_error_silent, "DmOpenConnection failed");
			}
		}
		else
		{
			error(_error_silent, "DmSetXboxNameNoRegister failed");
		}
	}

	return xbox_connection_initialized;
}

bool xbox_terminate_connection(void)
{
	bool was_initialized = xbox_connection_initialized;

	if (xbox_connection_initialized)
	{
		if (DmCloseConnection(xbox_connection) != XBDM_NOERR)
		{
			error(_error_silent, "xbox_terminate_connection failed, what does that mean?");
		}

		xbox_connection_initialized = false;
	}

	return was_initialized;
}

bool xbox_get_target_system_name(char *name, long maximum_length)
{
	return DmGetXboxName(name, (DWORD *)&maximum_length) == XBDM_NOERR;
}

void xbox_set_root_directory(char const *root_directory)
{
	long length = strlen(XBOX_DRIVE_NAME) + strlen(root_directory);

	if (length + 1 <= sizeof(xbox_root_directory) - 1)
	{
		strcpy(xbox_root_directory, XBOX_DRIVE_NAME);
		strcat(xbox_root_directory, root_directory);

		if (xbox_root_directory[length - 1] != DIRECTORY_SEPARATOR)
		{
			xbox_root_directory[length] = DIRECTORY_SEPARATOR;
			xbox_root_directory[length + 1] = '\0';
		}
	}
}

static void xbox_get_full_local_path(char const *file_name, char *full_path, long maximum_length)
{
	char current_directory[MAXIMUM_XBOX_PATH_LENGTH];

	GetCurrentDirectory(sizeof(current_directory), current_directory);
	_snprintf(full_path, maximum_length, "%s\\%s", current_directory, file_name);
}

bool xbox_copy_file_from(char const *remote_file_name, char const *local_file_name)
{
	bool success = false;

	if (xbox_connection_initialized)
	{
		char remote_path[MAXIMUM_XBOX_PATH_LENGTH];
		char local_path[MAXIMUM_XBOX_PATH_LENGTH];

		_snprintf(remote_path, sizeof(remote_path) - 1, "%s%s", xbox_root_directory, remote_file_name);
		xbox_get_full_local_path(local_file_name, local_path, sizeof(local_path) - 1);

		success = DmReceiveFile(local_path, remote_path) == XBDM_NOERR;
	}

	return success;
}

bool xbox_make_directory(char const *remote_directory)
{
	bool success = false;
	char remote_path[MAXIMUM_FILENAME_LENGTH];

	_snprintf(remote_path, sizeof(remote_path) - 1, "%s%s", xbox_root_directory, remote_directory);

	if (xbox_connection_initialized)
	{
		DM_FILE_ATTRIBUTES attributes;

		if (DmGetFileAttributes(remote_path, &attributes) != XBDM_NOERR || !(attributes.Attributes & FILE_ATTRIBUTE_DIRECTORY))
		{
			success = DmMkdir(remote_path) == XBDM_NOERR;
		}
	}

	return success;
}

static bool xbox_recursively_make_remote_directory_containing_file(char const *remote_path)
{
	bool success = false;

	if (xbox_connection_initialized)
	{
		bool parent_missing;

		do
		{
			char directory[MAXIMUM_XBOX_PATH_LENGTH];
			char *separator;

			parent_missing = false;
			success = false;
			strcpy(directory, remote_path);

			while ((separator = strrchr(directory, DIRECTORY_SEPARATOR)) != NULL && strrchr(separator - 1, DIRECTORY_SEPARATOR) != NULL)
			{
				DM_FILE_ATTRIBUTES attributes;

				*separator = '\0';

				if ((DmGetFileAttributes(directory, &attributes) == XBDM_NOERR && (attributes.Attributes & FILE_ATTRIBUTE_DIRECTORY)) || DmMkdir(directory) == XBDM_NOERR)
				{
					success = true;
					break;
				}

				parent_missing = true;
			}
		} while (success && parent_missing);
	}

	return success;
}

static void xbox_copy_file_get_field_name(char const *local_file_name, char *field_name)
{
	char xbox_name[MAXIMUM_XBOX_NAME_LENGTH];
	DWORD xbox_name_length = sizeof(xbox_name);

	DmGetXboxName(xbox_name, &xbox_name_length);
	sprintf(field_name, "%s.%s", local_file_name, xbox_name);
}

static bool xbox_copy_file_should_copy_file(char const *local_file_name)
{
	bool should_copy = true;
	HANDLE file = CreateFile(local_file_name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (file != INVALID_HANDLE_VALUE)
	{
		char field_name[MAXIMUM_FILENAME_LENGTH + 1];
		FILETIME write_time;
		FILETIME copied_write_time;

		xbox_copy_file_get_field_name(local_file_name, field_name);

		if (GetFileTime(file, NULL, NULL, &write_time)
			&& datastore_read(XBOX_COPY_FILE_DATASTORE_NAME, field_name, sizeof(copied_write_time), &copied_write_time)
			&& write_time.dwHighDateTime == copied_write_time.dwHighDateTime
			&& write_time.dwLowDateTime == copied_write_time.dwLowDateTime)
		{
			should_copy = false;
		}

		CloseHandle(file);
	}

	return should_copy;
}

static void xbox_copy_file_to_update(char const *local_file_name)
{
	HANDLE file = CreateFile(local_file_name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (file != INVALID_HANDLE_VALUE)
	{
		char field_name[MAXIMUM_FILENAME_LENGTH + 1];
		FILETIME write_time;

		xbox_copy_file_get_field_name(local_file_name, field_name);

		if (GetFileTime(file, NULL, NULL, &write_time))
		{
			datastore_write(XBOX_COPY_FILE_DATASTORE_NAME, field_name, sizeof(write_time), &write_time);
		}

		CloseHandle(file);
	}
}

bool xbox_copy_file_to(char const *local_file_name, char const *remote_file_name, bool only_if_modified)
{
	bool success = false;

	if (GetFileAttributes(local_file_name) == NONE)
	{
		SetLastError(ERROR_SUCCESS);
		success = true;
	}
	else if (xbox_connection_initialized)
	{
		char remote_path[MAXIMUM_XBOX_PATH_LENGTH];
		char local_path[MAXIMUM_XBOX_PATH_LENGTH];
		DM_FILE_ATTRIBUTES attributes;
		bool remote_file_exists;

		_snprintf(remote_path, sizeof(remote_path) - 1, "%s%s", xbox_root_directory, remote_file_name);
		remote_file_exists = DmGetFileAttributes(remote_path, &attributes) == XBDM_NOERR;

		if (only_if_modified && remote_file_exists && !xbox_copy_file_should_copy_file(local_file_name))
		{
			success = true;
		}
		else
		{
			if (remote_file_exists && (attributes.Attributes & FILE_ATTRIBUTE_READONLY))
			{
				attributes.Attributes = FILE_ATTRIBUTE_NORMAL;
				DmSetFileAttributes(remote_path, &attributes);
			}

			xbox_get_full_local_path(local_file_name, local_path, sizeof(local_path) - 1);
			printf("%s => %s\n", local_path, remote_path);

			if (DmDeleteFile(remote_path, FALSE) == XBDM_CANNOTACCESS)
			{
				error(_error_silent, "DmDeleteFile failed: xbox has this file open (try quitting halo)");
			}
			else
			{
				HRESULT result = DmSendFile(local_path, remote_path);

				if (result == XBDM_NOERR)
				{
					success = true;
				}
				else if (xbox_recursively_make_remote_directory_containing_file(remote_path))
				{
					while ((result = DmSendFile(local_path, remote_path)) != XBDM_NOERR)
					{
						if (result == XBDM_CONNECTIONLOST)
						{
							error(_error_silent, "DmSendFile() failed, connection to xbox lost... trying to reconnect");
							xbox_terminate_connection();

							if (!xbox_initialize_connection(NULL))
							{
								error(_error_silent, "unable to reconnect to xbox; trying again... (ctrl+c to abort)");
								Sleep(XBOX_RETRY_DELAY);
							}
						}
						else
						{
							error(_error_silent, "DmSendFile() failed: hr 0x%08X (%s); trying again... (ctrl+c to abort)", result, xbdm_result_to_string(result));
							Sleep(XBOX_RETRY_DELAY);
						}
					}

					success = true;
				}
				else
				{
					error(_error_silent, "xbox copy failed: hr 0x%08X (%s)", result, xbdm_result_to_string(result));
				}
			}

			if (success)
			{
				if (only_if_modified)
				{
					xbox_copy_file_to_update(local_file_name);
				}
			}
			else
			{
				error(_error_silent, "xbox copy failed on %s => %s", local_path, remote_path);
			}
		}
	}

	return success;
}

static bool file_is_source_safe_file(char const *file_name)
{
	char const *source_safe_file_names[] =
	{
		"mssccprj.scc",
		"vssver.scc",
		NULL
	};
	bool source_safe_file = false;

	for (long index = 0; source_safe_file_names[index]; index++)
	{
		if (strcmp(file_name, source_safe_file_names[index]) == 0)
		{
			source_safe_file = true;
		}
	}

	return source_safe_file;
}

bool xbox_copy_directory_to(char const *local_directory, char const *remote_directory, bool recursive, bool only_if_modified)
{
	bool success = true;
	char search_path[MAXIMUM_FILENAME_LENGTH + 1];
	WIN32_FIND_DATA find_data;
	HANDLE find_handle;

	sprintf(search_path, "%s\\*", local_directory);
	find_handle = FindFirstFile(search_path, &find_data);

	if (find_handle != INVALID_HANDLE_VALUE)
	{
		do
		{
			if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				if (recursive && strcmp(find_data.cFileName, ".") != 0 && strcmp(find_data.cFileName, "..") != 0)
				{
					char local_path[MAXIMUM_FILENAME_LENGTH + 1];
					char remote_path[MAXIMUM_FILENAME_LENGTH + 1];

					sprintf(local_path, "%s\\%s", local_directory, find_data.cFileName);
					sprintf(remote_path, "%s\\%s", remote_directory, find_data.cFileName);
					success &= xbox_copy_directory_to(local_path, remote_path, recursive, only_if_modified);
				}
			}
			else if (!file_is_source_safe_file(find_data.cFileName))
			{
				char local_path[MAXIMUM_FILENAME_LENGTH + 1];
				char remote_path[MAXIMUM_FILENAME_LENGTH + 1];

				sprintf(local_path, "%s\\%s", local_directory, find_data.cFileName);
				sprintf(remote_path, "%s\\%s", remote_directory, find_data.cFileName);
				success &= xbox_copy_file_to(local_path, remote_path, only_if_modified);
			}
		} while (FindNextFile(find_handle, &find_data));

		FindClose(find_handle);
	}

	xbox_make_directory(remote_directory);

	return success;
}

bool xbox_delete_file(char const *remote_file_name)
{
	bool success = false;

	if (xbox_connection_initialized)
	{
		char remote_path[MAXIMUM_XBOX_PATH_LENGTH];

		_snprintf(remote_path, sizeof(remote_path) - 1, "%s%s", xbox_root_directory, remote_file_name);

		if (DmDeleteFile(remote_path, FALSE) == XBDM_NOERR)
		{
			success = true;
		}
	}

	return success;
}

bool xbox_is_secure(void)
{
	bool secure = false;

	if (xbox_connection_initialized)
	{
		BOOL security_enabled;

		secure = DmIsSecurityEnabled(&security_enabled) == XBDM_NOERR && security_enabled;
	}

	return secure;
}

static bool xbox_enable_security(void)
{
	bool success = false;

	if (xbox_connection_initialized)
	{
		if (DmEnableSecurity(TRUE) == XBDM_NOERR)
		{
			success = true;
		}
	}

	return success;
}

bool xbox_add_user_access(char const *user_name, unsigned long access)
{
	bool success = false;

	if (xbox_connection_initialized)
	{
		if (DmAddUser(user_name, access) == XBDM_NOERR)
		{
			success = true;
		}
	}

	return success;
}
