/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/crc.h"

/* ---------- constants */

enum
{
	CRC_NEW = -1,
	CRC_TABLE_SIZE = 256,
	CRC32_POLYNOMIAL = 0xEDB88320
};

/* ---------- prototypes */

void build_crc_table(unsigned long *crc_table);

/* ---------- public code */

void crc_new(unsigned long *crc_reference)
{
	*crc_reference = CRC_NEW;
}

/* ---------- private code */

void build_crc_table(unsigned long *crc_table) // static, but nothing calls it yet
{
	for (short index = 0; index < CRC_TABLE_SIZE; index++)
	{
		unsigned long crc = index;

		for (short round = 0; round < 8; round++)
		{
			crc = (crc & 1) ? ((crc >> 1) ^ CRC32_POLYNOMIAL) : (crc >> 1);
		}

		crc_table[index] = crc;
	}
}
