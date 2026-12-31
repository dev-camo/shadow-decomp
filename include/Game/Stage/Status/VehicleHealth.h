#ifndef GAME_STAGE_STATUS_VEHICLEHEALTH_H
#define GAME_STAGE_STATUS_VEHICLEHEALTH_H

#include "layout_check.h"

/* The health of the vehicle that a player drives (names inferred, see StageStatus.h).
 * TGiCommandWindow shows it in the CarMeter scene and divides by the maximum without testing it. */
class VehicleHealth {
  public:
    void SetMaxHealth(float maxHealth);
    void SetHealth(float health);

    /* 0x0 */ float m_health;
    /* 0x4 */ float m_maxHealth;
};
CHECK_SIZEOF(VehicleHealth, 0x8);

#endif
