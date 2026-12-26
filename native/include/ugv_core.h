#ifndef UGV_CORE_H
#define UGV_CORE_H

#include "ugv_types.h"

#ifdef __cplusplus
extern "C" {
#endif

UGV_API int32_t ugv_core_init(int32_t initial_sampling_ms);
UGV_API void    ugv_core_shutdown(void);

UGV_API int32_t ugv_core_enforce_landscape(void);
UGV_API int32_t ugv_core_enable_wake_and_sleep_permissions(void);

UGV_API void    ugv_core_set_sampling_ms(int32_t sampling_ms);
UGV_API int32_t ugv_core_get_sampling_ms(void);

UGV_API int32_t ugv_core_start_cameras(void);
UGV_API void    ugv_core_stop_cameras(void);

UGV_API void    ugv_core_set_web_root(const char* web_root_path);
UGV_API int32_t ugv_core_start_server(int32_t port);
UGV_API void    ugv_core_stop_server(void);

UGV_API int32_t ugv_core_request_usb_permission(void);
UGV_API int32_t ugv_core_get_app_files_dir(char* out_buf, int32_t max_len);

UGV_API void    ugv_core_get_snapshot(UgvTelemetrySnapshot* out_snapshot);

void ugv_core_on_gps_update(double lat, double lon, double alt, int32_t has_fix);
void ugv_core_on_battery_update(double soc_pct, double voltage_mv, double temp_c);

#ifdef __cplusplus
}
#endif

#endif /* UGV_CORE_H */
