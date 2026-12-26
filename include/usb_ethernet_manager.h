#ifndef UGV_USB_ETHERNET_MANAGER_H
#define UGV_USB_ETHERNET_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Class 6: UsbEthernetManager — USB-to-LAN connection monitor & IP resolver */
typedef struct {
    bool usb_connected;
    bool lan_connected;
    char ip_address[64];
} UsbEthernetManager;

void usb_ethernet_init(UsbEthernetManager* self);
bool usb_ethernet_request_permission(UsbEthernetManager* self);
void usb_ethernet_refresh(UsbEthernetManager* self);
bool usb_ethernet_is_usb_open(const UsbEthernetManager* self);
bool usb_ethernet_is_lan_open(const UsbEthernetManager* self);
void usb_ethernet_get_ip(const UsbEthernetManager* self, char* out_buf, int buf_size);

#ifdef __cplusplus
}
#endif

#endif /* UGV_USB_ETHERNET_MANAGER_H */
