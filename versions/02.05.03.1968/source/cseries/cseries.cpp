/* ---------- headers */

#include <xtl.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cseries/cseries.h"
#include "memory/byte_swapping.h"
#include "memory/crc.h"

/* ---------- code */

#ifdef DEBUG

#undef memcmp

#endif

int csstrnicmp(char const *s1, char const *s2, unsigned int count);

char *csstristr(char const *haystack, char const *needle)
{
	char c;
	char sc;
	unsigned int len;

	if ((c = *needle++) != '\0')
	{
		len = strlen(needle);

		do
		{
			do
			{
				if ((sc = *haystack++) == '\0')
				{
					return NULL;
				}
			} while (tolower(sc) != tolower(c));
		} while (csstrnicmp(haystack, needle, len) != 0);

		haystack--;
	}

	return (char *)haystack;
}

unsigned long string_to_tag(char const *s)
{
	unsigned long tag = *(unsigned long const *)s;

	return SWAP4(tag);
}

char *tag_to_string(unsigned long t, char *s)
{
	t = SWAP4(t);
	*(unsigned long *)s = t;
	s[4] = '\0';

	return s;
}

unsigned long string_hash(char const *s)
{
	unsigned long hash;

	crc_new(&hash);
	crc_checksum_buffer(&hash, s, strlen(s));

	return hash;
}

/* From here on these are the functions of the C library. */
#ifdef DEBUG

#undef stricmp
#undef strcmp
#undef strlen
#undef strncmp
#undef strncpy

#endif
