#ifndef UGV_CORE_SERVER_H
#define UGV_CORE_SERVER_H

#include "ugv_types.h"
#include "sensor_telemetry.h"
#include "dual_camera_manager.h"
#include "usb_ethernet_manager.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Class 5a: CoreServer — multithreaded C HTTP/MJPEG/JSON/Binary server */
typedef struct {
    pthread_mutex_t lock;
    pthread_t accept_thread;
    volatile int running;
    int listen_fd;
    int32_t port;
    char web_root[512];

    UgvPingMetrics ping;
    UgvControlCommand control;

    SensorTelemetry* sensors;
    DualCameraManager* cameras;
    UsbEthernetManager* net;
} CoreServer;

void core_server_init(CoreServer* self,
                      SensorTelemetry* sensors,
                      DualCameraManager* cameras,
                      UsbEthernetManager* net);

void core_server_set_web_root(CoreServer* self, const char* path);
bool core_server_start(CoreServer* self, int32_t port);
void core_server_stop(CoreServer* self);
bool core_server_is_running(const CoreServer* self);
int32_t core_server_get_port(const CoreServer* self);

void core_server_get_ping(CoreServer* self, UgvPingMetrics* out_ping);
void core_server_get_control(CoreServer* self, UgvControlCommand* out_cmd);
void core_server_set_control(CoreServer* self, int32_t mode, double throttle, double steering, int32_t estop);

#ifdef __cplusplus
}
#endif

#endif /* UGV_CORE_SERVER_H */
