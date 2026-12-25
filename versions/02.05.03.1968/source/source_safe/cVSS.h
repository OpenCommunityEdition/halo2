#ifndef __CVSS_H__
#define __CVSS_H__
#pragma once

/* ---------- headers */

#include "boost/scoped_ptr.hpp"

/* ---------- forward declarations */

struct IClassFactory;
struct IVSSDatabase;
class cVSSItem;

/* ---------- classes */

/* The connection to the SourceSafe database. */
class cVSS
{
public:
	~cVSS();

	/* returns NULL or an error message, which the caller deletes */
	static char *Login(char const *pchIniPath, char const *pchUserName, char const *pchPassword);
	static void Logoff(void);
	static bool LoggedOn(void);
	static cVSSItem *GetItem(char const *itemName);

private:
	enum
	{
		m_kBufferSize = 1024
	};

	cVSS(IVSSDatabase *pVdb, IClassFactory *pClf);

	static void SaveLogin(char const *pchIniPath, char const *pchUserName, char const *pchPassword);

	IVSSDatabase *m_pVdb;
	IClassFactory *m_pClf;

	static boost::scoped_ptr<cVSS> m_gpcvssVSS;
};

#endif // __CVSS_H__
