#ifndef __COMMUNICATION_PACKET_MANAGER_H__
#define __COMMUNICATION_PACKET_MANAGER_H__
#pragma once

/* ---------- headers */

#include "memory/data_packet_groups.h"

/* ---------- constants */

enum
{
	k_maximum_communication_packet_header_length = 31,
	k_maximum_encoded_communication_packet_size = 1024,
	k_maximum_communication_payload_size = 0x10000
};

/* ---------- types */

typedef void (*communication_packet_proc)(long packet_type, void const *packet, long payload_size, void const *payload);

/* Sends packets with a payload over a connection of bytes and finds them again in it. A packet begins with ">tag:SIZE:PAYLOAD/". */
class c_communication_packet_manager
{
public:
	c_communication_packet_manager(char const *name, data_packet_group_definition *packet_group, unsigned long signature, long version, communication_packet_proc packet_proc);

	bool encode_packet(long packet_type, void *packet, long payload_size, void const *payload, void *out_packet_buffer, long *out_packet_length, long maximum_packet_length);
	bool receive(char const *buffer, long buffer_length);

private:
	void reset()
	{
		m_header_length = NONE;
		m_packet_total_size = 0;
		m_packet_payload_size = 0;
		m_packet_received = 0;
	}

	char const *m_name;
	data_packet_group_definition *m_packet_group;
	unsigned long m_signature;
	long m_version;
	communication_packet_proc m_packet_proc;
	long m_header_length;
	char m_header[k_maximum_communication_packet_header_length + 1];
	long m_packet_total_size;
	long m_packet_payload_size;
	long m_packet_received;
	char m_packet[k_maximum_encoded_communication_packet_size + k_maximum_communication_payload_size];
};

#endif // __COMMUNICATION_PACKET_MANAGER_H__
