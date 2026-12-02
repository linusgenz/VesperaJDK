#ifndef _VESPERA_COMPAT_NET_ROUTE_H
#define _VESPERA_COMPAT_NET_ROUTE_H

#include <sys/socket.h>

#define RTF_UP      0x0001
#define RTF_GATEWAY 0x0002
#define RTF_HOST    0x0004
#define RTF_REJECT  0x0200
#define RTF_POLICY  0x00400000
#define RTF_FLOW    0x02000000

struct rtentry {
    unsigned long   rt_pad1;
    struct sockaddr rt_dst;
    struct sockaddr rt_gateway;
    struct sockaddr rt_genmask;
    unsigned short  rt_flags;
    short           rt_pad2;
    unsigned long   rt_pad3;
    void           *rt_pad4;
    short           rt_metric;
    char           *rt_dev;
    unsigned long   rt_mtu;
    unsigned long   rt_window;
    unsigned short  rt_irtt;
};

#endif /* _VESPERA_COMPAT_NET_ROUTE_H */
