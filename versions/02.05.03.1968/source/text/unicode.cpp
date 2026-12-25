/* ---------- headers */

#include "cseries/cseries.h"
#include "text/unicode.h"
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

/* ---------- code */

wchar_t *ustrchr(wchar_t const *string, wchar_t c)
{
	wchar_t *result = wcschr(string, c);

	return result;
}

int uisalpha(wchar_t c)
{
	return iswalpha(c);
}

int uisupper(wchar_t c)
{
	return iswupper(c);
}

int uislower(wchar_t c)
{
	return iswlower(c);
}

int uisdigit(wchar_t c)
{
	return iswdigit(c);
}

int uisxdigit(wchar_t c)
{
	return iswxdigit(c);
}

int uisspace(wchar_t c)
{
	return iswspace(c);
}

int uispunct(wchar_t c)
{
	return iswpunct(c);
}

int uisalnum(wchar_t c)
{
	return iswalnum(c);
}

int uisprint(wchar_t c)
{
	return iswprint(c);
}

int uisgraph(wchar_t c)
{
	return iswgraph(c);
}

int uiscntrl(wchar_t c)
{
	return iswcntrl(c);
}

int utolower(wchar_t c)
{
	return towlower(c);
}

wchar_t *utmpnam(wchar_t *string)
{
	return _wtmpnam(string);
}
