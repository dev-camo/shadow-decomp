#ifndef GAME_VEHICLE_AIRBOLT_H
#define GAME_VEHICLE_AIRBOLT_H

#include "Game/Vehicle/BirdBase.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/WeaponLockonBase.h"
#include "Game/Math/Geometry.h"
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
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Resets health/max-health to 20.0f, creates the model, runs BirdBase::SetupAttack, clears
     * m_flags and m_forwardAccel, and creates the collision from VH_COL_AIRWING1.CCL and
     * VH_COL_AIRWING2.CCL. */
    virtual void OnStart();
    /* A ControlVehicleCommand sets FLAG_FIRE in m_weaponFlags (CONTROL_ATTACK_PRESSED) or resets it
     * (CONTROL_ATTACK_RELEASED) and is marked as received. Then delegates to
     * BirdBase::OnCommand. */
    virtual void OnCommand(CharCommand *command);
    /* Delegates to BirdBase::Update(dt) and updates the lock-on weapon via UpdateWeapon(dt). */
    virtual void Update(float dt);
    /* Delegates to BirdBase::StartDriving(character), creates the AirBolt lock-on weapon via
     * CreateWeapon(), and invokes ReleaseRideColli() and ReleaseHitColli(). */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    /* Delegates to BirdBase::StopDriving() and releases m_weapon via ReleaseWeapon(). */
    virtual void StopDriving();
    /* Always returns true (USA (GUPE8P) 0x802CC7DC). */
    virtual bool HasWeapon();

    /* Replaces m_model with a new AirBoltModel, initializes it to STATE_IDLE via ChangeState, and
     * passes its index-0 matrix to m_vehicleEffect via Vehicle::Effect::SetMatrix when
     * m_vehicleEffect is non-null. Model allocation and its inner Impl allocation must succeed
     * (ChangeState dereferences m_model and m_impl without a null check). When m_vehicleEffect is
     * non-null, it must hold a live Impl at 0x28; SetMatrix stores the borrowed matrix pointer at
     * 0x10 of that Impl, so that consumer must stop using it before m_model is replaced or
     * destroyed. */
    void CreateModel();
    /* Advances the weapon state machine when m_weapon is non-null: WEAPON_IDLE ticks m_cooldown
     * down to 0.0f or enters WEAPON_LOCKING and calls m_weapon->EnableLockon() when FLAG_FIRE is
     * set; WEAPON_LOCKING waits for FLAG_FIRE to clear, calls DisableLockon(), records StartFire()
     * into m_cooldown and enters WEAPON_FIRING; WEAPON_FIRING transitions to WEAPON_DONE once
     * m_weapon->GetTargetCount() <= 0; WEAPON_DONE returns to WEAPON_IDLE. When
     * m_weapon->GetFiredCount() > 0 and GetDriver() has not expired, makes the pad of
     * owner->GetUserID() vibrate; the owner must remain live from that expiry check through the
     * unchecked lock(). Then refreshes m_weaponMatrices via UpdateWeaponMatrices() and calls
     * m_weapon->Update(dt). Requires m_model (and its underlying model/frames) and m_weapon's
     * lock-on helper to be non-null when m_weapon is non-null. */
    void UpdateWeapon(float dt);
    /* Rebuilds m_weaponMatrices[6] from the index-0 model translation, the vehicle's rotation
     * (ROTATE_ORDER_ZXY) and a 180-degree Y rotation, then copies m_weaponMatrices[6] into entries
     * 0..5 when m_weapon is non-null and m_weapon->GetTargetCount() <= 0, or copies model frames
     * 1..6 into entries 0..5 otherwise. Requires m_model (and its Impl, inner wrapper, underlying
     * 0x6C state, and frame 0, plus frames 1..6 on the else branch) to be non-null. */
    void UpdateWeaponMatrices();
    /* Creates a Weapon::AirBolt::AirBolt bound to GetShotOwner() and m_weaponMatrices, storing it
     * in m_weapon and resetting m_weaponState to WEAPON_IDLE and m_cooldown to 0.0f. Because the
     * weapon borrows m_weaponMatrices, resetting m_weapon (as ~AirBolt and StopDriving do via
     * ReleaseWeapon) only drops this vehicle's shared reference; no surviving shared owner of the
     * weapon may access m_weaponMatrices after this AirBolt's storage expires. */
    void CreateWeapon();
    /* Resets m_weapon when non-null. */
    void ReleaseWeapon();

    /* Prints "%s::Initialize\n", makes Kind::AirBolt available and requests the model resources
     * (AirBoltModel::LoadResources) and collision files, the same as those of the AirWing. */
    static void Initialize();
    /* Prints "%s::Finalize\n". */
    static void Finalize();
    /* Allocates and returns a new AirBolt. */
    static TVehicleBase *Create(Kind::Id kind);

    static const char *s_name;

    /* 0x120 */ BitSet32 m_weaponFlags;       /* WeaponFlag bits */
    /* 0x124 */ Matrix34 m_weaponMatrices[7]; /* 0..5 muzzles, 6 base aim */
    /* 0x274 */ boost::shared_ptr<Weapon::WeaponLockonBase> m_weapon;
    /* 0x27C */ s32 m_weaponState; /* WeaponState values */
    /* 0x280 */ float m_cooldown;

  private:
    void DeleteModel() {
        if (m_model) {
            delete m_model;
            m_model = 0;
        }
    }
};
CHECK_SIZEOF_GC(Vehicle::BirdBase::AirBolt, 0x284);
CHECK_SIZEOF_PS2(Vehicle::BirdBase::AirBolt, 0x350);

} // namespace BirdBase
} // namespace Vehicle

#endif
