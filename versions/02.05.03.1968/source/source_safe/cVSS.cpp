/* ---------- headers */

#define _WIN32_DCOM

#include "cseries/cseries_platform.h"
#include "source_safe/ssauto.h"

#include <comdef.h>
#include <new>
#include <ole2.h>

#include "cseries/cseries.h"
#include "source_safe/cVSS.h"
#include "source_safe/cVSSItem.h"
#include "tag_files/files.h"

#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\source_safe\\cVSS.cpp"

enum
{
	MAXIMUM_ERROR_LENGTH = 256
};

/* the length in front of the characters, in bytes: enough for a string of multibyte characters */
#define BSTR_BYTE_LENGTH(string) (((long const *)(string))[-1])

extern "C" const IID IID_IVSSDatabase = { 0x2A0DE0E2, 0x2E9F, 0x11D0, { 0x92, 0x36, 0x00, 0xAA, 0x00, 0xA1, 0xEB, 0x95 } };

/* ---------- globals */

boost::scoped_ptr<cVSS> cVSS::m_gpcvssVSS;

/* ---------- code */

char *cVSS::Login(char const *pchIniPath, char const *pchUserName, char const *pchPassword)
{
	CLSID clsid;
	IClassFactory *pClf;
	IVSSDatabase *pVdb;
	char *pchError;

	match_assert(THIS_FILE, 132, pchIniPath && pchUserName && pchPassword);

	_bstr_t bPath(pchIniPath);
	_bstr_t bName(pchUserName);
	_bstr_t bPasswd(pchPassword);

	Logoff();

	match_assert(THIS_FILE, 147, (!bPath) == false);
	match_assert(THIS_FILE, 148, (!bName) == false);
	match_assert(THIS_FILE, 149, (!bPasswd)== false);

	OleInitialize(NULL);

	if (CLSIDFromProgID(L"SourceSafe", &clsid) == S_OK)
	{
		if (CoGetClassObject(clsid, CLSCTX_ALL, NULL, IID_IClassFactory, (void **)&pClf) == S_OK)
		{
			if (pClf->CreateInstance(NULL, IID_IVSSDatabase, (void **)&pVdb) == S_OK)
			{
				if (pVdb->Open(bPath, bName, bPasswd) == S_OK)
				{
					match_assert(THIS_FILE, 160, !m_gpcvssVSS.get());

					m_gpcvssVSS.reset(new cVSS(pVdb, pClf));
					SaveLogin(pchIniPath, pchUserName, pchPassword);

					return NULL;
				}

				pchError = new char[MAXIMUM_ERROR_LENGTH];
				sprintf(pchError, "LOGIN FAILED! INI:%s, USER:%s, PASSWD%s", pchIniPath, pchUserName, pchPassword);
				pVdb->Release();
			}
			else
			{
				pchError = new char[MAXIMUM_ERROR_LENGTH];
				sprintf(pchError, "Could not create database instance.");
			}

			pClf->Release();
		}
		else
		{
			pchError = new char[MAXIMUM_ERROR_LENGTH];
			sprintf(pchError, "Could not get class object.");
		}
	}
	else
	{
		pchError = new char[MAXIMUM_ERROR_LENGTH];
		sprintf(pchError, "Could not initialize class id from program ID \"SourceSafe\"");
	}

	OleUninitialize();

	return pchError;
}

cVSS::cVSS(IVSSDatabase *pVdb, IClassFactory *pClf)
{
	match_assert(THIS_FILE, 208, pVdb);
	match_assert(THIS_FILE, 209, pClf);

	m_pVdb = pVdb;
	m_pClf = pClf;
}

cVSS::~cVSS()
{
	match_assert(THIS_FILE, 217, m_pVdb);
	match_assert(THIS_FILE, 218, m_pClf);

	m_pVdb->Release();
	m_pClf->Release();
}

void cVSS::SaveLogin(char const *pchIniPath, char const *pchUserName, char const *pchPassword)
{
	file_reference file;
	char file_name[k_maximum_filename_length];
	FILE *stream;

	file_reference_create_from_path(&file, "prefs\\vss_login.config", false);
	file_reference_get_name(&file, FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), file_name);

	if (!file_exists(&file))
	{
		file_create_parent_directories_if_not_present(&file);
	}

	stream = fopen(file_name, "w");
	if (stream)
	{
		char ini_path[m_kBufferSize];
		char user_name[m_kBufferSize];
		char password[m_kBufferSize];

		match_assert(THIS_FILE, 243, strlen(pchIniPath) < m_kBufferSize);
		match_assert(THIS_FILE, 244, strlen(pchUserName) < m_kBufferSize);
		match_assert(THIS_FILE, 245, strlen(pchPassword) < m_kBufferSize);

		strcpy(ini_path, pchIniPath);
		strcpy(user_name, pchUserName);
		strcpy(password, pchPassword);

		fwrite(ini_path, sizeof(char), m_kBufferSize, stream);
		fwrite(user_name, sizeof(char), m_kBufferSize, stream);
		fwrite(password, sizeof(char), m_kBufferSize, stream);
		fclose(stream);
	}
}

void cVSS::Logoff(void)
{
	m_gpcvssVSS.reset();
}

bool cVSS::LoggedOn(void)
{
	return m_gpcvssVSS.get() != NULL;
}

cVSSItem *cVSS::GetItem(char const *itemName)
{
	IVSSItem *pItem = NULL;

	match_assert(THIS_FILE, 300, itemName);

	_bstr_t bPath(itemName);
	match_assert(THIS_FILE, 303, (!bPath) == false);

	if (m_gpcvssVSS.get())
	{
		match_assert(THIS_FILE, 307, m_gpcvssVSS->m_pVdb);

		if (m_gpcvssVSS->m_pVdb->get_VSSItem(bPath, false, &pItem) == S_OK && pItem)
		{
			return new cVSSItem(pItem);
		}
	}

	return NULL;
}

long BSTRToNewLPTSTR(BSTR bStr, char **pszStr)
{
	*pszStr = new char[BSTR_BYTE_LENGTH(bStr) + 1];
	if (!*pszStr)
	{
		return E_OUTOFMEMORY;
	}

	return WideCharToMultiByte(CP_ACP, 0, bStr, -1, *pszStr, BSTR_BYTE_LENGTH(bStr) + 1, NULL, NULL) ? S_OK : E_FAIL;
}

long LPCTSTRToNewBSTR(BSTR *pbStr, char const *szStr)
{
	long length;
	wchar_t *wide_string;

	match_assert(THIS_FILE, 446, szStr != NULL);

	length = strlen(szStr);
	if (!*szStr)
	{
		*pbStr = SysAllocString(L"");
		return *pbStr ? S_OK : E_OUTOFMEMORY;
	}

	wide_string = new wchar_t[length + 1];
	if (!wide_string)
	{
		return E_OUTOFMEMORY;
	}

	if (!MultiByteToWideChar(CP_ACP, 0, szStr, length + 1, wide_string, length + 1))
	{
		delete[] wide_string;
		return E_FAIL;
	}

	*pbStr = SysAllocString(wide_string);
	if (!*pbStr)
	{
		delete[] wide_string;
		return E_OUTOFMEMORY;
	}

	delete[] wide_string;
	return S_OK;
}
