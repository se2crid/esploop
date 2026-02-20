#ifndef IP4_LOOPBACK_HOOK_H
#define IP4_LOOPBACK_HOOK_H

#include "lwip/netif.h"
#include "lwip/pbuf.h"

int sidestore_ip4_loopback_hook(struct pbuf *p, struct netif *input_netif);

#define LWIP_HOOK_IP4_INPUT(p, input_netif) \
    sidestore_ip4_loopback_hook((p), (input_netif))

#endif
