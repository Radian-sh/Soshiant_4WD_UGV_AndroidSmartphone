#ifndef UGV_POWER_WAKE_MANAGER_H
#define UGV_POWER_WAKE_MANAGER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Class 2: PowerWakeManager — keeps screen on & allows running while asleep */
typedef struct {
    bool screen_on_enabled;
    bool sleep_execution_enabled;
} PowerWakeManager;

void power_wake_init(PowerWakeManager* self);
bool power_wake_enable_screen_on(PowerWakeManager* self);
bool power_wake_enable_sleep_execution(PowerWakeManager* self);
bool power_wake_is_screen_on(const PowerWakeManager* self);
bool power_wake_is_sleep_active(const PowerWakeManager* self);

#ifdef __cplusplus
}
#endif

#endif /* UGV_POWER_WAKE_MANAGER_H */
