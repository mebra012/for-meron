
#include "cli.h"
#include "event.h"
#include "store.h"
#include "net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void usage() {
    printf("Usage:\n");
    printf("  cal add --title T --start \"YYYY-MM-DD HH:MM\" --end \"YYYY-MM-DD HH:MM\" [--location L] [--tags G] [--notes N]\n");
    printf("  cal list --day YYYY-MM-DD\n");
    printf("  cal find --text STR\n");
    printf("  cal delete --id UUID\n");
    printf("  cal export --day YYYY-MM-DD --out FILE.json\n");
    printf("  cal share --to HOST:PORT --id UUID\n");
    printf("  cal recv --port N\n");
}

static int parse_day(const char *s){
    int y,m,d;
    if (sscanf(s, "%d-%d-%d", &y,&m,&d)!=3) return -1;
    return y*10000 + m*100 + d;
}

static void print_event(const Event *e){
    printf("- %s | %s → %s | %s | @%s | tags: %s\n",
        e->id, fmt_local_datetime(e->start), fmt_local_datetime(e->end),
        e->title, e->location, e->tags);
}

static void json_escape(FILE *f, const char *s){
    for (const char *p=s; *p; ++p){
        if (*p=='\"' || *p=='\\') { fputc('\\', f); fputc(*p, f); }
        else if (*p=='\n') fputs("\\n", f);
        else fputc(*p, f);
    }
}

