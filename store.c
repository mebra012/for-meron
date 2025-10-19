
#include "store.h"
#include <gdbm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Store {
    GDBM_FILE db;
};

static datum dkey(const char *s){ datum k; k.dptr=(char*)s; k.dsize=(int)strlen(s); return k; }

static int day_key_for_event(const Event *e) {
    return event_day_key(e->start);
}

static char* make_primary_key(const char *id){
    size_t n = strlen(id) + 3;
    char *k = malloc(n);
    snprintf(k, n, "e:%s", id);
    return k;
}

static char* make_day_index_key(int yyyymmdd, const char *id){
    char buf[64];
    snprintf(buf, sizeof(buf), "d:%d:%s", yyyymmdd, id);
    return strdup(buf);
}

Store* store_open(const char *path) {
    Store *s = calloc(1, sizeof(Store));
    if (!s) return NULL;
    s->db = gdbm_open((char*)path, 0, GDBM_WRCREAT, 0644, NULL);
    if (!s->db){ free(s); return NULL; }
    return s;
}

void store_close(Store *s) {
    if (!s) return;
    if (s->db) gdbm_close(s->db);
    free(s);
}

bool store_put_event(Store *s, const Event *e) {
    char *k = make_primary_key(e->id);
    char *line = event_serialize(e);
    datum key = dkey(k);
    datum val; val.dptr = line; val.dsize = (int)strlen(line);

    // Upsert primary
    if (gdbm_store(s->db, key, val, GDBM_REPLACE) != 0) {
        free(k); free(line);
        return false;
    }

    // Maintain day index
    int day = day_key_for_event(e);
    char *dk = make_day_index_key(day, e->id);
    datum dkey_d = dkey(dk);
    datum dval = { .dptr = "", .dsize = 0 };
    gdbm_store(s->db, dkey_d, dval, GDBM_REPLACE);

    free(k); free(line); free(dk);
    return true;
}

bool store_get_event(Store *s, const char *id, Event *out) {
    char *k = make_primary_key(id);
    datum key = dkey(k);
    datum val = gdbm_fetch(s->db, key);
    free(k);
    if (!val.dptr) return false;
    bool ok = event_deserialize(val.dptr, out);
    free(val.dptr);
    return ok;
}

bool store_del_event(Store *s, const char *id) {
    // Fetch first to remove its day index
    Event e;
    if (!store_get_event(s, id, &e)) return false;

    char *k = make_primary_key(id);
    datum key = dkey(k);
    int rc = gdbm_delete(s->db, key);
    free(k);
    if (rc != 0) return false;

    int day = event_day_key(e.start);
    char *dk = make_day_index_key(day, id);
    datum dkd = dkey(dk);
    gdbm_delete(s->db, dkd);
    free(dk);
    return true;
}

Event* store_list_by_day(Store *s, int yyyymmdd, int *out_count) {
    *out_count = 0;
    // Iterate keys and pick index keys for that day
    datum k = gdbm_firstkey(s->db);
    Event *arr = NULL; int cap = 0;
    char prefix[32]; snprintf(prefix, sizeof(prefix), "d:%d:", yyyymmdd);

    while (k.dptr) {
        if (k.dsize > 0 && strncmp(k.dptr, prefix, strlen(prefix)) == 0) {
            // extract id after last ':'
            const char *id = k.dptr + strlen(prefix);
            Event e;
            if (store_get_event(s, id, &e)) {
                if (*out_count >= cap) {
                    cap = cap ? cap*2 : 8;
                    arr = realloc(arr, cap * sizeof(Event));
                }
                arr[*out_count] = e;
                (*out_count)++;
            }
        }
        datum next = gdbm_nextkey(s->db, k);
        free(k.dptr);
        k = next;
    }
    return arr;
}

Event* store_find_text(Store *s, const char *needle, int *out_count) {
    *out_count = 0;
    datum k = gdbm_firstkey(s->db);
    Event *arr = NULL; int cap = 0;

    while (k.dptr) {
        if (k.dsize > 2 && k.dptr[0]=='e' && k.dptr[1]==':') {
            datum v = gdbm_fetch(s->db, k);
            if (v.dptr) {
                Event e;
                if (event_deserialize(v.dptr, &e)) {
                    if (strstr(e.title, needle) || strstr(e.location, needle) ||
                        strstr(e.tags, needle) || strstr(e.notes, needle)) {
                        if (*out_count >= cap) { cap = cap?cap*2:8; arr=realloc(arr, cap*sizeof(Event)); }
                        arr[*out_count]=e; (*out_count)++;
                    }
                }
                free(v.dptr);
            }
        }
        datum next = gdbm_nextkey(s->db, k);
        free(k.dptr);
        k = next;
    }
    return arr;
}
