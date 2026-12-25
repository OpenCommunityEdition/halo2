/* ---------- headers */

#include "cseries/cseries.h"
#include "sound/sound_classes.h"
#include <string.h>

/* ---------- types */

struct sound_class_datum
{
	real_decibel desired_gain_db;
	real_decibel gain_db;
	real seconds;
	unsigned short flags;
	unsigned short pad;
};

/* ---------- globals */

sound_class_datum *sound_class_data;
static bool sound_class_data_valid;

/* ---------- public code */

void sound_classes_dispose_from_old_map(void)
{
	sound_class_data_valid = false;
}

void sound_classes_dispose(void)
{
	sound_class_data = NULL;
}
