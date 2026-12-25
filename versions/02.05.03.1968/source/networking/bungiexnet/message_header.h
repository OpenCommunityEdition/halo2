#ifndef __MESSAGE_HEADER_H__
#define __MESSAGE_HEADER_H__
#pragma once

/* ---------- constants */

enum
{
	NUMBER_OF_MESSAGE_TYPES = 4,
	MESSAGE_FLAG_BITS_MASK = 3,
	_message_type_bit0 = 2,
	_message_size_bit0 = 4,
	MAXIMUM_MESSAGE_SIZE = 0xFFF
};

enum
{
	_message_flag_encrypted_bit = 0,
	_message_flag_new_encryption_key_bit,
	k_number_of_message_flags
};

enum
{
	_byte_order_host = 0,
	_byte_order_network
};

/* ---------- macros */

#define GET_MESSAGE_FLAGS(message) ((unsigned short)((message) & MESSAGE_FLAG_BITS_MASK))
#define GET_MESSAGE_SIZE(message) ((unsigned short)((((message) & 0xFFF0) >> _message_size_bit0) & MAXIMUM_MESSAGE_SIZE))

/* ---------- types */

typedef unsigned short message_header;

/* ---------- prototypes/MESSAGE_HEADER.CPP */

unsigned short *create_message(unsigned char type, void const *data, unsigned short data_size, void *buffer, unsigned short buffer_size);
void build_message_header(unsigned short *msg, unsigned short length, unsigned char type, unsigned char flags);
void byte_swap_message_header(unsigned short *header, int desired_order);

#endif // __MESSAGE_HEADER_H__
