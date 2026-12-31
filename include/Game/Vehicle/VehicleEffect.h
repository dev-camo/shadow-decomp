#ifndef GAME_VEHICLE_VEHICLEEFFECT_H
#define GAME_VEHICLE_VEHICLEEFFECT_H

#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::Effect (class name from RTTI, with Task as its only base): a task that
 * Vehicle::VehicleTask's constructor creates for its vehicle. Its constructor (0x8034F390) names
 * the task "VehicleEffect", keeps its 0x1C-byte Impl (defined in VehicleEffect.cpp) at 0x28
 * and stores itself at 0x74 of the vehicle; the destructor clears that pointer again. The creator
 * allocates 0x30 bytes; the word at 0x2C is not used here. Inside namespace Vehicle this class
 * hides the global Effect namespace, so the vehicles that use Effect::System must not include this
 * header. Method and Impl names (except Update) are inferred from their bodies. */
class Effect : public Task {
  public:
    class Impl;

    Effect(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~Effect();
    /* Updates the damage effect (see VehicleEffect.cpp). */
    virtual void Update(float dt);

    /* Looks up the vehicle's kind (TVehicleBase::GetKind) in s_effectIds and, when its destroyed id
     * is not negative, creates that effect at matrix with LaunchEffectAtMatrix (0x8034F1D0;
     * behaviour inferred from the body). Vehicle::TVehicleCarMove, AirSaucer, BirdBase and Walker
     * call it when the vehicle is destroyed. */
    void PlayDestroyedEffect(const Matrix34 *matrix);
    /* Stores the borrowed model matrix pointer in m_impl and sets Impl::FLAG_HAS_MATRIX in
     * m_impl->m_flags so damage effects track it (USA (GUPE8P) 0x8034F250; member of Effect
     * verified as thiscall in the North American Xbox release at 0x249640). The consumer must stop
     * using matrix before the model owning it is replaced or destroyed. */
    void SetMatrix(const Matrix34 *matrix);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(Vehicle::Effect, 0x30);

} // namespace Vehicle

#endif
