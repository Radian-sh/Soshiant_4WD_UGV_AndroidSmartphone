#define _POSIX_C_SOURCE 200809L
#include "sensor_telemetry.h"
#include "android_hal.h"
#include <math.h>
#include <string.h>
#include <time.h>

#ifdef __ANDROID__
#include <android/sensor.h>
#include <android/looper.h>
#include <android/log.h>
#define SENS_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "UGV_SENSOR", __VA_ARGS__)
#else
#define SENS_LOGI(...) ((void)0)
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define RAD_TO_DEG (180.0 / M_PI)

static double clamp_sampling_cutoff(double fs) {
    double fc = 0.25 * fs;
    if (fc < 0.5) fc = 0.5;
    if (fc > 20.0) fc = 20.0;
    return fc;
}

static void sleep_ms(int32_t ms) {
    struct timespec req;
    req.tv_sec = ms / 1000;
    req.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&req, NULL);
}

static void compute_filtered_and_orientation(SensorTelemetry* self, double dt_sec) {
    double fax, fay, faz;
    double fgx, fgy, fgz;
    double fmx, fmy, fmz;

    butterworth3_process(&self->accel_lpf, self->raw_ax, self->raw_ay, self->raw_az, &fax, &fay, &faz);
    butterworth3_process(&self->gyro_lpf,  self->raw_gx, self->raw_gy, self->raw_gz, &fgx, &fgy, &fgz);
    butterworth3_process(&self->mag_lpf,   self->raw_mx, self->raw_my, self->raw_mz, &fmx, &fmy, &fmz);

    double acc_roll_rad  = atan2(fay, faz);
    double acc_pitch_rad = atan2(-fax, sqrt(fay * fay + faz * faz));

    double cos_p = cos(acc_pitch_rad);
    double sin_p = sin(acc_pitch_rad);
    double cos_r = cos(acc_roll_rad);
    double sin_r = sin(acc_roll_rad);

    double mag_xh = fmx * cos_p + fmz * sin_p;
    double mag_yh = fmx * sin_r * sin_p + fmy * cos_r - fmz * sin_r * cos_p;
    double mag_yaw_rad = atan2(-mag_yh, mag_xh);

    const double alpha = 0.96;
    self->fused_pitch_rad = alpha * (self->fused_pitch_rad + fgx * dt_sec) + (1.0 - alpha) * acc_pitch_rad;
    self->fused_roll_rad  = alpha * (self->fused_roll_rad  + fgy * dt_sec) + (1.0 - alpha) * acc_roll_rad;
    self->fused_yaw_rad   = alpha * (self->fused_yaw_rad   + fgz * dt_sec) + (1.0 - alpha) * mag_yaw_rad;

    self->accel.x = fax;
    self->accel.y = fay;
    self->accel.z = faz;
    self->accel.pitch = acc_pitch_rad * RAD_TO_DEG;
    self->accel.roll  = acc_roll_rad * RAD_TO_DEG;
    self->accel.yaw   = self->fused_yaw_rad * RAD_TO_DEG;

    /* Gyroscope angular velocity in rad/s (x, y, z and Pitch, Roll, Yaw axes) */
    self->gyro.x = fgx;
    self->gyro.y = fgy;
    self->gyro.z = fgz;
    self->gyro.pitch = fgx;
    self->gyro.roll  = fgy;
    self->gyro.yaw   = fgz;

    self->mag.x = fmx;
    self->mag.y = fmy;
    self->mag.z = fmz;
    self->mag.pitch = self->fused_pitch_rad * RAD_TO_DEG;
    self->mag.roll  = self->fused_roll_rad * RAD_TO_DEG;
    self->mag.yaw   = mag_yaw_rad * RAD_TO_DEG;
}

