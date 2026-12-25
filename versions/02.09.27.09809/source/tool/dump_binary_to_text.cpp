/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "libtiff/tiffio.h"
#include "math/color_math.h"
#include "memory/data_compress.h"
#include "memory/static_arrays.h"
#include "tag_files/files.h"
#include "tool/dump_binary_to_text.h"

#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\dump_binary_to_text.cpp"

/* ---------- prototypes */

static void write_binary_as_text(byte const *data, unsigned long size, char const *path);
static void write_compressed_binary_as_text(void *data, unsigned long size, char const *header, char const *name, char const *path);

/* ---------- code */

static void write_binary_as_text(byte const *data, unsigned long size, char const *path)
{
	FILE *file = fopen(path, "w");

	if (file)
	{
		for (unsigned long index = 0; index < size; index++)
		{
			if (index % 8 == 0)
			{
				fprintf(file, "\n\t/*%08x*/", index);
			}
			fprintf(file, "0x%x, ", data[index]);
		}
		fprintf(file, "\n};\n");
		fclose(file);
	}
}

static void write_compressed_binary_as_text(void *data, unsigned long size, char const *header, char const *name, char const *path)
{
	byte *compressed_data = (byte *)match_malloc(THIS_FILE, 45, size);

	if (compressed_data)
	{
		unsigned long compressed_size = size;

		if (data_compress(data, size, compressed_data, &compressed_size, size))
		{
			FILE *file = fopen(path, "w");

			if (file)
			{
				if (header)
				{
					fprintf(file, "%s\n", header);
				}
				fprintf(file, "const dword %s_uncompressed_size= %d;\n", name, size);
				fprintf(file, "const byte %s_compressed_data[]= {", name);
				for (unsigned long index = 0; index < compressed_size; index++)
				{
					if (index % 8 == 0)
					{
						fprintf(file, "\n\t/*%08x*/", index);
					}
					fprintf(file, "0x%x, ", compressed_data[index]);
				}
				fprintf(file, "\n};\n");
				fclose(file);
			}
		}
		match_free(THIS_FILE, 82, compressed_data);
	}
}

void dump_binary_to_text(char **arguments)
{
	s_file_reference file;
	unsigned long size;
	void *data;

	file_reference_create_from_path(&file, arguments[0], false);
	data = file_read_into_memory(&file, &size);
	if (data)
	{
		write_binary_as_text((byte const *)data, size, arguments[1]);
		match_free(THIS_FILE, 101, data);
	}
}

/* Makes the brightness of a picture into numbers from 0 to 15. */
void dump_tiff_to_text(char **arguments)
{
	long level_count = atoi(arguments[0]);
	char const *tiff_path = arguments[1];
	char const *name = arguments[2];
	char const *path = arguments[3];
	TIFF *tiff = TIFFOpen(tiff_path, "r");

	if (tiff)
	{
		long width;
		long height;

		if (TIFFGetField(tiff, TIFFTAG_IMAGEWIDTH, &width) && TIFFGetField(tiff, TIFFTAG_IMAGELENGTH, &height) && TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_BOTLEFT))
		{
			unsigned long *pixels = (unsigned long *)operator new(sizeof(unsigned long) * width * height);

			if (pixels)
			{
				if (TIFFReadRGBAImage(tiff, width, height, pixels, 0))
				{
					byte *levels = (byte *)operator new(width * height);

					if (levels)
					{
						long pixel_count = width * height;
						c_static_string<256> header;

						for (long pixel_index = 0; pixel_index < pixel_count; pixel_index++)
						{
							real_rgb_color color;
							real level;

							pixels[pixel_index] = 0xff000000 | (TIFFGetR(pixels[pixel_index]) << 16) | (TIFFGetG(pixels[pixel_index]) << 8) | TIFFGetB(pixels[pixel_index]);
							pixel32_to_real_rgb_color(pixels[pixel_index], &color);
							level = real_rgb_color_brightness(&color) * level_count;
							levels[pixel_index] = (byte)PIN(level, 0.0f, 15.0f);
						}
						header.print(
							"const dword %s_width= %d;\nconst dword %s_height= %d;\nconst dword %s_dequantization_factor= %d;\n",
							name, width, name, height, name, 255 / level_count);
						write_compressed_binary_as_text(levels, width * height, header.get_string(), name, path);
						operator delete(levels);
					}
				}
				operator delete(pixels);
			}
		}
		TIFFClose(tiff);
	}
}
