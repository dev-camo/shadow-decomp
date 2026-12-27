#ifndef GAME_AIRBOLT_H
#define GAME_AIRBOLT_H

#include "Game/BirdBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/WeaponLockonBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {
namespace BirdBase {

/* Vehicle::BirdBase::AirBolt (class name from RTTI, with CharInfo, Vehicle::TVehicleBase and
 * Vehicle::BirdBase::BirdBase as its bases): the 0x284-byte AirBolt flying vehicle with a
 * 6-muzzle lock-on AirBolt weapon. Method and field names (except inherited ones) are inferred
 * from their bodies and callers. */
class AirBolt : public BirdBase {
  public:
    /* Bit indices in m_weaponFlags (inferred from AirBolt.cpp). */
    enum WeaponFlag { FLAG_FIRE = 0 };

    /* States stored in m_weaponState (inferred from UpdateWeapon; the PS2 release SLUS-21261 keeps
     * m_weaponState in a word at 0x5AFC20, so the member stays s32). */
    enum WeaponState { WEAPON_IDLE = 0, WEAPON_LOCKING = 1, WEAPON_FIRING = 2, WEAPON_DONE = 100 };

    explicit AirBolt(Kind::Id kind);
    virtual ~AirBolt();
    /* Reads the index-0 matrix of m_model (when m_model is non-null), writing its translation to
     * position and its angles for ROTATE_ORDER_ZXY (from the transformed +Y and -Z axes) to
     * rotation when non-null. When either output is non-null, m_model->GetFrameMatrix(0) must
     * return a valid matrix pointer. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Resets health/max-health to 20.0f, creates the model, runs BirdBase::SetupAttack, clears
     * m_flags and m_forwardAccel, and registers collision resources 0x53 and 0x54. */
    virtual void fn_801B634C();
    /* Handles ControlVehicleCommand (id 0x15) values 6 (sets FLAG_FIRE in m_weaponFlags and marks
     * the command as received) and 7 (resets FLAG_FIRE in m_weaponFlags and marks the command as
     * received), then delegates to BirdBase::OnCommand. */
    virtual void OnCommand(CharCommand *command);
    /* Delegates to BirdBase::Update(dt) and updates the lock-on weapon via UpdateWeapon(dt). */
    virtual void Update(float dt);
    /* Delegates to BirdBase::fn_801B62C4(character), creates the AirBolt lock-on weapon via
     * CreateWeapon(), and invokes fn_801B63B0() and fn_801B644C(). */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* Delegates to BirdBase::fn_801B6254() and releases m_weapon via ReleaseWeapon(). */
    virtual void fn_801B6254();
    /* Always returns true (USA (GUPE8P) 0x802CC7DC). */
    virtual bool fn_801B624C();

    /* Replaces m_model with a new AirBoltModel, initializes it to STATE_IDLE via ChangeState, and
     * passes its index-0 matrix to field_0x74 via Vehicle::Effect::SetMatrix when field_0x74 is
     * non-null. Model allocation and its inner Impl allocation must succeed (ChangeState
     * dereferences m_model and m_impl without a null check). When field_0x74 is non-null, it must
     * hold a live Impl at 0x28; SetMatrix stores the borrowed matrix pointer at 0x10 of that Impl,
     * so that consumer must stop using it before m_model is replaced or destroyed. */
    void CreateModel();
    /* Advances the weapon state machine when m_weapon is non-null: WEAPON_IDLE ticks m_cooldown
     * down to 0.0f or enters WEAPON_LOCKING and calls m_weapon->EnableLockon() when FLAG_FIRE is
     * set; WEAPON_LOCKING waits for FLAG_FIRE to clear, calls DisableLockon(), records StartFire()
     * into m_cooldown and enters WEAPON_FIRING; WEAPON_FIRING transitions to WEAPON_DONE once
     * m_weapon->GetTargetCount() <= 0; WEAPON_DONE returns to WEAPON_IDLE. When
     * m_weapon->GetFiredCount() > 0 and fn_801B67C4() has not expired, calls fn_8034DF48(2,
     * owner->GetUserID()); the owner must remain live from that expiry check through the unchecked
     * lock(). Then refreshes m_weaponMatrices via UpdateWeaponMatrices() and calls
     * m_weapon->Update(dt). Requires m_model (and its underlying model/frames) and m_weapon's
     * lock-on helper to be non-null when m_weapon is non-null. */
    void UpdateWeapon(float dt);
    /* Rebuilds m_weaponMatrices[6] from the index-0 model translation, the vehicle's rotation
     * (ROTATE_ORDER_ZXY) and a 180-degree Y rotation, then copies m_weaponMatrices[6] into entries
     * 0..5 when m_weapon is non-null and m_weapon->GetTargetCount() <= 0, or copies model frames
     * 1..6 into entries 0..5 otherwise. Requires m_model (and its Impl, inner wrapper, underlying
     * 0x6C state, and frame 0, plus frames 1..6 on the else branch) to be non-null. */
    void UpdateWeaponMatrices();
    /* Creates a Weapon::AirBolt::AirBolt bound to fn_801B66EC() and m_weaponMatrices, storing it
     * in m_weapon and resetting m_weaponState to WEAPON_IDLE and m_cooldown to 0.0f. Because the
     * weapon borrows m_weaponMatrices, resetting m_weapon (as ~AirBolt and fn_801B6254 do via
     * ReleaseWeapon) only drops this vehicle's shared reference; no surviving shared owner of the
     * weapon may access m_weaponMatrices after this AirBolt's storage expires. */
    void CreateWeapon();
    /* Resets m_weapon when non-null. */
    void ReleaseWeapon();

    /* Prints "%s::Initialize\n", makes Kind::AirBolt available and requests the model resources
     * (AirBoltModel::LoadResources) and collision files 0x53 and 0x54. */
    static void Initialize();
    /* Prints "%s::Finalize\n". */
    static void Finalize();
    /* Allocates and returns a new AirBolt. */
    static TVehicleBase *Create(Kind::Id kind);

    static const char *s_name;

    /* 0x120 */ UnkBitFlags_80014E04 m_weaponFlags; /* WeaponFlag bits */
    /* 0x124 */ Matrix34 m_weaponMatrices[7];       /* 0..5 muzzles, 6 base aim */
    /* 0x274 */ boost::shared_ptr<Weapon::WeaponLockonBase> m_weapon;
    /* 0x27C */ s32 m_weaponState; /* WeaponState values */
    /* 0x280 */ float m_cooldown;

  private:
    void DeleteModel() {
        if (m_model != 0) {
            delete m_model;
            m_model = 0;
        }
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::AirBolt, 0x284);

} // namespace BirdBase
} // namespace Vehicle

#endif
