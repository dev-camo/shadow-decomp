#ifndef GAME_WEAPONAIRBOLT_H
#define GAME_WEAPONAIRBOLT_H

#include "Game/EffectElement.h"
#include "Game/WeaponLockonBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
namespace AirBolt {

/* Weapon::AirBolt::AirBolt (class and namespace names from RTTI, with Weapon::WeaponLockonBase as
 * its direct base): 0x78-byte lock-on weapon of type 0x44 (lock-on type 6) used by the AirBolt
 * vehicle. Borrows a 7-entry array of Fn8040Matrix34 muzzle/lock-on matrices at 0x3C (entry 6 is
 * used for lock-on tracking and effect placement; entries 0..frameIndex are used when firing). */
class AirBolt : public WeaponLockonBase {
  public:
    /* Constructs the weapon with lock-on type 6, weapon type 0x44, and borrowed muzzle matrix
     * array matrices (must remain valid for the lifetime of this weapon and have at least 7
     * entries). Calls fn_8005F830 with the unit's lock-on color. */
    AirBolt(const boost::weak_ptr<CharInfo> &owner, Fn8040Matrix34 *matrices);
    /* Clears flag bit 0 on m_lockonEffect if still alive (without clearing the effect's borrowed
     * m_matrixSource pointer; this object's m_effectMatrix storage must remain valid while any
     * spawned effect can still read it). */
    virtual ~AirBolt();
    /* Updates the base lock-on weapon, tracks lock-on from m_muzzleMatrices[6] using
     * lbl_8051DD8C.field_0x10 as range, and spawns/stops effect 0x21B at m_effectMatrix. When
     * lock-on ends, sets flag 0x10 directly and resets m_lockonEffect without clearing the
     * effect's borrowed m_matrixSource pointer (unlike RequestStop); m_effectMatrix storage must
     * therefore remain valid while any such effect can still read it, including after Update drops
     * its weak_ptr. Requires m_muzzleMatrices to be non-null with at least 7 entries. */
    virtual void Update(float dt);
    /* Plays lock-on sound 0x2020 (requires a live sound manager from
     * UnkSoundManagerSingleton_80053164::Instance()). */
    virtual void fn_80276BB4();
    /* Fires a shot from m_muzzleMatrices[frameIndex] via lbl_8051DD8C.create, plays shot sound
     * 0x201E at that matrix's translation via fn_802CCDDC, calls fn_8005F878(1), and returns 0.25f.
     * Requires m_muzzleMatrices to be non-null with frameIndex in bounds, lbl_8051DD8C.create to be
     * non-null, and a live sound manager from UnkSoundManagerSingleton_80053164::Instance(). */
    virtual float fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex);

    /* Plays shot sound 0x201E at matrix's translation (requires non-null matrix and a live sound
     * manager from UnkSoundManagerSingleton_80053164::Instance()). */
    void fn_802CCDDC(Fn8040Matrix34 *matrix);

    /* Allocates a new AirBolt and returns it wrapped in a shared_ptr<WeaponLockonBase> (name
     * inferred). */
    static boost::shared_ptr<WeaponLockonBase> Create(const boost::weak_ptr<CharInfo> &owner,
                                                      Fn8040Matrix34 *matrices);

    /* 0x3C */ Fn8040Matrix34 *m_muzzleMatrices; /* borrowed, name inferred */
    /* 0x40 */ Fn8040Matrix34 m_effectMatrix;    /* name inferred */
    /* 0x70 */ boost::weak_ptr<Effect::System::EffectElement> m_lockonEffect; /* name inferred */
};
CHECK_SIZEOF(Weapon::AirBolt::AirBolt, 0x78);

} // namespace AirBolt
} // namespace Weapon

#endif
