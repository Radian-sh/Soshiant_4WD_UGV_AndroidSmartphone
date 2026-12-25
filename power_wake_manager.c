#include "power_wake_manager.h"
#include "android_hal.h"

void power_wake_init(PowerWakeManager* self) {
    if (!self) return;
    self->screen_on_enabled = false;
    self->sleep_execution_enabled = false;
}

bool power_wake_enable_screen_on(PowerWakeManager* self) {
    if (!self) return false;
    self->screen_on_enabled = ugv_hal_request_screen_on();
    return self->screen_on_enabled;
}

bool power_wake_enable_sleep_execution(PowerWakeManager* self) {
    if (!self) return false;
    self->sleep_execution_enabled = ugv_hal_request_background_sleep_permission();
    return self->sleep_execution_enabled;
}

bool power_wake_is_screen_on(const PowerWakeManager* self) {
    return self ? self->screen_on_enabled : false;
}

bool power_wake_is_sleep_active(const PowerWakeManager* self) {
    return self ? self->sleep_execution_enabled : false;
}
