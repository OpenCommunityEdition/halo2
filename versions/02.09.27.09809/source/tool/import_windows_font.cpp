/* Only the export of windows fonts is here; import_windows_font and what belongs to it are still missing. */

/* ---------- headers */

/* GLYPHSET and the functions for it came with Windows 2000 */
#define _WIN32_WINNT 0x0500
#define WINVER 0x0500

#include "cseries/cseries.h"
#include "cseries/cseries_platform.h"
#include "tool/import_windows_font.h"
#include "bitmaps/bitmap_utilities.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/tiff_file.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "memory/static_arrays.h"
#include "tag_files/files.h"
#include "text/unicode.h"
#include "tool/tool.h"
#include "toolbox/file_helpers.h"

#include <map>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\import_windows_font.cpp"

enum
{
	NUMBER_OF_UTF16_CHARACTERS = 0x10000,
	NUMBER_OF_CHARACTER_SETS = 19,
	MAXIMUM_WINDOWS_KERNING_PAIRS = 768,
	MAXIMUM_GLYPH_OUTLINE_SIZE = 0x10000,
	POINTS_PER_INCH = 72
};

/* ---------- types */

typedef c_static_flags<NUMBER_OF_UTF16_CHARACTERS> c_character_flags;
typedef c_static_flags<NUMBER_OF_CHARACTER_SETS> c_character_set_flags;

struct s_kerning_pair
{
	word first_character;
	word second_character;

	bool operator<(s_kerning_pair const &other) const
	{
		return first_character < other.first_character || (first_character <= other.first_character && second_character < other.second_character);
	}
};

/* ---------- prototypes */

long font_get_available_characters(HDC context, long maximum_character_count, unsigned long *characters);

/* ---------- classes */

/* Writes every glyph of a font as a TIFF with a text of its measures, and the pairs of characters that are kerned. */
class c_windows_font_exporter
{
public:
	c_windows_font_exporter(void)
	{
	}

	~c_windows_font_exporter(void)
	{
	}

	bool initialize(char const *output_directory_name, char const *font_file_name, char const *typeface_name, long point_size);
	void dispose(void);
	void export_font(void);

private:
	static int CALLBACK enumerate_character_set(LOGFONTW const *logical_font, TEXTMETRICW const *metrics, DWORD font_type, LPARAM user_data);

	void export_character_set(long character_set_index);
	long export_glyphs(long character_count, unsigned long const *characters);
	void add_kerning_pairs(void);
	void export_kerning_pairs(void);

	c_character_flags m_exported_characters;
	HDC m_context;
	LOGFONTW m_logical_font;
	long m_exported_character_count;
	s_file_reference m_directory;
	std::map<s_kerning_pair, long> m_kerning_pairs;
};

/* ---------- globals */

static long const character_sets[NUMBER_OF_CHARACTER_SETS] =
{
	ANSI_CHARSET,
	BALTIC_CHARSET,
	CHINESEBIG5_CHARSET,
	DEFAULT_CHARSET,
	EASTEUROPE_CHARSET,
	GB2312_CHARSET,
	GREEK_CHARSET,
	HANGUL_CHARSET,
	MAC_CHARSET,
	OEM_CHARSET,
	RUSSIAN_CHARSET,
	SHIFTJIS_CHARSET,
	SYMBOL_CHARSET,
	TURKISH_CHARSET,
	VIETNAMESE_CHARSET,
	JOHAB_CHARSET,
	HEBREW_CHARSET,
	ARABIC_CHARSET,
	THAI_CHARSET
};

static char const *character_set_names[NUMBER_OF_CHARACTER_SETS] =
{
	"ANSI",
	"BALTIC",
	"CHINESEBIG5",
	"DEFAULT",
	"EASTEUROPE",
	"GB2312",
	"GREEK",
	"HANGUL",
	"MAC",
	"OEM",
	"RUSSIAN",
	"SHIFTJIS",
	"SYMBOL",
	"TURKISH",
	"VIETNAMESE",
	"JOHAB",
	"HEBREW",
	"ARABIC",
	"THAI"
};

/* ---------- code */

