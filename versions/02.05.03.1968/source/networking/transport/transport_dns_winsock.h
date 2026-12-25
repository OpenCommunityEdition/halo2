#ifndef __TRANSPORT_DNS_WINSOCK_H__
#define __TRANSPORT_DNS_WINSOCK_H__
#pragma once

/* ---------- types */

struct dns_result;

/* ---------- prototypes/TRANSPORT_DNS_WINSOCK.CPP */

bool transport_dns_name_to_address(dns_result *);
bool transport_dns_address_to_name(dns_result *);

#endif // __TRANSPORT_DNS_WINSOCK_H__
