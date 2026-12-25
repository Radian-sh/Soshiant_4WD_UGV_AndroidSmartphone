#include "ugv_core.h"
#include "android_hal.h"
#include "display_config.h"
#include "power_wake_manager.h"
#include "sensor_telemetry.h"
#include "dual_camera_manager.h"
#include "usb_ethernet_manager.h"
#include "core_server.h"
#include <string.h>

static struct {
    bool initialized;
    DisplayConfig display;
    PowerWakeManager power;
    SensorTelemetry sensors;
    DualCameraManager cameras;
    UsbEthernetManager usb_eth;
    CoreServer server;
} g_ugv;

UGV_API int32_t ugv_core_init(int32_t initial_sampling_ms) {
    if (g_ugv.initialized) return 1;

    display_config_init(&g_ugv.display);
    power_wake_init(&g_ugv.power);
    sensor_telemetry_init(&g_ugv.sensors, initial_sampling_ms);
    dual_camera_init(&g_ugv.cameras);
    usb_ethernet_init(&g_ugv.usb_eth);
    core_server_init(&g_ugv.server, &g_ugv.sensors, &g_ugv.cameras, &g_ugv.usb_eth);

    display_config_enforce_landscape(&g_ugv.display);
    power_wake_enable_screen_on(&g_ugv.power);
    power_wake_enable_sleep_execution(&g_ugv.power);
    sensor_telemetry_start(&g_ugv.sensors);
    dual_camera_request_permission(&g_ugv.cameras);
    dual_camera_start(&g_ugv.cameras);
    usb_ethernet_refresh(&g_ugv.usb_eth);

    g_ugv.initialized = true;
    return 1;
}

UGV_API void ugv_core_shutdown(void) {
    if (!g_ugv.initialized) return;
    core_server_stop(&g_ugv.server);
    dual_camera_stop(&g_ugv.cameras);
    sensor_telemetry_stop(&g_ugv.sensors);
    g_ugv.initialized = false;
}

UGV_API int32_t ugv_core_enforce_landscape(void) {
    return display_config_enforce_landscape(&g_ugv.display) ? 1 : 0;
}

UGV_API int32_t ugv_core_enable_wake_and_sleep_permissions(void) {
    bool a = power_wake_enable_screen_on(&g_ugv.power);
    bool b = power_wake_enable_sleep_execution(&g_ugv.power);
    return (a && b) ? 1 : 0;
}

UGV_API void ugv_core_set_sampling_ms(int32_t sampling_ms) {
    sensor_telemetry_set_sampling_ms(&g_ugv.sensors, sampling_ms);
}

UGV_API int32_t ugv_core_get_sampling_ms(void) {
    return sensor_telemetry_get_sampling_ms(&g_ugv.sensors);
}

UGV_API int32_t ugv_core_start_cameras(void) {
    return dual_camera_start(&g_ugv.cameras) ? 1 : 0;
}

UGV_API void ugv_core_stop_cameras(void) {
    dual_camera_stop(&g_ugv.cameras);
}

UGV_API void ugv_core_set_web_root(const char* web_root_path) {
    core_server_set_web_root(&g_ugv.server, web_root_path);
}

UGV_API int32_t ugv_core_start_server(int32_t port) {
    return core_server_start(&g_ugv.server, port) ? 1 : 0;
}

UGV_API void ugv_core_stop_server(void) {
    core_server_stop(&g_ugv.server);
}

UGV_API int32_t ugv_core_request_usb_permission(void) {
    return usb_ethernet_request_permission(&g_ugv.usb_eth) ? 1 : 0;
}

UGV_API int32_t ugv_core_get_app_files_dir(char* out_buf, int32_t max_len) {
    return ugv_hal_get_app_files_dir(out_buf, max_len) ? 1 : 0;
}

UGV_API void ugv_core_get_snapshot(UgvTelemetrySnapshot* out_snapshot) {
    if (!out_snapshot) return;
    memset(out_snapshot, 0, sizeof(*out_snapshot));
    if (!g_ugv.initialized) return;

    usb_ethernet_refresh(&g_ugv.usb_eth);
    sensor_telemetry_read(&g_ugv.sensors,
                          &out_snapshot->accel,
                          &out_snapshot->gyro,
                          &out_snapshot->mag,
                          &out_snapshot->gps,
                          &out_snapshot->battery,
                          &out_snapshot->sampling_time_ms);

    core_server_get_ping(&g_ugv.server, &out_snapshot->ping);
    core_server_get_control(&g_ugv.server, &out_snapshot->control);

    out_snapshot->usb_connected = usb_ethernet_is_usb_open(&g_ugv.usb_eth) ? 1 : 0;
    out_snapshot->lan_connected = usb_ethernet_is_lan_open(&g_ugv.usb_eth) ? 1 : 0;
    out_snapshot->server_running = core_server_is_running(&g_ugv.server) ? 1 : 0;
    out_snapshot->server_port = core_server_get_port(&g_ugv.server);
    out_snapshot->front_cam_active = dual_camera_is_front_active(&g_ugv.cameras) ? 1 : 0;
    out_snapshot->back_cam_active = dual_camera_is_back_active(&g_ugv.cameras) ? 1 : 0;
    out_snapshot->landscape_locked = display_config_is_locked(&g_ugv.display) ? 1 : 0;
    out_snapshot->screen_wake_active = power_wake_is_screen_on(&g_ugv.power) ? 1 : 0;
    out_snapshot->sleep_service_active = power_wake_is_sleep_active(&g_ugv.power) ? 1 : 0;
    out_snapshot->timestamp_ms = ugv_time_epoch_ms();
    usb_ethernet_get_ip(&g_ugv.usb_eth, out_snapshot->ip_address, sizeof(out_snapshot->ip_address));
}

void ugv_core_on_gps_update(double lat, double lon, double alt, int32_t has_fix) {
    sensor_telemetry_update_gps(&g_ugv.sensors, lat, lon, alt, has_fix);
}

void ugv_core_on_battery_update(double soc_pct, double voltage_mv, double temp_c) {
    sensor_telemetry_update_battery(&g_ugv.sensors, soc_pct, voltage_mv, temp_c);
}