/* Not static as long as the import, which uses it too, is missing. */
long font_get_available_characters(HDC context, long maximum_character_count, unsigned long *characters)
{
	long available_count = 0;
	long skipped_count = 0;
	GLYPHSET *glyph_set = (GLYPHSET *)match_malloc(THIS_FILE, 716, GetFontUnicodeRanges(context, NULL));

	GetFontUnicodeRanges(context, glyph_set);
	csmemset(characters, 0, BIT_VECTOR_SIZE_IN_BYTES(maximum_character_count));

	for (unsigned long range_index = 0; range_index < glyph_set->cRanges; range_index++)
	{
		for (long character_index = 0; character_index < glyph_set->ranges[range_index].cGlyphs; character_index++)
		{
			long character = glyph_set->ranges[range_index].wcLow + character_index;

			if (character < maximum_character_count)
			{
				wchar_t string[2];
				WORD glyph_index;

				string[0] = (wchar_t)character;
				string[1] = 0;
				GetGlyphIndicesW(context, string, 1, &glyph_index, GGI_MARK_NONEXISTING_GLYPHS);

				if (glyph_index && glyph_index != 0xffff)
				{
					BIT_VECTOR_SET_FLAG(characters, character, true);
					available_count++;
				}
				else
				{
					skipped_count++;
				}
			}
		}
	}

	match_free(THIS_FILE, 756, glyph_set);

	if (skipped_count > 0)
	{
		error(_error_silent, "skipped %d characters", skipped_count);
	}

	return available_count;
}

bool c_windows_font_exporter::initialize(char const *output_directory_name, char const *font_file_name, char const *typeface_name, long point_size)
{
	bool success = false;
	c_static_string<256> directory_name;

	directory_name.print("%s\\exported", output_directory_name);
	tool_build_paths(directory_name.get_string(), NULL, &m_directory, NULL, NULL);

	if (!file_exists(&m_directory))
	{
		file_create_parent_directories_if_not_present(&m_directory);
		success = file_create(&m_directory);
	}
	else
	{
		success = true;
	}

	if (success)
	{
		if (font_file_name && *font_file_name)
		{
			s_file_reference font_file;

			file_reference_create_from_path(&font_file, font_file_name, false);
			if (file_exists(&font_file))
			{
				success = AddFontResourceExA(font_file_name, FR_PRIVATE, NULL) != 0;
			}
		}

		if (success)
		{
			wchar_t typeface_name_unicode[LF_FACESIZE + 1];

			usnzprintf(typeface_name_unicode, LF_FACESIZE, L"%hs", typeface_name);
			uprintf(L"importing '%s'\n", typeface_name_unicode);

			m_context = CreateCompatibleDC(NULL);
			if (m_context)
			{
				long height = MulDiv(point_size, GetDeviceCaps(m_context, LOGPIXELSY), POINTS_PER_INCH);

				m_exported_characters.clear();
				m_kerning_pairs.clear();
				m_exported_character_count = 0;

				m_logical_font.lfHeight = -height;
				m_logical_font.lfWidth = 0;
				m_logical_font.lfEscapement = 0;
				m_logical_font.lfOrientation = 0;
				m_logical_font.lfWeight = FW_NORMAL;
				m_logical_font.lfItalic = FALSE;
				m_logical_font.lfUnderline = FALSE;
				m_logical_font.lfStrikeOut = FALSE;
				m_logical_font.lfCharSet = DEFAULT_CHARSET;
				m_logical_font.lfOutPrecision = OUT_DEFAULT_PRECIS;
				m_logical_font.lfClipPrecision = CLIP_DEFAULT_PRECIS;
				m_logical_font.lfQuality = ANTIALIASED_QUALITY;
				m_logical_font.lfPitchAndFamily = VARIABLE_PITCH;
				ustrnzcpy(m_logical_font.lfFaceName, typeface_name_unicode, LF_FACESIZE);
			}
			else
			{
				success = false;
			}
		}
	}

	if (!success)
	{
		dispose();
	}

	return success;
}

void c_windows_font_exporter::dispose(void)
{
	if (m_context)
	{
		DeleteDC(m_context);
		m_context = NULL;
	}
}

