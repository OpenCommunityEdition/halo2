/* ---------- headers */

#include "stdafx.h"
#include "guerilla/shell_helpers.h"
#include "cseries/cseries.h"

#include <atlbase.h>
#include <comutil.h>
#include <shlwapi.h>

/* ---------- code */

void shell_free_memory(void* memory)
{
	CComPtr<IMalloc> allocator;

	SHGetMalloc(&allocator);
	allocator->Free(memory);
}

bool path_matches_path_filter(bool directory, CString path, CString filter)
{
	bool matches = true;

	if (directory)
	{
		CString filter_copy = filter;
		csstrtok_data token_data;

		for (char* token = csstrtok(filter_copy.GetBuffer(filter_copy.GetLength() + 1), "|", false, &token_data); token && *token; token = csstrtok(NULL, "|", false, &token_data))
		{
			char full_path[MAX_PATH + 1];

			csstrnzcpy(full_path, path, sizeof(full_path));
			PathAppend(full_path, token);
			matches = PathFileExists(full_path) != FALSE;
			if (matches)
			{
				break;
			}
		}
		filter_copy.ReleaseBuffer();
	}
	else
	{
		matches = filter.IsEmpty() || PathMatchSpec(path, filter);
	}

	return matches;
}

LPITEMIDLIST shell_pidl_from_full_path(CString path)
{
	LPITEMIDLIST pidl = NULL;

	if (!path.IsEmpty())
	{
		CComPtr<IShellFolder> desktop;

		SHGetDesktopFolder(&desktop);

		_bstr_t display_name(path.AllocSysString());

		desktop->ParseDisplayName(NULL, NULL, display_name, NULL, &pidl, NULL);
	}

	return pidl;
}

CString shell_path_from_pidl(IShellFolder* folder, LPCITEMIDLIST pidl)
{
	CString path;

	if (folder)
	{
		STRRET name;

		folder->GetDisplayNameOf(pidl, SHGDN_FORPARSING, &name);
		switch (name.uType)
		{
		case STRRET_WSTR:
			path = name.pOleStr;
			shell_free_memory(name.pOleStr);
			break;
		case STRRET_CSTR:
			path = name.cStr;
			break;
		}
	}

	return path;
}
