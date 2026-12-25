#include "dual_camera_manager.h"
#include "android_hal.h"
#include <stdlib.h>
#include <string.h>

#ifdef __ANDROID__
#include <camera/NdkCameraManager.h>
#include <camera/NdkCameraDevice.h>
#include <camera/NdkCameraCaptureSession.h>
#include <camera/NdkCameraMetadata.h>
#include <media/NdkImageReader.h>
#include <android/log.h>

#define CAM_TAG "UGV_DUAL_CAM"
#define CAM_LOGI(...) __android_log_print(ANDROID_LOG_INFO, CAM_TAG, __VA_ARGS__)
#define CAM_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, CAM_TAG, __VA_ARGS__)

#define CAM_CAPTURE_WIDTH   640
#define CAM_CAPTURE_HEIGHT  480

typedef struct {
    ACameraDevice* device;
    AImageReader* reader;
    ANativeWindow* window;
    ACameraOutputTarget* target;
    ACaptureSessionOutput* session_output;
    ACaptureSessionOutputContainer* container;
    ACaptureRequest* request;
    ACameraCaptureSession* session;
    UgvCameraChannel* channel;
} AndroidCamPipeline;

static void on_image_available(void* context, AImageReader* reader) {
    UgvCameraChannel* ch = (UgvCameraChannel*)context;
    if (!ch || !reader) return;

    AImage* image = NULL;
    if (AImageReader_acquireLatestImage(reader, &image) != AMEDIA_OK || !image) {
        return;
    }

    uint8_t* data = NULL;
    int len = 0;
    if (AImage_getPlaneData(image, 0, &data, &len) == AMEDIA_OK && data && len > 0) {
        if (len <= UGV_MAX_JPEG_BYTES) {
            pthread_mutex_lock(&ch->lock);
            memcpy(ch->jpeg_buf, data, (size_t)len);
            ch->jpeg_len = len;
            ch->frame_seq++;
            pthread_mutex_unlock(&ch->lock);
        }
    }
    AImage_delete(image);
}

static void on_device_disconnected(void* context, ACameraDevice* device) {
    UgvCameraChannel* ch = (UgvCameraChannel*)context;
    if (ch) ch->active = 0;
    CAM_LOGE("Camera disconnected.");
}

static void on_device_error(void* context, ACameraDevice* device, int error) {
    UgvCameraChannel* ch = (UgvCameraChannel*)context;
    if (ch) ch->active = 0;
    CAM_LOGE("Camera error code: %d", error);
}

static void on_session_closed(void* context, ACameraCaptureSession* session) {}
static void on_session_ready(void* context, ACameraCaptureSession* session) {}
static void on_session_active(void* context, ACameraCaptureSession* session) {}

static void stop_channel_pipeline(UgvCameraChannel* ch) {
    if (!ch || !ch->native_handle) return;
    AndroidCamPipeline* p = (AndroidCamPipeline*)ch->native_handle;

    if (p->session) {
        ACameraCaptureSession_stopRepeating(p->session);
        ACameraCaptureSession_close(p->session);
    }
    if (p->request) ACaptureRequest_free(p->request);
    if (p->target) ACameraOutputTarget_free(p->target);
    if (p->container) ACaptureSessionOutputContainer_free(p->container);
    if (p->session_output) ACaptureSessionOutput_free(p->session_output);
    if (p->device) ACameraDevice_close(p->device);
    if (p->reader) AImageReader_delete(p->reader);

    free(p);
    ch->native_handle = NULL;
    ch->active = 0;
}

static bool start_channel_pipeline(ACameraManager* mgr, UgvCameraChannel* ch) {
    if (!mgr || !ch || ch->camera_id[0] == '\0') return false;
    stop_channel_pipeline(ch);

    AndroidCamPipeline* p = (AndroidCamPipeline*)calloc(1, sizeof(AndroidCamPipeline));
    if (!p) return false;
    p->channel = ch;

    if (AImageReader_new(CAM_CAPTURE_WIDTH, CAM_CAPTURE_HEIGHT, AIMAGE_FORMAT_JPEG, 3, &p->reader) != AMEDIA_OK) {
        free(p);
        return false;
    }

    AImageReader_ImageListener listener = {
        .context = ch,
        .onImageAvailable = on_image_available,
    };
    AImageReader_setImageListener(p->reader, &listener);

    if (AImageReader_getWindow(p->reader, &p->window) != AMEDIA_OK || !p->window) {
        AImageReader_delete(p->reader);
        free(p);
        return false;
    }

    ACameraDevice_StateCallbacks dev_cbs = {
        .context = ch,
        .onDisconnected = on_device_disconnected,
        .onError = on_device_error,
    };

    camera_status_t st = ACameraManager_openCamera(mgr, ch->camera_id, &dev_cbs, &p->device);
    if (st != ACAMERA_OK || !p->device) {
        CAM_LOGE("openCamera(%s) failed: %d (ISP may restrict dual streams)", ch->camera_id, (int)st);
        AImageReader_delete(p->reader);
        free(p);
        return false;
    }

    ACaptureSessionOutputContainer_create(&p->container);
    ACaptureSessionOutput_create(p->window, &p->session_output);
    ACaptureSessionOutputContainer_add(p->container, p->session_output);

    ACameraOutputTarget_create(p->window, &p->target);
    ACameraDevice_createCaptureRequest(p->device, TEMPLATE_PREVIEW, &p->request);
    ACaptureRequest_addTarget(p->request, p->target);

    ACameraCaptureSession_stateCallbacks sess_cbs = {
        .context = ch,
        .onClosed = on_session_closed,
        .onReady = on_session_ready,
        .onActive = on_session_active,
    };

    st = ACameraDevice_createCaptureSession(p->device, p->container, &sess_cbs, &p->session);
    if (st != ACAMERA_OK || !p->session) {
        ch->native_handle = p;
        stop_channel_pipeline(ch);
        return false;
    }

    st = ACameraCaptureSession_setRepeatingRequest(p->session, NULL, 1, &p->request, NULL);
    if (st != ACAMERA_OK) {
        ch->native_handle = p;
        stop_channel_pipeline(ch);
        return false;
    }

    ch->native_handle = p;
    ch->active = 1;
    CAM_LOGI("Started NDK Camera2 on id=%s (%dx%d JPEG)", ch->camera_id, CAM_CAPTURE_WIDTH, CAM_CAPTURE_HEIGHT);
    return true;
}