int run_cli(int argc, char **argv) {
    if (argc < 2){ usage(); return 1; }
    const char *cmd = argv[1];

    Store *st = store_open("events.db");
    if (!st){ fprintf(stderr, "Failed to open events.db (gdbm)\n"); return 1; }

    if (strcmp(cmd,"add")==0){
        Event e; memset(&e,0,sizeof(e)); event_uuid(e.id);
        const char *t=NULL,*s=NULL,*en=NULL,*loc="",*tags="",*notes="";
        for (int i=2;i<argc;i++){
            if (!strcmp(argv[i],"--title") && i+1<argc) t=argv[++i];
            else if (!strcmp(argv[i],"--start") && i+1<argc) s=argv[++i];
            else if (!strcmp(argv[i],"--end") && i+1<argc) en=argv[++i];
            else if (!strcmp(argv[i],"--location") && i+1<argc) loc=argv[++i];
            else if (!strcmp(argv[i],"--tags") && i+1<argc) tags=argv[++i];
            else if (!strcmp(argv[i],"--notes") && i+1<argc) notes=argv[++i];
        }
        if (!t||!s||!en){ fprintf(stderr, "Missing required args for add\n"); store_close(st); return 1; }
        e.start = parse_local_datetime(s);
        e.end   = parse_local_datetime(en);
        if (e.start==(time_t)-1 || e.end==(time_t)-1 || e.end<=e.start){
            fprintf(stderr, "Bad time range\n"); store_close(st); return 1;
        }
        strncpy(e.title, t, TITLE_LEN-1);
        strncpy(e.location, loc, LOC_LEN-1);
        strncpy(e.tags, tags, TAGS_LEN-1);
        strncpy(e.notes, notes, NOTES_LEN-1);

        // Conflict warn (same day)
        int day = event_day_key(e.start);
        int n=0; Event *arr = store_list_by_day(st, day, &n);
        int conflicts=0;
        for (int i=0;i<n;i++) if (event_conflicts(&e, &arr[i])) conflicts++;
        free(arr);
        if (conflicts>0) printf("⚠ conflict: %d overlapping event(s) on that day\n", conflicts);

        if (!store_put_event(st, &e)){ fprintf(stderr, "Failed to save\n"); store_close(st); return 1; }
        printf("Added %s\n", e.id);
    }
    else if (strcmp(cmd,"list")==0){
        const char *day=NULL;
        for (int i=2;i<argc;i++) if (!strcmp(argv[i],"--day") && i+1<argc) day=argv[++i];
        if (!day){ fprintf(stderr,"Provide --day YYYY-MM-DD\n"); store_close(st); return 1; }
        int ymd = parse_day(day); if (ymd<0){ fprintf(stderr,"Bad day\n"); store_close(st); return 1; }
        int n=0; Event *arr = store_list_by_day(st, ymd, &n);
        if (n==0) printf("(no events)\n");
        for (int i=0;i<n;i++) print_event(&arr[i]);
        free(arr);
    }
    else if (strcmp(cmd,"find")==0){
        const char *txt=NULL;
        for (int i=2;i<argc;i++) if (!strcmp(argv[i],"--text") && i+1<argc) txt=argv[++i];
        if (!txt){ fprintf(stderr,"Provide --text STR\n"); store_close(st); return 1; }
        int n=0; Event *arr = store_find_text(st, txt, &n);
        if (n==0) printf("(no matches)\n");
        for (int i=0;i<n;i++) print_event(&arr[i]);
        free(arr);
    }
    else if (strcmp(cmd,"delete")==0){
        const char *id=NULL;
        for (int i=2;i<argc;i++) if (!strcmp(argv[i],"--id") && i+1<argc) id=argv[++i];
        if (!id){ fprintf(stderr,"Provide --id UUID\n"); store_close(st); return 1; }
        if (!store_del_event(st, id)){ fprintf(stderr,"Not found\n"); store_close(st); return 1; }
        printf("Deleted %s\n", id);
    }
    else if (strcmp(cmd,"export")==0){
        const char *day=NULL,*out=NULL;
        for (int i=2;i<argc;i++){
            if (!strcmp(argv[i],"--day") && i+1<argc) day=argv[++i];
            else if (!strcmp(argv[i],"--out") && i+1<argc) out=argv[++i];
        }
        if (!day||!out){ fprintf(stderr,"Provide --day and --out FILE.json\n"); store_close(st); return 1; }
        int ymd = parse_day(day); if (ymd<0){ fprintf(stderr,"Bad day\n"); store_close(st); return 1; }
        int n=0; Event *arr = store_list_by_day(st, ymd, &n);
        FILE *f = fopen(out, "w");
        if (!f){ perror("fopen"); free(arr); store_close(st); return 1; }
        fprintf(f, "[\n");
        for (int i=0;i<n;i++){
            Event *e = &arr[i];
            fprintf(f, "  {\"id\":\"%s\",\"start\":\"%s\",\"end\":\"%s\",\"title\":\"",
                e->id, fmt_local_datetime(e->start), fmt_local_datetime(e->end));
            json_escape(f, e->title);
            fprintf(f, "\",\"location\":\""); json_escape(f, e->location);
            fprintf(f, "\",\"tags\":\""); json_escape(f, e->tags);
            fprintf(f, "\",\"notes\":\""); json_escape(f, e->notes);
            fprintf(f, "\"}%s\n", (i==n-1)?"":",");
        }
        fprintf(f, "]\n");
        fclose(f);
        free(arr);
        printf("Exported %d event(s) to %s\n", n, out);
    }
    else if (strcmp(cmd,"share")==0){
        const char *to=NULL,*id=NULL;
        for (int i=2;i<argc;i++){
            if (!strcmp(argv[i],"--to") && i+1<argc) to=argv[++i];
            else if (!strcmp(argv[i],"--id") && i+1<argc) id=argv[++i];
        }
        if (!to||!id){ fprintf(stderr,"Provide --to HOST:PORT and --id UUID\n"); store_close(st); return 1; }
        char host[256]; int port=0;
        if (sscanf(to, "%255[^:]:%d", host, &port)!=2){ fprintf(stderr,"Bad --to\n"); store_close(st); return 1; }
        if (!net_share_event(st, host, port, id)){ fprintf(stderr,"Share failed\n"); store_close(st); return 1; }
        printf("Shared %s to %s:%d\n", id, host, port);
    }
    else if (strcmp(cmd,"recv")==0){
        int port=0;
        for (int i=2;i<argc;i++){
            if (!strcmp(argv[i],"--port") && i+1<argc) port=atoi(argv[++i]);
        }
        if (port<=0){ fprintf(stderr,"Provide --port N\n"); store_close(st); return 1; }
        if (!net_recv_once(st, port)){ store_close(st); return 1; }
    }
    else {
        usage(); store_close(st); return 1;
    }

    store_close(st);
    return 0;
}
