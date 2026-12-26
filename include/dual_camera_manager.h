#ifndef UGV_DUAL_CAMERA_MANAGER_H
#define UGV_DUAL_CAMERA_MANAGER_H

#include "ugv_types.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    pthread_mutex_t lock;
    uint8_t jpeg_buf[UGV_MAX_JPEG_BYTES];
    int32_t jpeg_len;
    int64_t frame_seq;
    int32_t active;
    char camera_id[32];
    void* native_handle;
} UgvCameraChannel;

/* Class 4: DualCameraManager — Front & Rear NDK Camera2 capture into zero-GC JPEG buffers */
typedef struct {
    UgvCameraChannel front;
    UgvCameraChannel back;
    void* camera_manager;
    bool initialized;
} DualCameraManager;

void dual_camera_init(DualCameraManager* self);
bool dual_camera_request_permission(DualCameraManager* self);
bool dual_camera_start(DualCameraManager* self);
void dual_camera_stop(DualCameraManager* self);

int32_t dual_camera_get_frame(DualCameraManager* self, int is_front,
                              uint8_t* out_buf, int32_t max_len, int64_t* out_seq);

bool dual_camera_is_front_active(DualCameraManager* self);
bool dual_camera_is_back_active(DualCameraManager* self);

#ifdef __cplusplus
}
#endif

#endif /* UGV_DUAL_CAMERA_MANAGER_H */
