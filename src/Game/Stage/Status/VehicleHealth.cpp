/* The functions of VehicleHealth (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/VehicleHealth.h"

void VehicleHealth::SetHealth(float health) {
    m_health = health;
}

void VehicleHealth::SetMaxHealth(float maxHealth) {
    m_maxHealth = maxHealth;
}
