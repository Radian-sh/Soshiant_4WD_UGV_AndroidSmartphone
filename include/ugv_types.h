#ifndef UGV_TYPES_H
#define UGV_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__GNUC__) || defined(__clang__)
  #define UGV_API __attribute__((visibility("default"))) __attribute__((used))
#else
  #define UGV_API
#endif

#define UGV_DEFAULT_SAMPLING_MS  50      /* Initial Ts = 50 ms (20 Hz) */
#define UGV_MIN_SAMPLING_MS      5       /* Max 200 Hz */
#define UGV_MAX_SAMPLING_MS      5000    /* Min 0.2 Hz */
#define UGV_DEFAULT_PORT         8080    /* Default 4-digit server port */
#define UGV_MAX_JPEG_BYTES       (512 * 1024) /* 512 KB zero-GC slot per camera */

/* 3-axis + Pitch/Roll/Yaw data block for each IMU sensor */
typedef struct {
    double x;
    double y;
    double z;
    double pitch;
    double roll;
    double yaw;
} UgvImuSensorData;

/* GPS telemetry block */
typedef struct {
    double latitude;
    double longitude;
    double altitude;
    int32_t has_fix;
    int32_t reserved;
} UgvGpsData;

/* Smartphone battery block */
typedef struct {
    double soc_percent;    /* 0..100 % */
    double voltage_mv;     /* millivolts */
    double temperature_c;  /* Celsius */
} UgvBatteryData;

/* Bidirectional latency / ping measurements (ms) */
typedef struct {
    double rx_ping_ms;     /* Smartphone -> Operator receive ping (ms) */
    double tx_ping_ms;     /* Operator -> Smartphone send ping reported by phone (ms) */
    double rtt_ms;         /* Full round-trip time tau_k (ms) */
    double clock_offset_ms;/* Estimated NTP-style clock offset (ms) */
    int64_t last_sync_ms;  /* Monotonic phone timestamp of last ping */
} UgvPingMetrics;

/* Control mode & command state (shared between JS Control Page & Python PC DDPG) */
typedef enum {
    UGV_MODE_MANUAL = 0,
    UGV_MODE_AUTO_DDPG = 1
} UgvControlMode;

typedef struct {
    int32_t mode;          /* 0 = Manual Joystick, 1 = Automatic RL DDPG */
    int32_t emergency_stop;
    double throttle;       /* [-1.0, +1.0] */
    double steering;       /* [-1.0, +1.0] */
    int64_t command_seq;
} UgvControlCommand;

/* Unified telemetry snapshot passed via dart:ffi (fixed layout, zero heap alloc) */
typedef struct {
    UgvImuSensorData accel;   /* m/s^2 + pitch/roll/yaw (deg) */
    UgvImuSensorData gyro;    /* rad/s + pitch/roll/yaw (rad/s) */
    UgvImuSensorData mag;     /* uT    + pitch/roll/yaw (deg) */
    UgvGpsData gps;
    UgvBatteryData battery;
    UgvPingMetrics ping;
    UgvControlCommand control;
    int32_t sampling_time_ms;
    int32_t usb_connected;    /* 1 when USB-to-LAN device open */
    int32_t lan_connected;    /* 1 when Ethernet interface up */
    int32_t server_running;   /* 1 when C HTTP server active */
    int32_t server_port;      /* 4-digit port (1000..9999) */
    int32_t front_cam_active;
    int32_t back_cam_active;
    int32_t landscape_locked;
    int32_t screen_wake_active;
    int32_t sleep_service_active;
    int64_t timestamp_ms;     /* Epoch milliseconds */
    char ip_address[64];      /* Active Ethernet or Wi-Fi IPv4 */
} UgvTelemetrySnapshot;

#ifdef __cplusplus
}
#endif

#endif /* UGV_TYPES_H */
