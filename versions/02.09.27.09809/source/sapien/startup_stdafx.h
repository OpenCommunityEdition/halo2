#ifndef __STDAFX_H__
#define __STDAFX_H__
#pragma once

/* The precompiled header of editor_ugly_startup_wtl.cpp, which belongs to the program and not to the library of the editor's other files: the
inline functions of ATL call malloc and free here, debug_malloc and debug_free there (sapien/stdafx.h). The file's own name is a guess. */

/* ---------- headers */

#define WINVER 0x0500
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#define _WIN32_IE 0x0400
#define _ATL_USE_DDX_FLOAT
#define _WTL_NO_CSTRING

#include <atlbase.h>
#include <atlapp.h>

extern CAppModule _Module;

#include <atlstr.h>
#include <atlwin.h>
#include <atlframe.h>
#include <atlctrls.h>
#include <atlctrlw.h>
#include <atldlgs.h>
#include <atlsplit.h>
#include <atlscrl.h>
#include <atlmisc.h>
#include <atlcrack.h>
#include <atlddx.h>

#endif // __STDAFX_H__
