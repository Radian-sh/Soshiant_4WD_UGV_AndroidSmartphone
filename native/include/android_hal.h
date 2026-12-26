#ifndef UGV_ANDROID_HAL_H
#define UGV_ANDROID_HAL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool ugv_hal_set_landscape(void);
bool ugv_hal_request_screen_on(void);
bool ugv_hal_request_background_sleep_permission(void);
bool ugv_hal_request_camera_permission(void);
bool ugv_hal_has_camera_permission(void);
bool ugv_hal_request_location_permission(void);
bool ugv_hal_request_usb_permission(void);
bool ugv_hal_is_usb_device_connected(void);
bool ugv_hal_is_ethernet_connected(void);
bool ugv_hal_get_app_files_dir(char* out_buf, int buf_size);

int64_t ugv_time_epoch_ms(void);
int64_t ugv_time_monotonic_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* UGV_ANDROID_HAL_H */
