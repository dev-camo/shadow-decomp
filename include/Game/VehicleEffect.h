#ifndef GAME_VEHICLEEFFECT_H
#define GAME_VEHICLEEFFECT_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

class UnkEffectState_8034F620;

/* Vehicle::Effect (class name from RTTI, with Task as its only base): a task that
 * Vehicle::VehicleTask's constructor creates for its vehicle. Its constructor (0x8034F390) names
 * the task "VehicleEffect", keeps its state (Vehicle::UnkEffectState_8034F620, defined in
 * Game/VehicleEffect.cpp) at 0x28 and stores itself at 0x74 of the vehicle; the destructor clears
 * that pointer again. The creator allocates 0x30 bytes; the word at 0x2C is not used here. Inside
 * namespace Vehicle this class hides the global Effect namespace, so the vehicles that use
 * Effect::System must not include this header. */
class Effect : public Task {
  public:
    Effect(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~Effect();
    /* Updates the damage effect (see Game/VehicleEffect.cpp). */
    virtual void Update(float dt);

    /* Looks up the vehicle's type (TVehicleBase::fn_801B6938) in the 0x10-byte records at USA
     * (GUPE8P) 0x80511B20 and, when the record's word at 0xC is not negative, creates that effect
     * at matrix with fn_801D2B74 (0x8034F1D0; behaviour inferred from the body). Vehicle::
     * TVehicleCarMove calls it when the car is destroyed. */
    void fn_8034F1D0(const Fn8040Matrix34 *matrix);

    /* 0x28 */ boost::scoped_ptr<UnkEffectState_8034F620> m_state;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(Vehicle::Effect, 0x30);

} // namespace Vehicle

#endif
