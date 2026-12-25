/* ---------- headers */

#include "stdafx.h"
#include "sapien/light_volume_picker.h"
#include "sapien/light_volume_wrapper.h"


#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "math/real_math.h"
#include "scenario/scenario.h"

/* ---------- globals */

static boost::shared_ptr<light_volume_editing_flags> global_light_volume_editing_flags(new light_volume_editing_flags);

/* ---------- code */

#include "sapien/light_volume_wrapper.inl"
