
#ifndef NET_H
#define NET_H

#include "event.h"
#include "store.h"
#include <stdbool.h>

// Send one event by id to HOST:PORT
bool net_share_event(Store *s, const char *host, int port, const char *event_id);

// Receive one event on PORT and save it; prints result. Returns true on success.
bool net_recv_once(Store *s, int port);

#endif
