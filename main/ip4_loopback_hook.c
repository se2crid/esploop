#include <stdbool.h>
#include <inttypes.h>

#include "ip4_loopback_hook.h"

#include "esp_log.h"
#include "lwip/def.h"
#include "lwip/err.h"
#include "lwip/inet_chksum.h"
#include "lwip/inet.h"
#include "lwip/ip4.h"
#include "lwip/ip4_addr.h"
#include "lwip/pbuf.h"
#include "lwip/prot/ip4.h"

extern volatile bool g_loopback_enabled;
extern ip4_addr_t g_fake_ip;

static const char *TAG = "loophook";
static uint32_t g_hook_hits = 0;

int sidestore_ip4_loopback_hook(struct pbuf *p, struct netif *input_netif)
{
    if (!g_loopback_enabled || p == NULL || input_netif == NULL) {
        return 0;
    }

    if (p->len < IP_HLEN) {
        return 0;
    }

    struct ip_hdr *hdr = (struct ip_hdr *)p->payload;
    if (IPH_V(hdr) != 4) {
        return 0;
    }

    const u16_t ip_hlen = IPH_HL_BYTES(hdr);
    if (ip_hlen < IP_HLEN || p->len < ip_hlen) {
        return 0;
    }
    const u16_t ip_len = lwip_ntohs(IPH_LEN(hdr));
    if (ip_len < ip_hlen) {
        return 0;
    }
    const u16_t reflect_len = LWIP_MIN((u16_t)p->tot_len, ip_len);
    if (reflect_len < ip_hlen) {
        return 0;
    }

    ip4_addr_t src_addr = {.addr = hdr->src.addr};
    ip4_addr_t dst_addr = {.addr = hdr->dest.addr};

    if (dst_addr.addr != g_fake_ip.addr) {
        return 0;
    }

    if (src_addr.addr == g_fake_ip.addr) {
        return 0;
    }

    g_hook_hits++;
    if ((g_hook_hits <= 5) || ((g_hook_hits % 100) == 0)) {
        ESP_LOGI(
            TAG,
            "reflect #%" PRIu32 " if=%c%c src=%08" PRIx32 " dst=%08" PRIx32,
            g_hook_hits,
            input_netif->name[0],
            input_netif->name[1],
            (uint32_t)lwip_ntohl(src_addr.addr),
            (uint32_t)lwip_ntohl(dst_addr.addr)
        );
    }

    struct pbuf *reflected = pbuf_alloc(PBUF_IP, reflect_len, PBUF_RAM);
    if (reflected == NULL) {
        return 0;
    }

    if (pbuf_copy(reflected, p) != ERR_OK) {
        pbuf_free(reflected);
        return 0;
    }

    struct ip_hdr *out_hdr = (struct ip_hdr *)reflected->payload;
    out_hdr->src.addr = dst_addr.addr;
    out_hdr->dest.addr = src_addr.addr;

    IPH_CHKSUM_SET(out_hdr, 0);
    IPH_CHKSUM_SET(out_hdr, inet_chksum(out_hdr, ip_hlen));

    if (input_netif->output == NULL) {
        pbuf_free(reflected);
        return 0;
    }

    ip4_addr_t route_addr = {.addr = src_addr.addr};
    err_t err = input_netif->output(input_netif, reflected, &route_addr);
    pbuf_free(reflected);

    if (err != ERR_OK) {
        ESP_LOGW(TAG, "reflect output failed: err=%d", (int)err);
        return 0;
    }

    pbuf_free(p);
    return 1;
}
