/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "memory/byte_swapping.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_address.h"
#include "networking/transport/transport_dns_winsock.h"
#include "networking/transport/transport_private.h"
#include "networking/transport/transport_security.h"
#include "networking/transport/winsockx.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\networking\\transport\\transport_dns_winsock.cpp"

/* ---------- prototypes */

extern "C"
{
	void __stdcall Sleep(dword dwMilliseconds);
}

/* ---------- code */

bool transport_dns_name_to_address(dns_result *result)
{
	bool success = false;

	if (transport_network_available())
	{
		if (transport_secure_address_pending())
		{
			// the network is not ready yet
		}
		else
		{
			XNDNS *dns;
			int error_code;

			match_assert(THIS_FILE, 37, result != NULL);

			csmemset(result->addresses, 0, sizeof(result->addresses));
			error_code = XNetDnsLookup(result->name, NULL, &dns);
			if (error_code == 0)
			{
				while (dns->iStatus == WSAEINPROGRESS)
				{
					Sleep(10);
				}

				if (dns->iStatus == 0)
				{
					short i = 0;
					short count = (short)MIN(dns->cina, k_maximum_dns_addresses);

					for (; i < count; i++)
					{
						result->addresses[i].address.ipv4_address = SWAP4(dns->aina[i].S_un.S_addr);
						result->addresses[i].address_length = IPV4_ADDRESS_LENGTH;
						if (transport_address_valid(&result->addresses[i]))
						{
							success = true;
						}
					}
				}
			}

			XNetDnsRelease(dns);
		}
	}

	return success;
}

bool transport_dns_address_to_name(dns_result *result)
{
	bool success = false;

	if (transport_network_available())
	{
		error(_error_silent, "reverse dns failed: unavailable on xbox");
	}

	return success;
}
