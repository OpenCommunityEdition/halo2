/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/tag_import_interfaces.h"
#include "guerilla/tag_import_windows.h"

#include <vector>

/* ---------- types */

struct tag_import_command_globals_definition
{
	HWND previous_window;
	BOOL console_allocated;
};

/* ---------- globals */

tag_import_command_globals_definition tag_import_command_globals;

/* ---------- code */

void import_command_begin()
{
	tag_import_command_globals.console_allocated = AllocConsole();
	tag_import_command_globals.previous_window = NULL;

	HWND console_window = GetConsoleWindow();

	if (console_window)
	{
		tag_import_command_globals.previous_window = GetForegroundWindow();
		SetForegroundWindow(console_window);
	}
}

void import_command_end()
{
	HWND console_window = GetConsoleWindow();

	if (GetForegroundWindow() == console_window)
	{
		SetForegroundWindow(tag_import_command_globals.previous_window);
	}
	if (tag_import_command_globals.console_allocated)
	{
		FreeConsole();
		tag_import_command_globals.console_allocated = FALSE;
	}
}

bool import_command_exec(CString command, bool use_release, import_output_generator* output_generator)
{
	HANDLE read_pipe_inheritable;
	HANDLE write_pipe;
	HANDLE read_pipe;
	SECURITY_ATTRIBUTES security_attributes = { sizeof(security_attributes), NULL, TRUE };

	CreatePipe(&read_pipe_inheritable, &write_pipe, &security_attributes, 0);
	DuplicateHandle(GetCurrentProcess(), read_pipe_inheritable, GetCurrentProcess(), &read_pipe, 0, FALSE, DUPLICATE_SAME_ACCESS);
	CloseHandle(read_pipe_inheritable);

	STARTUPINFO startup_info;

	csmemset(&startup_info, 0, sizeof(startup_info));
	startup_info.cb = sizeof(startup_info);
	startup_info.dwFlags = STARTF_USESTDHANDLES;
	startup_info.hStdOutput = write_pipe;
	startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	startup_info.hStdError = write_pipe;

	char command_line[256];

	strcpy(command_line, use_release ? "bin\\toolrelease " : "tool ");

	strcat(command_line, command);

	PROCESS_INFORMATION process_information;

	CreateProcess(NULL, command_line, NULL, NULL, TRUE, 0, NULL, NULL, &startup_info, &process_information);
	CloseHandle(write_pipe);

	HANDLE process = process_information.hProcess;

	if (process != INVALID_HANDLE_VALUE)
	{
		SetConsoleTitle(command);

		HANDLE console_output = GetStdHandle(STD_OUTPUT_HANDLE);
		std::vector<char> output;
		char buffer[256];
		DWORD bytes_read = 0;
		DWORD bytes_written;

		while (WaitForSingleObject(process, 0) == WAIT_TIMEOUT)
		{
			if (ReadFile(read_pipe, buffer, sizeof(buffer), &bytes_read, NULL) && bytes_read)
			{
				output.insert(output.end(), buffer, buffer + bytes_read);
				WriteConsole(console_output, buffer, bytes_read, &bytes_written, NULL);
			}
		}
		while (ReadFile(read_pipe, buffer, sizeof(buffer), &bytes_read, NULL) && bytes_read > 0)
		{
			output.insert(output.end(), buffer, buffer + bytes_read);
			WriteConsole(console_output, buffer, bytes_read, &bytes_written, NULL);
		}
		if (output_generator && output.size())
		{
			output.push_back('\0');

			char* line = &output[0];

			do
			{
				char* line_end = strpbrk(line, "\r\n");

				if (line_end)
				{
					while (*line_end == '\r')
					{
						*line_end++ = '\0';
					}
				}
				if (!line_end || *line_end == '\n')
				{
					output_generator->add_error_message(line);
					if (line_end)
					{
						line_end++;
					}
				}
				line = line_end;
			} while (line);
		}
	}
	CloseHandle(read_pipe);

	return true;
}
