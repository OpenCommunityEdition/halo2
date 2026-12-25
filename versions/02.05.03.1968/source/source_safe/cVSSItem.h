#ifndef __CVSSITEM_H__
#define __CVSSITEM_H__
#pragma once

/* ---------- forward declarations */

struct IVSSItem;

/* ---------- classes */

/* A file or project in the SourceSafe database. Comes from cVSS::GetItem(). */
class cVSSItem
{
	friend class cVSS;

public:
	/* both return a new string, which the caller deletes; GetLatest() returns NULL or an error message */
	void LocalPath(char **ppchPath);
	char *GetLatest(void);

private:
	cVSSItem(IVSSItem *pItem);

	IVSSItem *m_pItem;
};

/* ---------- prototypes/CVSS.CPP */

long BSTRToNewLPTSTR(unsigned short *bStr, char **pszStr);
long LPCTSTRToNewBSTR(unsigned short **pbStr, char const *szStr);

#endif // __CVSSITEM_H__
