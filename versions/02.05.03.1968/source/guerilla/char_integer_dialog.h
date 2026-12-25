#ifndef __CHAR_INTEGER_DIALOG_H__
#define __CHAR_INTEGER_DIALOG_H__
#pragma once

/* ---------- headers */

#include "guerilla/FieldCEdit.h"
#include "guerilla/field_dialog_named_with_units.h"

/* ---------- types */

class char_integer_dialog : public field_dialog_named_with_units
{
	DECLARE_DYNCREATE(char_integer_dialog)

public:
	char_integer_dialog();
	virtual ~char_integer_dialog();

	virtual BOOL create(CWnd* parent, field_information* field);

protected:
	virtual void DoDataExchange(CDataExchange* data_exchange);

	DECLARE_MESSAGE_MAP()

	FieldCEdit value_control;
};

#endif // __CHAR_INTEGER_DIALOG_H__
