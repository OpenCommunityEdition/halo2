#ifndef __BULK_IMPORT_H__
#define __BULK_IMPORT_H__
#pragma once

/* ---------- prototypes/BULK_IMPORT.CPP */

/* imports what the directory of the data of this object has: models, physics, animations */
bool bulk_import_object(char const *object_name, unsigned long object_type_flags);

#endif // __BULK_IMPORT_H__