int CALLBACK c_windows_font_exporter::enumerate_character_set(LOGFONTW const *logical_font, TEXTMETRICW const *metrics, DWORD font_type, LPARAM user_data)
{
	c_character_set_flags *flags = (c_character_set_flags *)user_data;
	long character_set_index;

	for (character_set_index = 0; character_set_index < NUMBER_OF_CHARACTER_SETS; character_set_index++)
	{
		if (character_sets[character_set_index] == logical_font->lfCharSet)
		{
			break;
		}
	}

	if (character_set_index < NUMBER_OF_CHARACTER_SETS)
	{
		flags->set(character_set_index, true);
	}

	return 1;
}

void c_windows_font_exporter::export_font(void)
{
	c_character_set_flags flags;
	LOGFONTW logical_font = m_logical_font;

	flags.clear();
	logical_font.lfCharSet = DEFAULT_CHARSET;
	logical_font.lfPitchAndFamily = 0;
	EnumFontFamiliesExW(m_context, &logical_font, (FONTENUMPROCW)enumerate_character_set, (LPARAM)&flags, 0);

	for (long character_set_index = 0; character_set_index < NUMBER_OF_CHARACTER_SETS; character_set_index++)
	{
		if (flags.test(character_set_index))
		{
			export_character_set(character_set_index);
		}
	}

	export_kerning_pairs();
}

void c_windows_font_exporter::export_character_set(long character_set_index)
{
	LOGFONTW logical_font = m_logical_font;
	HFONT font;

	logical_font.lfCharSet = (BYTE)character_sets[character_set_index];
	font = CreateFontIndirectW(&logical_font);
	if (font)
	{
		HGDIOBJ old_font = SelectObject(m_context, font);

		if (old_font != HGDI_ERROR)
		{
			unsigned long characters[BIT_VECTOR_SIZE_IN_LONGS(NUMBER_OF_UTF16_CHARACTERS)];

			font_get_available_characters(m_context, NUMBER_OF_UTF16_CHARACTERS, characters);
			m_exported_character_count += export_glyphs(NUMBER_OF_UTF16_CHARACTERS, characters);
			add_kerning_pairs();
			SelectObject(m_context, old_font);
			DeleteObject(font);
		}
		else
		{
			error(_error_silent, "### ERROR failed to set font of device context");
		}
	}
	else
	{
		error(_error_silent, "### ERROR failed to create font for character set %s", character_set_names[character_set_index]);
	}
}

long c_windows_font_exporter::export_glyphs(long character_count, unsigned long const *characters)
{
	long exported_count = 0;

	for (long character = 0; character < character_count; character++)
	{
		if (BIT_VECTOR_TEST_FLAG(characters, character) && !m_exported_characters.test((word)character))
		{
			byte pixels[MAXIMUM_GLYPH_OUTLINE_SIZE];
			GLYPHMETRICS metrics;
			MAT2 matrix = { 0 };
			DWORD outline_size;

			matrix.eM11.value = 1;
			matrix.eM22.value = 1;
			outline_size = GetGlyphOutlineW(m_context, (word)character, GGO_GRAY8_BITMAP, &metrics, 0, pixels, &matrix);
			if (outline_size != GDI_ERROR)
			{
				if (outline_size && GetGlyphOutlineW(m_context, (word)character, GGO_GRAY8_BITMAP, &metrics, sizeof(pixels), pixels, &matrix))
				{
					unsigned long row_size = (metrics.gmBlackBoxX + 3) & ~3;
					char directory_name[k_maximum_filename_length];
					c_static_string<256> text_name;
					c_static_string<256> bitmap_name;
					s_file_reference text_file;
					s_file_reference bitmap_file;
					unsigned long error_code;
					ABC widths;

					if (!GetCharABCWidthsW(m_context, (word)character, (word)character, &widths))
					{
						error(_error_silent, "### WARNING could not get ABC widths for character %d", character);
						widths.abcA = 0;
						widths.abcB = metrics.gmCellIncX;
						widths.abcC = 0;
					}

					file_reference_get_name(&m_directory, FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), directory_name);
					text_name.print("%s\\%.4x.txt", directory_name, (word)character);
					file_reference_create_from_path(&text_file, text_name.get_string(), false);
					if (file_exists(&text_file) && file_read_only(&text_file))
					{
						error(_error_silent, "### WARNING skipping glyph text for #%d", character);
					}
					else if (file_create(&text_file) && file_open(&text_file, FLAG(_permission_write_bit), &error_code))
					{
						file_printf(&text_file, "%d %d %d %d %d", metrics.gmptGlyphOrigin.x, metrics.gmptGlyphOrigin.y, widths.abcA, widths.abcB, widths.abcC);
						file_close(&text_file);
					}
					else
					{
						error(_error_silent, "### ERROR failed to create glyph text file for #%d", character);
					}

					file_reference_get_name(&m_directory, FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), directory_name);
					bitmap_name.print("%s\\%.4x.tif", directory_name, (word)character);
					file_reference_create_from_path(&bitmap_file, bitmap_name.get_string(), false);
					if (file_exists(&bitmap_file) && file_read_only(&bitmap_file))
					{
						error(_error_silent, "### WARNING skipping glyph bitmap for #%d", character);
					}
					else
					{
						bitmap_data *bitmap = bitmap_2d_new((short)metrics.gmBlackBoxX, (short)metrics.gmBlackBoxY, 0, _bitmap_format_a8r8g8b8, 0);
						byte const *row = pixels;

						bitmap_fill(bitmap, 0x00ff0000);
						for (unsigned long y = 0; y < metrics.gmBlackBoxY; y++)
						{
							for (unsigned long x = 0; x < metrics.gmBlackBoxX; x++)
							{
								unsigned long *pixel = (unsigned long *)bitmap_2d_address(bitmap, (short)x, (short)y, 0);
								long alpha = 255 * row[x] / 64;

								*pixel = (PIN(alpha, 0, 255) << 24) | 0x00ffffff;
							}

							row += row_size;
						}

						file_create(&bitmap_file);
						tiff_export(&bitmap_file, bitmap);
						bitmap_delete(bitmap);
					}
				}

				exported_count++;
				m_exported_characters.set((word)character, true);
			}
		}
	}

	return exported_count;
}

