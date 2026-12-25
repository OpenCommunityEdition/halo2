/* ---------- headers */

#include "bitmaps/bitmap_drawing.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/tiff_file.h"
#include "cseries/cseries.h"
#include "cseries/debug_memory.h"
#include "cseries/sort.h"
#include "tag_files/files.h"
#include "tool/import_plate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

#define THIS_FILE ".\\import_plate.cpp"

enum
{
	k_maximum_plate_files = 500,
	k_maximum_plate_dimension = 30000,
	k_plate_border_width = 6
};

/* the colors that the extraction of bitmaps knows */
enum
{
	_plate_color_background = 0x0000FF,
	_plate_color_divider = 0xFF00FF,
	_plate_color_dummy_space = 0x00FFFF
};

/* ---------- prototypes */

static void create_plate(char **arguments, bool raw);
static bool compare_file_names(void const *a, void const *b, void const *compare_data);

/* ---------- code */

static bool compare_file_names(void const *a, void const *b, void const *compare_data)
{
	char name_a[k_maximum_filename_length];
	char name_b[k_maximum_filename_length];

	file_reference_get_name((s_file_reference const *)a, FLAG(_name_filename_bit) | FLAG(_name_extension_bit), name_a);
	file_reference_get_name((s_file_reference const *)b, FLAG(_name_filename_bit) | FLAG(_name_extension_bit), name_b);

	return strcmp(name_a, name_b) > 0;
}

