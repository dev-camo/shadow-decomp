#ifndef GAME_VEHICLEEFFECT_H
#define GAME_VEHICLEEFFECT_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::Effect (class name from RTTI, with Task as its only base): a task that
 * Vehicle::VehicleTask's constructor creates for its vehicle. Its constructor (0x8034F390) names
 * the task "VehicleEffect", keeps a 0x1C-byte object made from the vehicle at 0x28 and stores
 * itself at 0x74 of the vehicle. The creator allocates 0x30 bytes; the members after Task's are
 * not mapped. Inside namespace Vehicle this class hides the global Effect namespace, so the
 * vehicles that use Effect::System must not include this header. */
class Effect : public Task {
  public:
    Effect(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~Effect();
    virtual void Update(float dt);

    /* Looks up the vehicle's type (TVehicleBase::fn_801B6938) in the 0x10-byte records at USA
     * (GUPE8P) 0x80511B20 and, when the record's word at 0xC is not negative, creates that effect
     * at matrix with fn_801D2B74 (0x8034F1D0; behaviour inferred from the body). Vehicle::
     * TVehicleCarMove calls it when the car is destroyed. */
    void fn_8034F1D0(const Fn8040Matrix34 *matrix);

    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(Vehicle::Effect, 0x30);

} // namespace Vehicle

#endif
