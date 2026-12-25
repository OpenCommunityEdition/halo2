#ifndef __SSAUTO_H__
#define __SSAUTO_H__
#pragma once

/* The parts of the automation interfaces of Visual SourceSafe that tool uses. The places of the other functions in the
	virtual tables are only counted. */

/* ---------- headers */

#include <oaidl.h>

/* ---------- interfaces */

struct IVSSItem : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE unused_7(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_8(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_9(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_10(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_11(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_12(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_LocalSpec(BSTR *local_path) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_14(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_15(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_16(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_17(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_18(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_19(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE Get(BSTR *local_path, long flags) = 0;
};

struct IVSSDatabase : public IDispatch
{
	virtual HRESULT STDMETHODCALLTYPE Open(BSTR ini_path, BSTR user_name, BSTR password) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_8(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_9(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_10(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_11(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE unused_12(void) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_VSSItem(BSTR path, VARIANT_BOOL deleted, IVSSItem **item) = 0;
};

#endif // __SSAUTO_H__