/* puts all the pictures of a directory side by side on one plate, as a single sequence */
static void create_plate(char **arguments, bool raw)
{
	bitmap_data *plate_bitmap = NULL;
	s_file_reference *files = (s_file_reference *)debug_malloc(k_maximum_plate_files * sizeof(s_file_reference), 0, THIS_FILE, 70, NULL, NULL, NULL);
	/* as many bytes as the files take, much more than the pointers need */
	bitmap_data **bitmaps = (bitmap_data **)debug_malloc(k_maximum_plate_files * sizeof(s_file_reference), 0, THIS_FILE, 73, NULL, NULL, NULL);
	char const *directory_name = arguments[0];
	bool success = true;

	if (!files || !bitmaps)
	{
		printf("couldn't allocate memory.\n");
		success = false;
	}

	if (success)
	{
		char path[k_maximum_filename_length];
		short file_count;

		{
			s_file_reference directory;

			file_reference_create(&directory, 0);
			file_reference_add_directory(&directory, directory_name);
			file_count = (short)find_files(0, &directory, k_maximum_plate_files, files);
		}

		if (file_count > 0)
		{
			qsort_elements(files, file_count, sizeof(s_file_reference), compare_file_names, NULL);
		}
		else
		{
			printf("no files found.\n");
			success = false;
		}

		if (success)
		{
			short bitmap_count;
			short plate_width;
			short plate_height;
			short file_index;
			short pass;

			printf("found %d files...\n", file_count);

			bitmap_count = 0;

			for (file_index = 0; success && file_index < file_count; file_index++)
			{
				bitmap_data *bitmap = NULL;

				file_reference_get_name(&files[file_index], FLAG(_name_directory_bit) | FLAG(_name_filename_bit) | FLAG(_name_extension_bit), path);

				if (raw)
				{
					if (strstr(path, ".raw") &&
						strchr(path, '_') &&
						strchr(path, 'x') &&
						strchr(path, '.') &&
						strchr(path, '_') < strchr(path, 'x') &&
						strchr(path, 'x') < strchr(path, '.'))
					{
						char width_string[k_maximum_filename_length];
						char height_string[k_maximum_filename_length];
						long width;
						long height;

						strncpy(width_string, strchr(path, '_') + 1, sizeof(width_string));
						strncpy(height_string, strchr(width_string, 'x') + 1, sizeof(height_string));
						*strchr(width_string, 'x') = '\0';
						*strchr(height_string, '.') = '\0';
						width = atoi(width_string);
						height = atoi(height_string);

						if (width > 0 && height > 0)
						{
							FILE *raw_file = fopen(path, "rb");

							if (raw_file)
							{
								long pixel_count = width * height;
								long expected_size = pixel_count * sizeof(unsigned long);
								long size;

								fseek(raw_file, 0, SEEK_END);
								size = ftell(raw_file);
								rewind(raw_file);

								if (size == expected_size)
								{
									bitmap = bitmap_2d_new((short)width, (short)height, 0, _bitmap_format_a8r8g8b8, 0);

									if (bitmap && bitmap->base_address)
									{
										unsigned long *pixels;
										long pixel_index;

										fread(bitmap->base_address, pixel_count, sizeof(unsigned long), raw_file);
										pixels = (unsigned long *)bitmap->base_address;

										// the file has red first
										for (pixel_index = 0; pixel_index < pixel_count; pixel_index++)
										{
											pixels[pixel_index] = (pixels[pixel_index] & 0xFF000000) | ((((pixels[pixel_index] & 0xFF) << 8) | ((pixels[pixel_index] >> 8) & 0xFF)) << 8) | ((pixels[pixel_index] >> 16) & 0xFF);
										}

										fclose(raw_file);
										bitmaps[bitmap_count++] = bitmap;
									}
									else
									{
										printf("%d: \"%s\" ### ERROR: bitmap_2d_new failed\n", file_index, path);
									}
								}
								else
								{
									printf("%d: \"%s\" ### ERROR: file is %d bytes but should be %d bytes\n", file_index, path, size, expected_size);
								}
							}
							else
							{
								printf("%d: \"%s\" ### ERROR: fopen failed\n", file_index, path);
							}
						}
						else
						{
							printf("%d: \"%s\" ### ERROR: raw file must end in \"_<width>x<height>.raw\"\n", file_index, path);
						}
					}
				}
				else if (strstr(path, ".tif"))
				{
					char const *error_string = tiff_import(&files[file_index], &bitmap, NULL, _bitmap_format_a8r8g8b8);

					if (!error_string)
					{
						bitmaps[bitmap_count++] = bitmap;
					}
					else
					{
						printf("%d: \"%s\" ### ERROR: %s\n", file_index, path, error_string);
						continue;
					}
				}

				if (bitmap)
				{
					long x;
					long y;

					printf("%d: \"%s\" (%dx%d)\n", file_index, path, bitmap->width, bitmap->height);

					// the colors of the plate must not appear in a picture
					for (y = 0; y < bitmap->height; y++)
					{
						for (x = 0; x < bitmap->width; x++)
						{
							unsigned long *pixel = (unsigned long *)bitmap_2d_address(bitmap, (short)x, (short)y, 0);
							unsigned long color = *pixel & 0xFFFFFF;

							if (color == _plate_color_background || color == _plate_color_divider || color == _plate_color_dummy_space)
							{
								if (((*pixel >> 16) & 0xFF) == 0xFF)
								{
									*pixel -= 0x10000;
								}

								if (((*pixel >> 8) & 0xFF) == 0xFF)
								{
									*pixel -= 0x100;
								}

								if ((*pixel & 0xFF) == 0xFF)
								{
									*pixel -= 1;
								}
							}
						}
					}
				}
			}

			// the first pass measures the plate, the second one draws it
			for (pass = 0; pass < 2; pass++)
			{
				short x = 0;
				short width = 0;
				short height = 0;
				short bitmap_index;

				switch (pass)
				{
				case 1:
					plate_bitmap = bitmap_2d_new(plate_width, plate_height, 0, _bitmap_format_a8r8g8b8, 0);

					if (plate_bitmap)
					{
						short row;

						for (row = 0; row < plate_bitmap->height; row++)
						{
							unsigned long *pixel = (unsigned long *)bitmap_2d_address(plate_bitmap, 0, row, 0);
							short column;

							for (column = 0; column < plate_bitmap->width; column++)
							{
								*pixel++ = _plate_color_background;
							}
						}
					}
					else
					{
						printf("couldn't allocate plate.\n");
						success = false;
					}
					break;
				}

				for (bitmap_index = 0; bitmap_index < bitmap_count; bitmap_index++)
				{
					bitmap_data *bitmap = bitmaps[bitmap_index];

					if (pass == 1)
					{
						point2d point;

						point.x = x + k_plate_border_width;
						point.y = k_plate_border_width;

						if (bitmap_index == 0)
						{
							*(unsigned long *)bitmap_2d_address(plate_bitmap, point.x - 2, k_plate_border_width, 0) = _plate_color_divider;
						}

						if (bitmap_index < bitmap_count - 1)
						{
							*(unsigned long *)bitmap_2d_address(plate_bitmap, point.x + bitmap->width + 3, point.y, 0) = _plate_color_divider;
						}
						else
						{
							*(unsigned long *)bitmap_2d_address(plate_bitmap, point.x + bitmap->width + 1, point.y, 0) = _plate_color_divider;
						}

						if (bitmap_index == 0)
						{
							long column;

							for (column = 0; column < plate_bitmap->width; column++)
							{
								*(unsigned long *)bitmap_2d_address(plate_bitmap, (short)column, 1, 0) = _plate_color_divider;
								*(unsigned long *)bitmap_2d_address(plate_bitmap, (short)column, plate_bitmap->height - 2, 0) = _plate_color_divider;
							}

							*(unsigned long *)bitmap_2d_address(plate_bitmap, 1, 0, 0) = _plate_color_divider;
							*(unsigned long *)bitmap_2d_address(plate_bitmap, 2, 0, 0) = _plate_color_dummy_space;
						}

						bitmap_copy(plate_bitmap, &point, NULL, bitmap, NULL, NONE, 0);
					}

					x += bitmap->width + k_plate_border_width;

					if (x > width)
					{
						width = x;
					}

					if (height < bitmap->height)
					{
						height = bitmap->height;
					}
				}

				if (pass == 0)
				{
					plate_width = width + 2 * k_plate_border_width;
					plate_height = height + 2 * k_plate_border_width;

					if (plate_width > k_maximum_plate_dimension || plate_height > k_maximum_plate_dimension)
					{
						printf("\nplate would be #%dx#%d and that's too big!\n", plate_width, plate_height);
						success = false;
					}
					else
					{
						printf("\nplate will be #%dx#%d with #%d sequences.\n", plate_width, plate_height, 1);
					}
				}
			}

			if (success)
			{
				s_file_reference file;
				char const *error_string;

				csstrnzcpy(path, directory_name, sizeof(path));
				csstrnzcat(path, ".tif", sizeof(path));
				file_reference_create_from_path(&file, path, false);
				error_string = tiff_export(&file, plate_bitmap);

				if (!error_string)
				{
					printf("successfully created '%s'.\n", path);
				}
				else
				{
					printf("couldn't write tiff file '%s': %s\n", path, error_string);
				}
			}
		}
	}

	if (files)
	{
		debug_free(files, THIS_FILE, 468);
	}

	if (plate_bitmap)
	{
		bitmap_delete(plate_bitmap);
	}
}

void plate(char **arguments)
{
	create_plate(arguments, false);
}

void plate_raw(char **arguments)
{
	create_plate(arguments, true);
}
