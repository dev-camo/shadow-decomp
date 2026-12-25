#ifndef GAME_WALKERCANNONMODEL_H
#define GAME_WALKERCANNONMODEL_H

#include "Game/TVehicleBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct MaterialParam;

namespace Vehicle {

/* The 4-byte cannon model wrapper that Vehicle::Walker keeps at 0x9C when its vehicle kind is 6
 * (WalkerCannon) (constructor at USA (GUPE8P) 0x80347A18). It owns a 0x1C4-byte Impl through a
 * boost::scoped_ptr (operator-> kept out of line at 0x803477CC, the pointer's destructor at
 * 0x803479A8), and its members forward to that object. Defined in Game/WalkerCannonModel.cpp
 * (file name inferred from the class); the class, Flag and member names (except SetMaterialParam)
 * are inferred from their bodies and Walker.cpp. Return types are inferred: a member declared void
 * may pass on its callee's result, which no caller here reads. */
class WalkerCannonModel {
  public:
    class Impl;

    /* Bit indices of Impl::m_flags (names inferred). */
    enum Flag {
        FLAG_AIM = 0,     /* aim turret at nearest target */
        FLAG_FIRE = 1,    /* fire barrels on cooldown */
        FLAG_HIDDEN = 2,  /* clump currently hidden */
        FLAG_BLINKING = 3 /* alternates visibility every other frame */
    };

    /* 0x80347A18: allocates Impl for vehicle and frame, the matrix that Walker takes from its
     * model's frame 3. */
    WalkerCannonModel(TVehicleBase *vehicle, Matrix34 *frame);
    /* 0x8034795C. */
    ~WalkerCannonModel();

    /* 0x80347770: stores parameters at 0x194 of Impl and, when it is null, sets its floats at
     * 0x1A8 and 0x1AC to the float at USA (GUPE8P) 0x805FA310. Walker passes the parameters it
     * gives its model (TVehicleBase::SetMaterialParam). */
    void SetMaterialParam(const MaterialParam *parameters);
    /* 0x803477D4 and 0x803477F8: show and hide the cannon's clump. */
    void Show();
    void Hide();
    /* 0x8034781C: stops blinking (clears FLAG_BLINKING), then shows the clump. */
    void StopBlink();
    /* 0x8034785C, 0x80347888, 0x803478B4, 0x803478E0 and 0x8034790C: start blinking, stop and
     * start aiming at targets, stop and start firing (meanings from Impl::Update). */
    void StartBlink();
    void StopAim();
    void StartAim();
    void StopFire();
    void StartFire();
    /* 0x80347938: updates Impl (visibility, model, shots and material parameters). */
    void Update(float dt);

  private:
    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    WalkerCannonModel(const WalkerCannonModel &);
    WalkerCannonModel &operator=(const WalkerCannonModel &);
};
CHECK_SIZEOF(WalkerCannonModel, 0x4);

} // namespace Vehicle

#endif
