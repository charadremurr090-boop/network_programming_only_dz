#include <stdio.h>

#define OUTER_MTU 1500
#define IPV4_HDR 20
#define IPV6_HDR 40
#define UDP_HDR 8
#define WG_HDR 16
#define WG_TAG 16
#define OVPN_GCM_HDR 5
#define OVPN_GCM_TAG 16
#define OVPN_LEGACY_HMAC 20
#define OVPN_LEGACY_IV 16
#define OVPN_LEGACY_OPCODE 1

int wg_overhead(int outer_hdr) {
    return outer_hdr + UDP_HDR + WG_HDR + WG_TAG;
}
int ovpn_gcm_overhead(int outer_hdr) {
    return outer_hdr + UDP_HDR + OVPN_GCM_HDR + OVPN_GCM_TAG;
}
int ovpn_legacy_overhead(int outer_hdr) {
    return outer_hdr + UDP_HDR + OVPN_LEGACY_OPCODE + OVPN_LEGACY_IV + OVPN_LEGACY_HMAC;
}

void print_case(const char *label, int overhead) {
    int tunnel_mtu = OUTER_MTU - overhead;
    printf("%-32s overhead=%3d bytes  tunnel_mtu=%4d\n", label, overhead, tunnel_mtu);
}

void sweep(const char *label, int tunnel_mtu) {
    int sizes[] = { 1500, 1472, 1450, 1440, 1420, 1400, 1350, 1300 };
    int n = (int)(sizeof sizes / sizeof sizes[0]);
    printf("\n%s, tunnel MTU = %d\n", label, tunnel_mtu);
    printf("%-10s %-8s\n", "payload", "result");
    for (int i = 0; i < n; i++) {
        int fits = sizes[i] <= tunnel_mtu;
        printf("%-10d %-8s\n", sizes[i], fits ? "OK" : "FRAGMENTED/DROPPED (DF set)");
    }
}

int main(void) {
    printf("Outer link MTU = %d\n\n", OUTER_MTU);

    print_case("WireGuard, IPv4 outer", wg_overhead(IPV4_HDR));
    print_case("WireGuard, IPv6 outer", wg_overhead(IPV6_HDR));
    print_case("OpenVPN AES-256-GCM, IPv4 outer", ovpn_gcm_overhead(IPV4_HDR));
    print_case("OpenVPN legacy CBC+HMAC-SHA1, IPv4 outer", ovpn_legacy_overhead(IPV4_HDR));

    sweep("WireGuard (IPv4 outer)", OUTER_MTU - wg_overhead(IPV4_HDR));
    sweep("OpenVPN AES-256-GCM (IPv4 outer)", OUTER_MTU - ovpn_gcm_overhead(IPV4_HDR));

    return 0;
}
