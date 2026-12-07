#ifndef GAME_AIRBOLTMODEL_H
#define GAME_AIRBOLTMODEL_H

#include "Game/BirdBase.h"
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::AirBoltModel (class name from RTTI, with Vehicle::BirdBase::BirdModelBase as its only
 * base): 0x8-byte model wrapper for AirBolt (constructor 0x802C9738, destructor 0x802C96E0). */
class AirBoltModel : public BirdBase::BirdModelBase {
  public:
    explicit AirBoltModel(BirdBase::BirdBase *owner);
    virtual ~AirBoltModel();
};
CHECK_SIZEOF(Vehicle::AirBoltModel, 0x8);

} // namespace Vehicle

extern "C" {
/* Registers AirBolt model resources 0x5B, 0x4 and 0x5D (0x802C96A0). */
void fn_802C96A0(void);
}

#endif
