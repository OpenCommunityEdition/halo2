/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_address.h"
#include "networking/transport/transport_private.h"

/* ---------- public code */

bool transport_address_valid(
	transport_address const *address)
{
	bool valid = false;

	if (address != NULL)
	{
		switch (address->address_length)
		{
		case IPV4_ADDRESS_LENGTH:
			valid = address->address.ipv4_address != 0;
			break;

		case IPV6_ADDRESS_LENGTH:
			for (long address_word_index = 0; address_word_index < (long)NUMBEROF(address->address.ipv6_address); address_word_index++)
			{
				if (address->address.ipv6_address[address_word_index] != 0)
				{
					valid = true;
					break;
				}
			}
			break;

		case -1:
			valid = address->address.file_socket_name != NULL;
			break;
		}
	}

	return valid;
}
