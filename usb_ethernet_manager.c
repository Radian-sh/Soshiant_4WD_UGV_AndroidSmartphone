#define _DEFAULT_SOURCE
#include "usb_ethernet_manager.h"
#include "android_hal.h"
#include <string.h>
#include <stdio.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <netinet/in.h>

static bool is_ethernet_iface_name(const char* name) {
    if (!name) return false;
    return (strncmp(name, "eth", 3) == 0 ||
            strncmp(name, "usb", 3) == 0 ||
            strncmp(name, "enx", 3) == 0 ||
            strncmp(name, "enp", 3) == 0);
}

void usb_ethernet_init(UsbEthernetManager* self) {
    if (!self) return;
    memset(self, 0, sizeof(*self));
    strncpy(self->ip_address, "0.0.0.0", sizeof(self->ip_address) - 1);
}

bool usb_ethernet_request_permission(UsbEthernetManager* self) {
    (void)self;
    return ugv_hal_request_usb_permission();
}

void usb_ethernet_refresh(UsbEthernetManager* self) {
    if (!self) return;
    self->usb_connected = ugv_hal_is_usb_device_connected();
    bool hal_eth = ugv_hal_is_ethernet_connected();

    char eth_ip[64] = {0};
    char fallback_ip[64] = {0};

    struct ifaddrs* ifaddr = NULL;
    if (getifaddrs(&ifaddr) == 0 && ifaddr) {
        for (struct ifaddrs* ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
            if ((ifa->ifa_flags & IFF_UP) == 0 || (ifa->ifa_flags & IFF_LOOPBACK) != 0) continue;

            struct sockaddr_in* sa = (struct sockaddr_in*)ifa->ifa_addr;
            char addr_str[INET_ADDRSTRLEN] = {0};
            if (!inet_ntop(AF_INET, &sa->sin_addr, addr_str, sizeof(addr_str))) continue;

            if (is_ethernet_iface_name(ifa->ifa_name)) {
                strncpy(eth_ip, addr_str, sizeof(eth_ip) - 1);
            } else if (fallback_ip[0] == '\0') {
                strncpy(fallback_ip, addr_str, sizeof(fallback_ip) - 1);
            }
        }
        freeifaddrs(ifaddr);
    }

    self->lan_connected = (hal_eth || eth_ip[0] != '\0');
    if (eth_ip[0] != '\0') {
        strncpy(self->ip_address, eth_ip, sizeof(self->ip_address) - 1);
    } else if (fallback_ip[0] != '\0') {
        strncpy(self->ip_address, fallback_ip, sizeof(self->ip_address) - 1);
    } else {
        strncpy(self->ip_address, "0.0.0.0", sizeof(self->ip_address) - 1);
    }
    self->ip_address[sizeof(self->ip_address) - 1] = '\0';
}

bool usb_ethernet_is_usb_open(const UsbEthernetManager* self) {
    return self ? self->usb_connected : false;
}

bool usb_ethernet_is_lan_open(const UsbEthernetManager* self) {
    return self ? self->lan_connected : false;
}

void usb_ethernet_get_ip(const UsbEthernetManager* self, char* out_buf, int buf_size) {
    if (!out_buf || buf_size <= 0) return;
    if (!self) {
        strncpy(out_buf, "0.0.0.0", (size_t)(buf_size - 1));
    } else {
        strncpy(out_buf, self->ip_address, (size_t)(buf_size - 1));
    }
    out_buf[buf_size - 1] = '\0';
}
