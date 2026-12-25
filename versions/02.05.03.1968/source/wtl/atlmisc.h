// Windows Template Library - WTL version 7.0
// Copyright (C) 1997-2002 Microsoft Corporation
// All rights reserved.
//
// This file is a part of the Windows Template Library.
// The code and information is provided "as-is" without
// warranty of any kind, either expressed or implied.

#ifndef __ATLMISC_H__
#define __ATLMISC_H__
#pragma once

/* The part of WTL's atlmisc.h that is needed here: a string from wide characters. */

#include "cseries/cseries.h"
#include "cseries/cseries_platform.h"
#include <new>
#include <string.h>

#ifndef ATLTRY
#define ATLTRY(x) try { x; } catch (...) {}
#endif

namespace WTL
{

/////////////////////////////////////////////////////////////////////////////
// CString - String class

struct CStringData
{
	long nRefs;     // reference count
	int nDataLength;
	int nAllocLength;
	// TCHAR data[nAllocLength]

	TCHAR* data()
	{ return (TCHAR*)(this + 1); }
};

// Globals

// For an empty string, m_pchData will point here
// (note: avoids special case of checking for NULL m_pchData)
// empty string data (and locked)
__declspec(selectany) int rgInitData[] = { -1, 0, 0, 0 };
__declspec(selectany) CStringData* _atltmpDataNil = (CStringData*)&rgInitData;
__declspec(selectany) LPCTSTR _atltmpPchNil = (LPCTSTR)(((BYTE*)&rgInitData) + sizeof(CStringData));

class CString
{
public:
// Constructors
	CString(LPCWSTR lpsz);
	~CString();

// Attributes & Operations
	operator LPCTSTR() const
	{ return m_pchData; }

	void ReleaseBuffer(int nNewLength = -1);

// Implementation
protected:
	LPTSTR m_pchData;   // pointer to ref counted string data

	CStringData* GetData() const
	{ return ((CStringData*)m_pchData) - 1; }

	void Init();
	BOOL AllocBuffer(int nLen);
	void Release();
	void CopyBeforeWrite();

	static const CString& __stdcall _GetEmptyString();
	static int __cdecl _wcstombsz(char* mbstr, const wchar_t* wcstr, size_t count);
};

inline const CString& __stdcall CString::_GetEmptyString()
{ return *(CString*)&_atltmpPchNil; }

inline void CString::Init()
{ m_pchData = _GetEmptyString().m_pchData; }

inline CString::~CString()
// free any attached data
{
	if (GetData() != _atltmpDataNil)
	{
		if (InterlockedDecrement(&GetData()->nRefs) <= 0)
			delete[] (BYTE*)GetData();
	}
}

inline BOOL CString::AllocBuffer(int nLen)
// always allocate one extra character for '\0' termination
// assumes [optimistically] that data length will equal allocation length
{
	if (nLen == 0)
	{
		Init();
	}
	else
	{
		CStringData* pData = NULL;
		ATLTRY(pData = (CStringData*)new BYTE[sizeof(CStringData) + (nLen + 1) * sizeof(TCHAR)]);
		if (pData == NULL)
			return FALSE;

		pData->nRefs = 1;
		pData->data()[nLen] = '\0';
		pData->nDataLength = nLen;
		pData->nAllocLength = nLen;
		m_pchData = pData->data();
	}
	return TRUE;
}

inline void CString::Release()
{
	if (GetData() != _atltmpDataNil)
	{
		if (InterlockedDecrement(&GetData()->nRefs) <= 0)
			delete[] (BYTE*)GetData();
		Init();
	}
}

inline void CString::CopyBeforeWrite()
{
	if (GetData()->nRefs > 1)
	{
		CStringData* pData = GetData();
		Release();
		if (AllocBuffer(pData->nDataLength))
			csmemcpy(m_pchData, pData->data(), (pData->nDataLength + 1) * sizeof(TCHAR));
	}
}

inline int __cdecl CString::_wcstombsz(char* mbstr, const wchar_t* wcstr, size_t count)
{
	if (count == 0 && mbstr != NULL)
		return 0;

	int result = ::WideCharToMultiByte(CP_ACP, 0, wcstr, -1, mbstr, count, NULL, NULL);
	if (result > 0)
		mbstr[result - 1] = 0;
	return result;
}

inline CString::CString(LPCWSTR lpsz)
{
	Init();
	int nSrcLen = lpsz != NULL ? wcslen(lpsz) : 0;
	if (nSrcLen != 0)
	{
		if (AllocBuffer(nSrcLen * 2))
		{
			_wcstombsz(m_pchData, lpsz, (nSrcLen * 2) + 1);
			ReleaseBuffer();
		}
	}
}

inline void CString::ReleaseBuffer(int nNewLength)
{
	CopyBeforeWrite();  // just in case GetBuffer was not called

	if (nNewLength == -1)
		nNewLength = lstrlen(m_pchData); // zero terminated

	GetData()->nDataLength = nNewLength;
	m_pchData[nNewLength] = '\0';
}

}; //namespace WTL

#endif // __ATLMISC_H__
