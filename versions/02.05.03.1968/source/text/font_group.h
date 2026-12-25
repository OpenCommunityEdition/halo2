#ifndef __FONT_GROUP_H__
#define __FONT_GROUP_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/files.h"

/* ---------- constants */

enum
{
	k_font_version = 0xF0000001,
	k_font_maximum_kerned_character = 255,
	k_font_maximum_number_of_kerning_pairs = 96,
	k_font_character_maximum_bitmap_width = 128,
	k_font_character_maximum_bitmap_height = 128,
	k_font_maximum_packed_byte_count = 4096
};

enum font_id
{
	_font_id_fallback = -2,
	_invalid_font = NONE,
	_terminal_font = 0,
	_body_text_font,
	_title_font,
	_super_large_font,
	_large_body_text_font,
	_split_screen_hud_message_font,
	PUBLIC_FONT_ID_COUNT
};

/* A font file: several font ids can share one. */
enum e_font_index
{
	_font_index_fallback = -2,
	_font_index_none = NONE,
	_first_font_index = 0,
	k_maximum_font_index_count = 10
};

/* ---------- types */

/* Sorted by first character, then by second character. */
struct s_kerning_pair
{
	byte first_character;
	byte second_character;
	short offset;
};

struct font_header
{
	long version;
	short ascending_height;
	short descending_height;
	short leading_height;
	short leading_width;
	long character_count;
	long maximum_packed_character_size;
	long maximum_unpacked_character_size;
	long total_packed_character_size;
	long total_unpacked_character_size;
	long kerning_pair_count;
	s_kerning_pair kerning_pairs[k_font_maximum_number_of_kerning_pairs];

	/* the characters that are the first of a kerning pair */
	unsigned long kerned_first_characters[BIT_VECTOR_SIZE_IN_LONGS(k_font_maximum_kerned_character + 1)];
};

/* What the rasterizer keeps with a character: its place in the hardware character cache. */
struct font_hardware_hook
{
	long hardware_character_index;
};

struct font_character
{
	short character_width;
	unsigned short packed_size;
	short bitmap_width;
	short bitmap_height;
	short initial_offset;
	short bitmap_origin_y;
	long pixel_address;
};

inline ENUM_POSTFIX_INCREMENT(e_font_index)

/* ---------- prototypes */

void font_initialize(void);
void font_dispose(void);
font_header *font_get_header(font_id font);
short font_get_kerning_pair_offset(font_header const *header, unsigned long first_character, unsigned long second_character);
long font_pack_character_pixels(long size, unsigned short *in_src, void *in_dst);
long font_unpack_character_pixels(long size, void *in_src, unsigned short *in_dst);
void font_header_validate(font_header *header);
void font_character_validate(font_character *character);
long font_get_line_height(font_id, bool);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct async_task;
struct font_character;
struct font_hardware_hook;
struct font_header;
struct utf32;

void font_character_allocate_pixels(void *, void *);
void font_character_deallocate_pixels(void *);
void font_character_request_proc(long, void *, async_task *);
void font_character_unload_proc(long, void *);
void font_get_character_pixels(font_header *, font_character *, void *, long *);
font_hardware_hook *font_character_get_hardware_hook(font_character *);
utf32 const_utf16_to_utf32(unsigned short const *, unsigned short const **);
long utf32_to_utf16(utf32, unsigned short *, long);
utf32 utf16_to_utf32(unsigned short *, unsigned short **);
font_character *font_character_load(font_header *, utf32);
font_character *font_character_precache(font_header *, utf32);
font_character *font_character_loaded(font_header *, utf32);

#endif // __FONT_GROUP_H__
