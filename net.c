
#include "net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>

bool net_share_event(Store *s, const char *host, int port, const char *event_id) {
    Event e;
    if (!store_get_event(s, event_id, &e)) {
        fprintf(stderr, "No event with id %s\n", event_id);
        return false;
    }
    char *line = event_serialize(&e);

    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
    char portstr[16]; snprintf(portstr, sizeof(portstr), "%d", port);
    if (getaddrinfo(host, portstr, &hints, &res) != 0) {
        perror("getaddrinfo"); free(line); return false;
    }
    int ok = 0;
    for (struct addrinfo *ai = res; ai; ai=ai->ai_next) {
        int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, ai->ai_addr, ai->ai_addrlen)==0) {
            write(fd, line, strlen(line));
            write(fd, "\n", 1);
            close(fd); ok=1; break;
        }
        close(fd);
    }
    freeaddrinfo(res);
    free(line);
    return ok;
}

bool net_recv_once(Store *s, int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return false; }
    int opt=1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr; memset(&addr,0,sizeof(addr));
    addr.sin_family = AF_INET; addr.sin_port = htons(port); addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr))<0) { perror("bind"); close(fd); return false; }
    if (listen(fd, 1)<0) { perror("listen"); close(fd); return false; }

    printf("Listening on port %d...\n", port);
    int cfd = accept(fd, NULL, NULL);
    if (cfd < 0) { perror("accept"); close(fd); return false; }

    char buf[2048]; ssize_t n = read(cfd, buf, sizeof(buf)-1);
    close(cfd); close(fd);
    if (n <= 0) { fprintf(stderr, "No data received\n"); return false; }
    buf[n]='\0';

    Event e;
    if (!event_deserialize(buf, &e)) { fprintf(stderr, "Bad payload\n"); return false; }
    if (!store_put_event(s, &e)) { fprintf(stderr, "Failed to save event\n"); return false; }
    printf("Received event %s (%s - %s) and saved.\n", e.id, e.title, e.location);
    return true;
}
