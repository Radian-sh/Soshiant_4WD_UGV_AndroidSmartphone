#ifndef UGV_SENSOR_TELEMETRY_H
#define UGV_SENSOR_TELEMETRY_H

#include "ugv_types.h"
#include "butterworth_filter.h"
#include <pthread.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Class 3: SensorTelemetry — IMU (Accel, Gyro, Mag x,y,z + P,R,Y), GPS, Battery, Ts loop */
typedef struct {
    pthread_mutex_t lock;
    pthread_t worker_thread;
    volatile int running;

    int32_t sampling_time_ms;

    Butterworth3Axis accel_lpf;
    Butterworth3Axis gyro_lpf;
    Butterworth3Axis mag_lpf;

    double raw_ax, raw_ay, raw_az;
    double raw_gx, raw_gy, raw_gz;
    double raw_mx, raw_my, raw_mz;

    double fused_pitch_rad;
    double fused_roll_rad;
    double fused_yaw_rad;

    UgvImuSensorData accel;
    UgvImuSensorData gyro;
    UgvImuSensorData mag;
    UgvGpsData gps;
    UgvBatteryData battery;
} SensorTelemetry;

void sensor_telemetry_init(SensorTelemetry* self, int32_t initial_sampling_ms);
bool sensor_telemetry_start(SensorTelemetry* self);
void sensor_telemetry_stop(SensorTelemetry* self);

void sensor_telemetry_set_sampling_ms(SensorTelemetry* self, int32_t sampling_ms);
int32_t sensor_telemetry_get_sampling_ms(SensorTelemetry* self);

void sensor_telemetry_update_gps(SensorTelemetry* self, double lat, double lon, double alt, int32_t has_fix);
void sensor_telemetry_update_battery(SensorTelemetry* self, double soc_pct, double voltage_mv, double temp_c);

void sensor_telemetry_read(SensorTelemetry* self,
                           UgvImuSensorData* out_accel,
                           UgvImuSensorData* out_gyro,
                           UgvImuSensorData* out_mag,
                           UgvGpsData* out_gps,
                           UgvBatteryData* out_battery,
                           int32_t* out_sampling_ms);

#ifdef __cplusplus
}
#endif

#endif /* UGV_SENSOR_TELEMETRY_H */
