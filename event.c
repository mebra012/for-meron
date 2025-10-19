
#include "event.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int clamp(int v, int min, int max){ return v<min?min:(v>max?max:v); }

void event_uuid(char out[ID_STR_LEN]) {
    const char *hex = "0123456789abcdef";
    for (int i = 0; i < 36; i++) out[i] = '0';
    // naive random; fine for demo
    for (int i = 0; i < 36; i++) {
        if (i==8||i==13||i==18||i==23) { out[i]='-'; continue; }
        out[i] = hex[rand()%16];
    }
    out[14] = '4'; // version
    out[19] = hex[(rand()%4) + 8]; // variant 10xx
    out[36] = '\0';
}

int event_day_key(time_t t) {
    struct tm tm;
    localtime_r(&t, &tm);
    return (tm.tm_year + 1900)*10000 + (tm.tm_mon + 1)*100 + tm.tm_mday;
}

time_t parse_local_datetime(const char *s) {
    // Expect "YYYY-MM-DD HH:MM"
    struct tm tm = {0};
    if (strlen(s) < 16) return (time_t)-1;
    if (sscanf(s, "%d-%d-%d %d:%d",
               &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
               &tm.tm_hour, &tm.tm_min) != 5) return (time_t)-1;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    return mktime(&tm); // local
}

const char* fmt_local_datetime(time_t t) {
    static char buf[20];
    struct tm tm;
    localtime_r(&t, &tm);
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
        tm.tm_year+1900, tm.tm_mon+1, tm.tm_mday, tm.tm_hour, tm.tm_min);
    return buf;
}

char* event_serialize(const Event *e) {
    // tab-separated, with \t escaping replaced by spaces
    char title[TITLE_LEN], loc[LOC_LEN], tags[TAGS_LEN], notes[NOTES_LEN];
    #define CLEAN(dst, src) do { \
        size_t n = strlen(src); \
        size_t j = 0; \
        for (size_t i=0;i<n && j<sizeof(dst)-1;i++){ dst[j++] = (src[i]=='\t')?' ':src[i]; } \
        dst[j]='\0'; \
    } while(0)
    CLEAN(title, e->title); CLEAN(loc, e->location); CLEAN(tags, e->tags); CLEAN(notes, e->notes);
    #undef CLEAN

    // Allocate generous buffer
    size_t cap = 1024 + strlen(notes);
    char *line = malloc(cap);
    snprintf(line, cap, "%s\t%ld\t%ld\t%s\t%s\t%s\t%s",
        e->id, (long)e->start, (long)e->end, title, loc, tags, notes);
    return line;
}

bool event_deserialize(const char *line, Event *out) {
    // Expect 7 tab-separated fields
    char *tmp = strdup(line);
    if (!tmp) return false;
    // Trim trailing newline
    size_t L = strlen(tmp);
    while (L>0 && (tmp[L-1]=='\n' || tmp[L-1]=='\r')) tmp[--L]='\0';

    char *fields[7] = {0};
    int idx=0;
    char *save=NULL;
    char *tok = strtok_r(tmp, "\t", &save);
    while (tok && idx<7) { fields[idx++]=tok; tok=strtok_r(NULL,"\t",&save); }
    if (idx!=7) { free(tmp); return false; }

    memset(out, 0, sizeof(*out));
    strncpy(out->id, fields[0], ID_STR_LEN-1);
    out->start = (time_t)atol(fields[1]);
    out->end   = (time_t)atol(fields[2]);
    strncpy(out->title, fields[3], TITLE_LEN-1);
    strncpy(out->location, fields[4], LOC_LEN-1);
    strncpy(out->tags, fields[5], TAGS_LEN-1);
    strncpy(out->notes, fields[6], NOTES_LEN-1);

    free(tmp);
    return true;
}

bool event_conflicts(const Event *a, const Event *b) {
    // Overlap if a.start < b.end && b.start < a.end
    return (a->start < b->end) && (b->start < a->end);
}