void c_windows_font_exporter::add_kerning_pairs(void)
{
	KERNINGPAIR temp_kerning_pairs[MAXIMUM_WINDOWS_KERNING_PAIRS];
	unsigned long pair_count = GetKerningPairsA(m_context, MAXIMUM_WINDOWS_KERNING_PAIRS, temp_kerning_pairs);

	for (unsigned long i = 0; i < pair_count; i++)
	{
		if (temp_kerning_pairs[i].iKernAmount)
		{
			s_kerning_pair pair;
			long *old_kern_amount;

			pair.first_character = temp_kerning_pairs[i].wFirst;
			pair.second_character = temp_kerning_pairs[i].wSecond;
			old_kern_amount = &m_kerning_pairs[pair];

			if (*old_kern_amount)
			{
				match_assert(THIS_FILE, 2059, *old_kern_amount==temp_kerning_pairs[i].iKernAmount);
			}
			else
			{
				uprintf(L"kerning pair: %c%c : %d\n", pair.first_character, pair.second_character, temp_kerning_pairs[i].iKernAmount);
				*old_kern_amount = temp_kerning_pairs[i].iKernAmount;
			}
		}
	}
}

void c_windows_font_exporter::export_kerning_pairs(void)
{
	s_file_reference file;
	unsigned long error_code;

	file_reference_create(&file, NONE);
	file_reference_copy(&file, &m_directory);
	file_reference_set_name(&file, "kerning.txt");

	if (file_exists(&file) && file_read_only(&file))
	{
		error(_error_silent, "### WARNING skipping kerning pairs");
	}
	else if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		{
			c_file_formatted_output output(&file);

			for (std::map<s_kerning_pair, long>::iterator pair = m_kerning_pairs.begin(), end = m_kerning_pairs.end(); pair != end; ++pair)
			{
				uprintf(L"kerning pair: %c%c : %d\n", pair->first.first_character, pair->first.second_character, pair->second);
				output.printf("%d %d %d\r\n", pair->first.first_character, pair->first.second_character, pair->second);
			}
		}

		file_close(&file);
	}
}

void export_windows_font(char **arguments)
{
	long point_size = atoi(arguments[3]);
	c_windows_font_exporter exporter;

	if (exporter.initialize(arguments[0], arguments[1], arguments[2], point_size))
	{
		exporter.export_font();
		exporter.dispose();
	}
}
