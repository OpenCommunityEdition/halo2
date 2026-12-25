/* ---------- headers */

#include "cseries/cseries_platform.h"
#include "source_safe/ssauto.h"

#include "cseries/cseries.h"
#include "source_safe/cVSSItem.h"

#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\source_safe\\cVSSItem.cpp"

enum
{
	MAXIMUM_ERROR_LENGTH = 256
};

/* ---------- code */

cVSSItem::cVSSItem(IVSSItem *pItem)
{
	match_assert(THIS_FILE, 21, pItem);

	m_pItem = pItem;
}

void cVSSItem::LocalPath(char **ppchPath)
{
	BSTR bStr;
	char *lStr;

	match_assert(THIS_FILE, 89, m_pItem);

	m_pItem->get_LocalSpec(&bStr);
	BSTRToNewLPTSTR(bStr, &lStr);
	match_assert(THIS_FILE, 92, lStr);

	*ppchPath = lStr;
	SysFreeString(bStr);
}

char *cVSSItem::GetLatest(void)
{
	char *pchError = NULL;
	char *pchPath;

	LocalPath(&pchPath);

	if (pchPath)
	{
		BSTR bPath = NULL;

		match_assert(THIS_FILE, 249, m_pItem);

		LPCTSTRToNewBSTR(&bPath, pchPath);

		if (m_pItem->Get(&bPath, 0) != S_OK)
		{
			pchError = new char[MAXIMUM_ERROR_LENGTH];
			sprintf(pchError, "ERROR: getting latest file for file %s", pchPath);
		}

		if (bPath)
		{
			SysFreeString(bPath);
		}

		delete[] pchPath;
	}
	else
	{
		pchError = new char[MAXIMUM_ERROR_LENGTH];
		sprintf(pchError, "ERROR: could not generate local path name");
	}

	return pchError;
}
