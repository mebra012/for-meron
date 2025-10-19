
#ifndef EVENT_H
#define EVENT_H

#include <time.h>
#include <stdbool.h>

#define ID_STR_LEN 37
#define TITLE_LEN 128
#define LOC_LEN 128
#define TAGS_LEN 128
#define NOTES_LEN 512

typedef struct {
    char id[ID_STR_LEN];   // UUID v4 string
    time_t start;          // epoch seconds (local)
    time_t end;            // epoch seconds (local)
    char title[TITLE_LEN];
    char location[LOC_LEN];
    char tags[TAGS_LEN];
    char notes[NOTES_LEN];
} Event;

// Generate a random UUID v4 (simple; good enough for demo)
void event_uuid(char out[ID_STR_LEN]);

// Return YYYYMMDD as integer for a local time_t
int event_day_key(time_t t);

// Parse "YYYY-MM-DD HH:MM" local time into time_t; returns -1 on error
time_t parse_local_datetime(const char *s);

// Format time_t into "YYYY-MM-DD HH:MM" local; returns static buffer
const char* fmt_local_datetime(time_t t);

// Serialize Event to a single line (tab-separated). Returns heap string (caller free).
char* event_serialize(const Event *e);

// Deserialize from a single line (tab-separated). Returns true on success.
bool event_deserialize(const char *line, Event *out);

// Interval overlap
bool event_conflicts(const Event *a, const Event *b);

#endif
