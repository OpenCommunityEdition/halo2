#ifndef __STDAFX_H__
#define __STDAFX_H__
#pragma once

/* as in cseries.h, before the first system header */
#define __analysis_assume(expression) do { } while (0)

/* ---------- headers */

/* 2007 is a Unicode program, 2004 was not */
#define UNICODE
#define _UNICODE

#define WINVER 0x0501
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#define _WIN32_IE 0x0501
#define _ATL_USE_DDX_FLOAT

/* CString is that of ATL, and so are CPoint, CSize and CRect */
#define _WTL_NO_CSTRING
#define _WTL_NO_WTYPES

#include <winsock2.h>

/* as in the Windows SDK of 2007: TVITEMEX has three more members */
#define iIntegral iIntegral; UINT uStateEx; HWND hwnd; int iExpandedImage
#include <commctrl.h>
#undef iIntegral

/* as in the Windows SDK of 2007 */
#undef HIWORD
#undef HIBYTE
#define HIWORD(l) ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xffff))
#define HIBYTE(w) ((BYTE)((((DWORD_PTR)(w)) >> 8) & 0xff))
#undef HRESULT_FROM_WIN32
__inline HRESULT HRESULT_FROM_WIN32(long x)
{
	return x <= 0 ? (HRESULT)x : (HRESULT)((x & 0x0000FFFF) | (FACILITY_WIN32 << 16) | 0x80000000);
}

#include <atlbase.h>
#include <atlmem.h>
#include <atltypes.h>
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

#include <map>
#include <vector>

#include "cseries/cseries.h"
#include "cseries/cseries_platform.h"

/* ---------- macros */

/* The original file and line are spelled out, as in match_assert: ATLASSERT and END_MSG_MAP take __FILE__ and __LINE__. */
#define match_atlassert(file, line, expression) \
	(void)((!!(expression)) || (1 != _CrtDbgReportW(_CRT_ASSERT, _CRT_WIDE(file), line, NULL, _CRT_WIDE(#expression))) || (_CrtDbgBreak(), 0))

#define match_end_msg_map(file, line) \
			break; \
		default: \
			ATL::CTraceFileAndLineInfo(file, line)(ATL::atlTraceWindowing, 0, _T("Invalid message map ID (%i)\n"), dwMsgMapID); \
			match_atlassert(file, line, FALSE); \
			break; \
		} \
		return FALSE; \
	}

#endif // __STDAFX_H__