static void* sensor_worker_main(void* arg) {
    SensorTelemetry* self = (SensorTelemetry*)arg;

#ifdef __ANDROID__
    ASensorManager* mgr = ASensorManager_getInstanceForPackage("com.ugvcps.ugv_cps_app");
    ALooper* looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    ASensorEventQueue* queue = NULL;

    const ASensor* accel_sensor = NULL;
    const ASensor* gyro_sensor  = NULL;
    const ASensor* mag_sensor   = NULL;

    int32_t last_configured_ms = -1;

    if (mgr && looper) {
        queue = ASensorManager_createEventQueue(mgr, looper, ALOOPER_POLL_CALLBACK, NULL, NULL);
        accel_sensor = ASensorManager_getDefaultSensor(mgr, ASENSOR_TYPE_ACCELEROMETER);
        gyro_sensor  = ASensorManager_getDefaultSensor(mgr, ASENSOR_TYPE_GYROSCOPE);
        mag_sensor   = ASensorManager_getDefaultSensor(mgr, ASENSOR_TYPE_MAGNETIC_FIELD);

        if (queue) {
            if (accel_sensor) ASensorEventQueue_enableSensor(queue, accel_sensor);
            if (gyro_sensor)  ASensorEventQueue_enableSensor(queue, gyro_sensor);
            if (mag_sensor)   ASensorEventQueue_enableSensor(queue, mag_sensor);
        }
    }

    int64_t prev_t = ugv_time_monotonic_ms();

    while (self->running) {
        int32_t ts_ms = sensor_telemetry_get_sampling_ms(self);

        if (queue && ts_ms != last_configured_ms) {
            int32_t us = ts_ms * 1000;
            if (accel_sensor) ASensorEventQueue_setEventRate(queue, accel_sensor, us);
            if (gyro_sensor)  ASensorEventQueue_setEventRate(queue, gyro_sensor, us);
            if (mag_sensor)   ASensorEventQueue_setEventRate(queue, mag_sensor, us);
            last_configured_ms = ts_ms;
            SENS_LOGI("Configured hardware IMU sampling period Ts = %d ms", ts_ms);
        }

        if (queue) {
            ASensorEvent events[32];
            ssize_t count = ASensorEventQueue_getEvents(queue, events, 32);
            pthread_mutex_lock(&self->lock);
            for (ssize_t i = 0; i < count; ++i) {
                switch (events[i].type) {
                    case ASENSOR_TYPE_ACCELEROMETER:
                        self->raw_ax = events[i].acceleration.x;
                        self->raw_ay = events[i].acceleration.y;
                        self->raw_az = events[i].acceleration.z;
                        break;
                    case ASENSOR_TYPE_GYROSCOPE:
                        self->raw_gx = events[i].vector.x;
                        self->raw_gy = events[i].vector.y;
                        self->raw_gz = events[i].vector.z;
                        break;
                    case ASENSOR_TYPE_MAGNETIC_FIELD:
                        self->raw_mx = events[i].magnetic.x;
                        self->raw_my = events[i].magnetic.y;
                        self->raw_mz = events[i].magnetic.z;
                        break;
                    default:
                        break;
                }
            }
            pthread_mutex_unlock(&self->lock);
        }

        int64_t now_t = ugv_time_monotonic_ms();
        double dt_sec = (double)(now_t - prev_t) / 1000.0;
        if (dt_sec <= 0.0 || dt_sec > 2.0) dt_sec = (double)ts_ms / 1000.0;
        prev_t = now_t;

        pthread_mutex_lock(&self->lock);
        compute_filtered_and_orientation(self, dt_sec);
        pthread_mutex_unlock(&self->lock);

        sleep_ms(ts_ms);
    }

    if (mgr && queue) {
        if (accel_sensor) ASensorEventQueue_disableSensor(queue, accel_sensor);
        if (gyro_sensor)  ASensorEventQueue_disableSensor(queue, gyro_sensor);
        if (mag_sensor)   ASensorEventQueue_disableSensor(queue, mag_sensor);
        ASensorManager_destroyEventQueue(mgr, queue);
    }
#else
    while (self->running) {
        int32_t ts_ms = sensor_telemetry_get_sampling_ms(self);
        pthread_mutex_lock(&self->lock);
        self->raw_az = 9.81;
        compute_filtered_and_orientation(self, (double)ts_ms / 1000.0);
        pthread_mutex_unlock(&self->lock);
        sleep_ms(ts_ms);
    }
#endif
    return NULL;
}

