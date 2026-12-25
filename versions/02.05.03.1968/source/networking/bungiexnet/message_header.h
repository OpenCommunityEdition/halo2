#ifndef __MESSAGE_HEADER_H__
#define __MESSAGE_HEADER_H__
#pragma once

/* ---------- types */

/* ---------- prototypes/MESSAGE_HEADER.CPP */

unsigned short *create_message(unsigned char type, void const *data, unsigned short data_size, void *buffer, unsigned short buffer_size);
void build_message_header(unsigned short *msg, unsigned short length, unsigned char type, unsigned char flags);
void byte_swap_message_header(unsigned short *header, int desired_order);

#endif // __MESSAGE_HEADER_H__
