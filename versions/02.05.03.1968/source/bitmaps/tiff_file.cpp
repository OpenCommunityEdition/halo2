/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/tiff_file.h"
#include "libtiff/tiffio.h"

/* ---------- public code */

char const *tiff_export_end_tiled(void *handle)
{
	TIFFClose((TIFF *)handle);

	return NULL;
}
