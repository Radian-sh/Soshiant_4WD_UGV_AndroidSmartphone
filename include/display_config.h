#ifndef UGV_DISPLAY_CONFIG_H
#define UGV_DISPLAY_CONFIG_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Class 1: DisplayConfig — enforces landscape screen mode in C */
typedef struct {
    bool is_landscape_locked;
} DisplayConfig;

void display_config_init(DisplayConfig* self);
bool display_config_enforce_landscape(DisplayConfig* self);
bool display_config_is_locked(const DisplayConfig* self);

#ifdef __cplusplus
}
#endif

#endif /* UGV_DISPLAY_CONFIG_H */
