#ifndef NETWORK_H
#define NETWORK_H

#include "game_types.h"
#include <vector>
#include <string>

#ifdef _WIN32
#include <cstdio>

inline int safe_inet_pton(int af, const char* src, void* dst) {
    if (af != AF_INET) return -1;
    unsigned int a = 0, b = 0, c = 0, d = 0;
    unsigned char* addr = (unsigned char*)dst;
    int n = sscanf(src, "%u.%u.%u.%u", &a, &b, &c, &d);
    if (n != 4) return 0;
    if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
    addr[0] = (unsigned char)a;
    addr[1] = (unsigned char)b;
    addr[2] = (unsigned char)c;
    addr[3] = (unsigned char)d;
    return 1;
}
#else
#include <arpa/inet.h>
#define safe_inet_pton inet_pton
#endif

#endif
