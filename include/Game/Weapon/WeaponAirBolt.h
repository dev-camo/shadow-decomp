#ifndef GAME_WEAPON_WEAPONAIRBOLT_H
#define GAME_WEAPON_WEAPONAIRBOLT_H

#include "Game/Effect/EffectElement.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
namespace AirBolt {

/* Weapon::AirBolt::AirBolt (class and namespace names from RTTI, with Weapon::WeaponLockonBase as
 * its direct base): the lock-on weapon of the vehicle AirBolt, for up to 6 targets. It has no model
 * of its own. The vehicle gives it 7 matrices and keeps them up to date: one for each of the 6
 * shots and the last one for the search and the effect. The names of its functions and members are
 * inferred. */
class AirBolt : public WeaponLockonBase {
  public:
    /* matrices must have 7 entries and exist as long as the weapon. */
    AirBolt(const boost::weak_ptr<CharInfo> &owner, Matrix34 *matrices);
    /* Ends the effect of the lock-on at once. */
    virtual ~AirBolt();
    /* The targets are searched from the last matrix, within the range of the bullet. While the
     * weapon locks on, COMMON_EFFECT_AIRBOLT_CURSOL follows m_effectMatrix, which is that matrix
     * turned by 180 degrees. Afterwards the effect is asked to stop, but it keeps the pointer to
     * m_effectMatrix, unlike after RequestStop, so the weapon must exist until it has ended. */
    virtual void Update(float dt);
    virtual void OnLockon();
    /* Shoots from the matrix shotIndex. Returns 0.25. */
    virtual float OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex);

    /* Plays the sound of a shot at the position of matrix. */
    void PlayShotSound(Matrix34 *matrix);

    /* The vehicle makes its weapon with this. */
    static boost::shared_ptr<WeaponLockonBase> Create(const boost::weak_ptr<CharInfo> &owner,
                                                      Matrix34 *matrices);

    /* 0x3C */ Matrix34 *m_muzzleMatrices; /* the 7 matrices */
    /* 0x40 */ Matrix34 m_effectMatrix;
    /* 0x70 */ boost::weak_ptr<Effect::System::EffectElement> m_lockonEffect;
};
CHECK_SIZEOF_GC(Weapon::AirBolt::AirBolt, 0x78);
CHECK_SIZEOF_PS2(Weapon::AirBolt::AirBolt, 0xB0);

} // namespace AirBolt
} // namespace Weapon

#endif
