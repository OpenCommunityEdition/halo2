#ifndef __NUMBER_TEXT_VALIDATORS_H__
#define __NUMBER_TEXT_VALIDATORS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- types */

class CTextValidator
{
public:
	virtual ~CTextValidator()
	{
	}

	virtual bool IsValidText(CString text) = 0;
};

class CRealTextValidator : public CTextValidator
{
public:
	virtual bool IsValidText(CString text)
	{
		TCHAR* end;

		_tcstod(text, &end);
		return (end && !*end) || text == _T(".") || text == _T("-") || text == _T("-.");
	}
};

class CRealFractionTextValidator : public CTextValidator
{
public:
	virtual bool IsValidText(CString text)
	{
		TCHAR* end;
		real value = (real)_tcstod(text, &end);

		return (0.0f <= value && value <= 1.0f && end && !*end) || text == _T(".") || text == _T("-") || text == _T("-.");
	}
};

/* ---------- prototypes */

CTextValidator* get_text_validator(long field_type);

#endif // __NUMBER_TEXT_VALIDATORS_H__