static void discover_front_and_back_cameras(DualCameraManager* self) {
    ACameraManager* mgr = (ACameraManager*)self->camera_manager;
    if (!mgr) return;

    ACameraIdList* id_list = NULL;
    if (ACameraManager_getCameraIdList(mgr, &id_list) != ACAMERA_OK || !id_list) return;

    for (int i = 0; i < id_list->numCameras; ++i) {
        const char* cid = id_list->cameraIds[i];
        ACameraMetadata* meta = NULL;
        if (ACameraManager_getCameraCharacteristics(mgr, cid, &meta) == ACAMERA_OK && meta) {
            ACameraMetadata_const_entry entry;
            if (ACameraMetadata_getConstEntry(meta, ACAMERA_LENS_FACING, &entry) == ACAMERA_OK) {
                uint8_t facing = entry.data.u8[0];
                if (facing == ACAMERA_LENS_FACING_BACK && self->back.camera_id[0] == '\0') {
                    strncpy(self->back.camera_id, cid, sizeof(self->back.camera_id) - 1);
                } else if (facing == ACAMERA_LENS_FACING_FRONT && self->front.camera_id[0] == '\0') {
                    strncpy(self->front.camera_id, cid, sizeof(self->front.camera_id) - 1);
                }
            }
            ACameraMetadata_free(meta);
        }
    }
    ACameraManager_deleteCameraIdList(id_list);
}
#endif

void dual_camera_init(DualCameraManager* self) {
    if (!self) return;
    memset(self, 0, sizeof(*self));
    pthread_mutex_init(&self->front.lock, NULL);
    pthread_mutex_init(&self->back.lock, NULL);
    self->initialized = true;
}

bool dual_camera_request_permission(DualCameraManager* self) {
    (void)self;
    return ugv_hal_request_camera_permission();
}

bool dual_camera_start(DualCameraManager* self) {
    if (!self || !self->initialized) return false;
    if (!ugv_hal_has_camera_permission()) {
        ugv_hal_request_camera_permission();
        return false;
    }

#ifdef __ANDROID__
    if (!self->camera_manager) {
        self->camera_manager = ACameraManager_create();
    }
    if (!self->camera_manager) return false;

    discover_front_and_back_cameras(self);
    ACameraManager* mgr = (ACameraManager*)self->camera_manager;

    bool ok_back = start_channel_pipeline(mgr, &self->back);
    bool ok_front = start_channel_pipeline(mgr, &self->front);
    return (ok_back || ok_front);
#else
    return false;
#endif
}

void dual_camera_stop(DualCameraManager* self) {
    if (!self) return;
#ifdef __ANDROID__
    stop_channel_pipeline(&self->front);
    stop_channel_pipeline(&self->back);
    if (self->camera_manager) {
        ACameraManager_delete((ACameraManager*)self->camera_manager);
        self->camera_manager = NULL;
    }
#endif
}

int32_t dual_camera_get_frame(DualCameraManager* self, int is_front,
                              uint8_t* out_buf, int32_t max_len, int64_t* out_seq) {
    if (!self || !out_buf || max_len <= 0) return 0;
    UgvCameraChannel* ch = is_front ? &self->front : &self->back;

    pthread_mutex_lock(&ch->lock);
    int32_t len = ch->jpeg_len;
    if (len > 0 && len <= max_len) {
        memcpy(out_buf, ch->jpeg_buf, (size_t)len);
        if (out_seq) *out_seq = ch->frame_seq;
    } else {
        len = 0;
    }
    pthread_mutex_unlock(&ch->lock);
    return len;
}

bool dual_camera_is_front_active(DualCameraManager* self) {
    return (self && self->front.active != 0);
}

bool dual_camera_is_back_active(DualCameraManager* self) {
    return (self && self->back.active != 0);
}
