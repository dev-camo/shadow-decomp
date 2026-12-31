#ifndef GAME_VEHICLE_AIRBOLTMODEL_H
#define GAME_VEHICLE_AIRBOLTMODEL_H

#include "Game/Vehicle/BirdBase.h"
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::AirBoltModel (class name from RTTI, with Vehicle::BirdBase::BirdModelBase as its only
 * base): 0x8-byte model wrapper for AirBolt (USA (GUPE8P) constructor 0x802C9738, destructor
 * 0x802C96E0). */
class AirBoltModel : public BirdBase::BirdModelBase {
  public:
    explicit AirBoltModel(BirdBase::BirdBase *owner);
    virtual ~AirBoltModel();

    /* Requests WINGBKTHUNDERBOLT.DFF and the AirWing's bones and motions, AW.BON and AIRWING.MTP
     * (name inferred). */
    static void LoadResources();
};
CHECK_SIZEOF(Vehicle::AirBoltModel, 0x8);

} // namespace Vehicle

#endif
