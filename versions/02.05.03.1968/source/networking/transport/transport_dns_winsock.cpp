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

#ifdef _XBOX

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

#else

/* ---------- code */

bool transport_dns_name_to_address(dns_result *result)
{
	bool success = false;

	if (transport_network_available())
	{
		match_assert(THIS_FILE, 69, result != NULL);

		csmemset(result->addresses, 0, sizeof(result->addresses));

		hostent *host = gethostbyname(result->name);
		if (host != NULL)
		{
			for (short i = 0; i < k_maximum_dns_addresses && host->h_addr_list[i] != NULL; i++)
			{
				transport_address *address;

				if (host->h_addrtype == AF_INET)
				{
					in_addr const *ipv4_address = (in_addr const *)host->h_addr_list[i];

					address = &result->addresses[i];
					address->address.ipv4_address = SWAP4(ipv4_address->S_un.S_addr);
					address->address_length = IPV4_ADDRESS_LENGTH;
				}
				else if (host->h_addrtype == AF_INET6)
				{
					in6_addr const *ipv6_address = (in6_addr const *)host->h_addr_list[i];

					address = &result->addresses[i];
					address->address.ipv6_address[0] = SWAP2(ipv6_address->s6_words[0]);
					address->address.ipv6_address[1] = SWAP2(ipv6_address->s6_words[1]);
					address->address.ipv6_address[2] = SWAP2(ipv6_address->s6_words[2]);
					address->address.ipv6_address[3] = SWAP2(ipv6_address->s6_words[3]);
					address->address.ipv6_address[4] = SWAP2(ipv6_address->s6_words[4]);
					address->address.ipv6_address[5] = SWAP2(ipv6_address->s6_words[5]);
					address->address.ipv6_address[6] = SWAP2(ipv6_address->s6_words[6]);
					address->address.ipv6_address[7] = SWAP2(ipv6_address->s6_words[7]);
					address->address_length = IPV6_ADDRESS_LENGTH;
				}
				else
				{
					break;
				}

				if (transport_address_valid(address))
				{
					success = true;
				}
			}
		}
	}

	return success;
}

#endif // _XBOX
