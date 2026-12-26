#include "display_config.h"
#include "android_hal.h"

void display_config_init(DisplayConfig* self) {
    if (!self) return;
    self->is_landscape_locked = false;
}

bool display_config_enforce_landscape(DisplayConfig* self) {
    if (!self) return false;
    self->is_landscape_locked = ugv_hal_set_landscape();
    return self->is_landscape_locked;
}

bool display_config_is_locked(const DisplayConfig* self) {
    return self ? self->is_landscape_locked : false;
}