void sensor_telemetry_init(SensorTelemetry* self, int32_t initial_sampling_ms) {
    if (!self) return;
    memset(self, 0, sizeof(*self));
    pthread_mutex_init(&self->lock, NULL);

    if (initial_sampling_ms < UGV_MIN_SAMPLING_MS) initial_sampling_ms = UGV_DEFAULT_SAMPLING_MS;
    if (initial_sampling_ms > UGV_MAX_SAMPLING_MS) initial_sampling_ms = UGV_MAX_SAMPLING_MS;
    self->sampling_time_ms = initial_sampling_ms;

    double fs = 1000.0 / (double)initial_sampling_ms;
    double fc = clamp_sampling_cutoff(fs);
    butterworth3_init(&self->accel_lpf, fs, fc);
    butterworth3_init(&self->gyro_lpf,  fs, fc);
    butterworth3_init(&self->mag_lpf,   fs, fc);
}

bool sensor_telemetry_start(SensorTelemetry* self) {
    if (!self) return false;
    if (self->running) return true;
    ugv_hal_request_location_permission();
    self->running = 1;
    if (pthread_create(&self->worker_thread, NULL, sensor_worker_main, self) != 0) {
        self->running = 0;
        return false;
    }
    return true;
}

void sensor_telemetry_stop(SensorTelemetry* self) {
    if (!self || !self->running) return;
    self->running = 0;
    pthread_join(self->worker_thread, NULL);
}

void sensor_telemetry_set_sampling_ms(SensorTelemetry* self, int32_t sampling_ms) {
    if (!self) return;
    if (sampling_ms < UGV_MIN_SAMPLING_MS) sampling_ms = UGV_MIN_SAMPLING_MS;
    if (sampling_ms > UGV_MAX_SAMPLING_MS) sampling_ms = UGV_MAX_SAMPLING_MS;

    pthread_mutex_lock(&self->lock);
    self->sampling_time_ms = sampling_ms;
    double fs = 1000.0 / (double)sampling_ms;
    double fc = clamp_sampling_cutoff(fs);
    butterworth3_reconfigure(&self->accel_lpf, fs, fc);
    butterworth3_reconfigure(&self->gyro_lpf,  fs, fc);
    butterworth3_reconfigure(&self->mag_lpf,   fs, fc);
    pthread_mutex_unlock(&self->lock);
}

int32_t sensor_telemetry_get_sampling_ms(SensorTelemetry* self) {
    if (!self) return UGV_DEFAULT_SAMPLING_MS;
    pthread_mutex_lock(&self->lock);
    int32_t val = self->sampling_time_ms;
    pthread_mutex_unlock(&self->lock);
    return val;
}

void sensor_telemetry_update_gps(SensorTelemetry* self, double lat, double lon, double alt, int32_t has_fix) {
    if (!self) return;
    pthread_mutex_lock(&self->lock);
    self->gps.latitude = lat;
    self->gps.longitude = lon;
    self->gps.altitude = alt;
    self->gps.has_fix = has_fix;
    pthread_mutex_unlock(&self->lock);
}

void sensor_telemetry_update_battery(SensorTelemetry* self, double soc_pct, double voltage_mv, double temp_c) {
    if (!self) return;
    pthread_mutex_lock(&self->lock);
    self->battery.soc_percent = soc_pct;
    self->battery.voltage_mv = voltage_mv;
    self->battery.temperature_c = temp_c;
    pthread_mutex_unlock(&self->lock);
}

void sensor_telemetry_read(SensorTelemetry* self,
                           UgvImuSensorData* out_accel,
                           UgvImuSensorData* out_gyro,
                           UgvImuSensorData* out_mag,
                           UgvGpsData* out_gps,
                           UgvBatteryData* out_battery,
                           int32_t* out_sampling_ms) {
    if (!self) return;
    pthread_mutex_lock(&self->lock);
    if (out_accel)       *out_accel = self->accel;
    if (out_gyro)        *out_gyro = self->gyro;
    if (out_mag)         *out_mag = self->mag;
    if (out_gps)         *out_gps = self->gps;
    if (out_battery)     *out_battery = self->battery;
    if (out_sampling_ms) *out_sampling_ms = self->sampling_time_ms;
    pthread_mutex_unlock(&self->lock);
}
