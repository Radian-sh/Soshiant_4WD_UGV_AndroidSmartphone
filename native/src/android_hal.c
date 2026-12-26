#define _POSIX_C_SOURCE 200809L
#include "android_hal.h"
#include "ugv_core.h"
#include <string.h>
#include <time.h>

#ifdef __ANDROID__
#include <jni.h>
#include <android/log.h>

#define HAL_TAG "UGV_HAL"
#define HAL_LOGI(...) __android_log_print(ANDROID_LOG_INFO, HAL_TAG, __VA_ARGS__)

static JavaVM* g_jvm = NULL;
static jobject g_activity = NULL;

static JNIEnv* hal_get_env(bool* did_attach) {
    *did_attach = false;
    if (!g_jvm) return NULL;
    JNIEnv* env = NULL;
    jint res = (*g_jvm)->GetEnv(g_jvm, (void**)&env, JNI_VERSION_1_6);
    if (res == JNI_EDETACHED) {
        if ((*g_jvm)->AttachCurrentThread(g_jvm, &env, NULL) == JNI_OK) {
            *did_attach = true;
            return env;
        }
        return NULL;
    }
    return (res == JNI_OK) ? env : NULL;
}

static void hal_release_env(bool did_attach) {
    if (did_attach && g_jvm) {
        (*g_jvm)->DetachCurrentThread(g_jvm);
    }
}

static bool hal_call_bool_method(const char* method_name) {
    if (!g_jvm || !g_activity) return false;
    bool did_attach = false;
    JNIEnv* env = hal_get_env(&did_attach);
    if (!env) return false;

    jclass cls = (*env)->GetObjectClass(env, g_activity);
    jmethodID mid = (*env)->GetMethodID(env, cls, method_name, "()Z");
    bool result = false;
    if (mid) {
        result = ((*env)->CallBooleanMethod(env, g_activity, mid) == JNI_TRUE);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        result = false;
    }
    (*env)->DeleteLocalRef(env, cls);
    hal_release_env(did_attach);
    return result;
}

JNIEXPORT void JNICALL
Java_com_ugvcps_ugv_1cps_1app_MainActivity_nativeInitBridge(JNIEnv* env, jobject thiz) {
    (*env)->GetJavaVM(env, &g_jvm);
    if (g_activity) {
        (*env)->DeleteGlobalRef(env, g_activity);
    }
    g_activity = (*env)->NewGlobalRef(env, thiz);
    HAL_LOGI("JNI bridge initialized.");
}

JNIEXPORT void JNICALL
Java_com_ugvcps_ugv_1cps_1app_MainActivity_nativePushGps(
    JNIEnv* env, jobject thiz, jdouble lat, jdouble lon, jdouble alt, jint hasFix) {
    ugv_core_on_gps_update((double)lat, (double)lon, (double)alt, (int32_t)hasFix);
}

JNIEXPORT void JNICALL
Java_com_ugvcps_ugv_1cps_1app_MainActivity_nativePushBattery(
    JNIEnv* env, jobject thiz, jdouble socPct, jdouble voltageMv, jdouble tempC) {
    ugv_core_on_battery_update((double)socPct, (double)voltageMv, (double)tempC);
}

bool ugv_hal_set_landscape(void) { return hal_call_bool_method("halSetLandscapeMode"); }
bool ugv_hal_request_screen_on(void) { return hal_call_bool_method("halEnableKeepScreenOn"); }
bool ugv_hal_request_background_sleep_permission(void) { return hal_call_bool_method("halEnableBackgroundSleepExecution"); }
bool ugv_hal_request_camera_permission(void) { return hal_call_bool_method("halRequestCameraPermission"); }
bool ugv_hal_has_camera_permission(void) { return hal_call_bool_method("halHasCameraPermission"); }
bool ugv_hal_request_location_permission(void) { return hal_call_bool_method("halRequestLocationPermission"); }
bool ugv_hal_request_usb_permission(void) { return hal_call_bool_method("halRequestUsbEthernetPermission"); }
bool ugv_hal_is_usb_device_connected(void) { return hal_call_bool_method("halIsUsbDeviceConnected"); }
bool ugv_hal_is_ethernet_connected(void) { return hal_call_bool_method("halIsEthernetConnected"); }

bool ugv_hal_get_app_files_dir(char* out_buf, int buf_size) {
    if (!out_buf || buf_size <= 1 || !g_jvm || !g_activity) return false;
    bool did_attach = false;
    JNIEnv* env = hal_get_env(&did_attach);
    if (!env) return false;

    jclass cls = (*env)->GetObjectClass(env, g_activity);
    jmethodID mid = (*env)->GetMethodID(env, cls, "halGetFilesDir", "()Ljava/lang/String;");
    bool ok = false;
    if (mid) {
        jstring jpath = (jstring)(*env)->CallObjectMethod(env, g_activity, mid);
        if (jpath) {
            const char* utf = (*env)->GetStringUTFChars(env, jpath, NULL);
            if (utf) {
                strncpy(out_buf, utf, (size_t)(buf_size - 1));
                out_buf[buf_size - 1] = '\0';
                (*env)->ReleaseStringUTFChars(env, jpath, utf);
                ok = true;
            }
            (*env)->DeleteLocalRef(env, jpath);
        }
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        ok = false;
    }
    (*env)->DeleteLocalRef(env, cls);
    hal_release_env(did_attach);
    return ok;
}

#else
bool ugv_hal_set_landscape(void) { return true; }
bool ugv_hal_request_screen_on(void) { return true; }
bool ugv_hal_request_background_sleep_permission(void) { return true; }
bool ugv_hal_request_camera_permission(void) { return true; }
bool ugv_hal_has_camera_permission(void) { return true; }
bool ugv_hal_request_location_permission(void) { return true; }
bool ugv_hal_request_usb_permission(void) { return true; }
bool ugv_hal_is_usb_device_connected(void) { return false; }
bool ugv_hal_is_ethernet_connected(void) { return false; }
bool ugv_hal_get_app_files_dir(char* out_buf, int buf_size) {
    if (!out_buf || buf_size <= 2) return false;
    strncpy(out_buf, ".", (size_t)(buf_size - 1));
    out_buf[buf_size - 1] = '\0';
    return true;
}
#endif

int64_t ugv_time_epoch_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int64_t)ts.tv_sec * 1000LL + (int64_t)(ts.tv_nsec / 1000000LL);
}

int64_t ugv_time_monotonic_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000LL + (int64_t)(ts.tv_nsec / 1000000LL);
}
