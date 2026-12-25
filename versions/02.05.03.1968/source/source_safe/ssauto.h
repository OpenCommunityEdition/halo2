#ifndef __SSAUTO_H__
#define __SSAUTO_H__
#pragma once

/* The automation interfaces of Visual SourceSafe 6.0. */

/* ---------- headers */

#include <oaidl.h>

/* ---------- forward declarations */

struct IVSSCheckouts;
struct IVSSItems;
struct IVSSUser;
struct IVSSUsers;
struct IVSSVersions;

/* ---------- interfaces */

struct IVSSItem : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE get_Spec(BSTR *pSpec) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Binary(VARIANT_BOOL *pbBinary) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Binary(VARIANT_BOOL bBinary) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Deleted(VARIANT_BOOL *pbDeleted) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Deleted(VARIANT_BOOL bDeleted) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Type(int *piType) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_LocalSpec(BSTR *pLocalSpec) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_LocalSpec(BSTR LocalSpec) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Name(BSTR *pName) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_Name(BSTR Name) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Parent(IVSSItem **ppIParent) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VersionNumber(long *piVersion) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Items(VARIANT_BOOL IncludeDeleted, IVSSItems **ppIItems) = 0;
	virtual HRESULT STDMETHODCALLTYPE Get(BSTR *Local, long iFlags) = 0;
};

struct IVSSDatabase : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE Open(BSTR SrcSafeIni, BSTR Username, BSTR Password) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_SrcSafeIni(BSTR *pIniPath) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_DatabaseName(BSTR *pName) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Username(BSTR *pUsername) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_CurrentProject(BSTR *pPath) = 0;
	virtual HRESULT STDMETHODCALLTYPE put_CurrentProject(BSTR Path) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VSSItem(BSTR Spec, VARIANT_BOOL Deleted, IVSSItem **ppIItem) = 0;
};

#endif // __SSAUTO_H__
