#ifndef __DRAW_STRING_H__
#define __DRAW_STRING_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"
#include "math/integer_math.h"
#include "text/font_group.h"
#include "text/unicode.h"

/* ---------- constants */

enum e_text_style
{
	_text_style_plain = NONE,
	_text_style_bold = 0,
	_text_style_italic,
	_text_style_condense,
	_text_style_underline,
	k_text_style_count
};

enum e_text_justification
{
	_text_justification_left = 0,
	_text_justification_right,
	_text_justification_center,
	k_text_justifications_count
};

enum e_text_flags
{
	_draw_text_wrap_horizontally_bit = 0,
	_draw_text_wrap_vertically_bit,
	k_text_flags_count
};

enum
{
	k_maximum_number_of_tab_stops = 16
};

/* ---------- forward declarations */

struct dynamic_screen_vertex;
union point2d;
union real_argb_color;
union rectangle2d;
struct parse_string_state;
struct utf32;

/* ---------- types */

typedef bool (*draw_character_permutation_proc)(dynamic_screen_vertex *vertex, void *context);

typedef void (*draw_character_proc)(
	parse_string_state *parse_state,
	font_id font,
	utf32 character,
	unsigned long color,
	unsigned long shadow_color,
	real screen_x,
	real screen_y,
	real bitmap_xoffset,
	real bitmap_yoffset,
	real bitmap_width,
	real bitmap_height,
	real scale,
	draw_character_permutation_proc permutation_proc,
	void *permutation_context);

struct s_font_drawing_globals
{
	font_id current_font;
	unsigned long current_flags;
	e_text_style current_style;
	e_text_justification current_justification;
	real_argb_color current_color;
	bool has_shadow_color;
	real_argb_color current_shadow_color;
	draw_character_permutation_proc permutation_proc;
	void *permutation_context;
	short tab_stop_count;
	short tab_stops[k_maximum_number_of_tab_stops];
	short initial_indent;
	short paragraph_indent;
};

/* ---------- prototypes */

void draw_string_initialize(void);
void draw_string_initialize_for_new_map(void);
void draw_string_dispose_from_old_map(void);
void draw_string_dispose(void);
void draw_string_set_indents(short initial_indent, short paragraph_indent);
void draw_string_set_shadow_color(real_argb_color const *shadow_color);
void draw_string_get_color(real_argb_color *color);
bool draw_string_get_shadow_color(real_argb_color *color);
void draw_string_set_format(short style, short justification, unsigned long flags);
void draw_string(void (*draw_character)(parse_string_state *, font_header *, font_character *, unsigned long, unsigned long, short, short, short, short, short, short, real), rectangle2d const *bounds, point2d *cursor_reference, rectangle2d const *clip, short height_adjust, char const *string);
void draw_string_reset_state(void);
void draw_string_set_tab_stops(short const *tab_stops, short count);
void draw_string_set_color(real_argb_color const *color);
void draw_string_set_font(font_id font);
void draw_string_set_draw_mode(font_id font, short style, short justification, unsigned long flags, real_argb_color const *color, real_argb_color const *shadow_color);

/* ---------- globals */

extern s_font_drawing_globals font_drawing_globals;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct font_character;
struct font_header;
struct parse_string_state;

void draw_unicode_string_compute_bounds(rectangle2d const *, unsigned short const *, rectangle2d *, rectangle2d *, real);
void draw_unicode_string(void (*)(parse_string_state *, font_header *, font_character *, unsigned long, unsigned long, short, short, short, short, short, short, real), rectangle2d const *, point2d *, rectangle2d const *, short, real, unsigned short const *);
void string_to_unicode_string(char const *, unsigned short *, long);

#endif // __DRAW_STRING_H__
