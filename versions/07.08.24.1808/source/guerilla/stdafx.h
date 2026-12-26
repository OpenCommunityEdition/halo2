#ifndef __STDAFX_H__
#define __STDAFX_H__
#pragma once

/* ---------- constants */

#define VC_EXTRALEAN

// 2007 is a Unicode program, 2004 was not
#define UNICODE
#define _UNICODE

// the iterators of the standard library check their ranges, but do not register with their containers
#ifndef SAPIEN_BUILD
#define _HAS_ITERATOR_DEBUGGING 0
#endif

#define WINVER 0x0500
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#define _WIN32_WINDOWS 0x0410
#define _WIN32_IE 0x0500

// as in cseries.h, but MFC includes the standard library first: the checks of its containers end with an empty loop
#define __analysis_assume(expression) do { } while (0)

/* ---------- headers */

#include <new>
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxdtctl.h>
#include <afxcmn.h>
#include <afxtempl.h>
#include <atlbase.h>

#include "cseries/cseries.h"

/* ---------- macros */

// the Platform SDK of 2007 cuts off the bits above the part, ours does not
#undef HIWORD
#undef HIBYTE
#define HIWORD(value) ((WORD)((((DWORD_PTR)(value)) >> 16) & 0xffff))
#define HIBYTE(value) ((BYTE)((((DWORD_PTR)(value)) >> 8) & 0xff))

// MFC's ASSERT and DEBUG_NEW with the line of the original
#define match_afx_assert(file, line, expression) ((void)((expression) || !::AfxAssertFailedLine(file, line) || (AfxDebugBreak(), 0)))
#ifdef SAPIEN_BUILD
#define match_debug_new(line) new
#else
#define match_debug_new(line) new(THIS_FILE, line)
#endif

#endif // __STDAFX_H__
