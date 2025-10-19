
#ifndef STORE_H
#define STORE_H

#include "event.h"
#include <stdbool.h>

typedef struct Store Store;

// Open/close gdbm store (creates if not exists).
Store* store_open(const char *path);
void   store_close(Store *s);

// CRUD
bool store_put_event(Store *s, const Event *e);
bool store_get_event(Store *s, const char *id, Event *out);
bool store_del_event(Store *s, const char *id);

// Listing helpers
// List all events for a given YYYYMMDD (returns malloc'd array; count out). Caller frees array.
Event* store_list_by_day(Store *s, int yyyymmdd, int *out_count);

// Simple scan find by substring in title/location/tags/notes.
Event* store_find_text(Store *s, const char *needle, int *out_count);

#endif
