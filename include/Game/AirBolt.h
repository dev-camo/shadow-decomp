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
 * 6-muzzle lock-on AirBolt weapon. Method and field names marked "(name inferred)" are inferred
 * from their bodies and callers. */
class AirBolt : public BirdBase {
  public:
    explicit AirBolt(int kind);
    virtual ~AirBolt();
    /* Reads the index-0 matrix of m_model (when m_model is non-null), writing its translation to
     * position and its order-2 Euler angles (from transformed +Y and -Z axes) to rotation when
     * non-null. When either output is non-null, m_model->fn_802C8FC4(0) must return a valid matrix
     * pointer. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Resets health/max-health to 20.0f, creates the model, runs BirdBase setup (fn_802CAD60),
     * clears field_0x9C and field_0xEC, and registers collision resources 0x53 and 0x54. */
    virtual void fn_801B634C();
    /* Handles ControlVehicleCommand (id 0x15) values 6 (sets bit 0 of m_weaponFlags and marks the
     * command as received) and 7 (resets bit 0 of m_weaponFlags and marks the command as received),
     * then delegates to BirdBase::OnCommand. */
    virtual void OnCommand(CharCommand *command);
    /* Delegates to BirdBase::Update(dt) and updates the lock-on weapon via fn_802CC588(dt). */
    virtual void Update(float dt);
    /* Delegates to BirdBase::fn_801B62C4(character), creates the AirBolt lock-on weapon
     * via fn_802CC400(), and invokes fn_801B63B0() and fn_801B644C(). */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* Delegates to BirdBase::fn_801B6254() and releases m_weapon via fn_802CC364(). */
    virtual void fn_801B6254();
    /* Always returns true (USA 0x802CC7DC). */
    virtual bool fn_801B624C();

    /* Replaces m_model with a new AirBoltModel, initializes it to STATE_IDLE via fn_802C9044, and
     * passes its index-0 matrix to field_0x74 via fn_8034F250 when field_0x74 is non-null (name
     * inferred). Model allocation and its inner Impl allocation must succeed (fn_802C9044
     * dereferences m_model and m_impl without a null check). When field_0x74 is non-null, it must
     * hold a live inner object at 0x28; fn_8034F250 stores the borrowed matrix pointer at 0x10 of
     * that inner object, so that consumer must stop using it before m_model is replaced or
     * destroyed. */
    void CreateModel();
    /* Advances the weapon state machine when m_weapon is non-null: state 0 ticks m_cooldown down
     * to 0.0f or enters state 1 and calls m_weapon->fn_8005FA68() when bit 0 of m_weaponFlags is
     * set; state 1 waits for bit 0 to clear, calls fn_8005FA38(), records fn_8005FA98() into
     * m_cooldown and enters state 2; state 2 transitions to 100 once m_weapon->fn_8005F9C8() <= 0;
     * state 100 returns to 0. When m_weapon->fn_8005F9A0() > 0 and fn_801B67C4() has not expired,
     * calls fn_8034DF48(2, owner->field_0x54); the owner must remain live from that expiry check
     * through the unchecked lock()->field_0x54 dereference. Then refreshes m_weaponMatrices via
     * fn_802CC464() and calls m_weapon->Update(dt). Requires m_model (and its underlying
     * model/frames) and m_weapon's lock-on helper to be non-null when m_weapon is non-null. */
    void fn_802CC588(float dt);
    /* Rebuilds m_weaponMatrices[6] from the index-0 model translation, the vehicle's rotation
     * (order 2) and a 180-degree Y rotation, then copies m_weaponMatrices[6] into entries 0..5
     * when m_weapon is non-null and m_weapon->fn_8005F9C8() <= 0, or copies model frames 1..6 into
     * entries 0..5 otherwise. Requires m_model (and its Impl, inner wrapper, underlying 0x6C state,
     * and frame 0, plus frames 1..6 on the else branch) to be non-null. */
    void fn_802CC464();
    /* Creates a Weapon::AirBolt::AirBolt bound to fn_801B66EC() and m_weaponMatrices, storing it
     * in m_weapon and resetting m_weaponState to 0 and m_cooldown to 0.0f. Because the weapon
     * borrows m_weaponMatrices, resetting m_weapon (as ~AirBolt and fn_801B6254 do via
     * fn_802CC364) only drops this vehicle's shared reference; no surviving shared owner of the
     * weapon may access m_weaponMatrices after this AirBolt's storage expires. */
    void fn_802CC400();
    /* Resets m_weapon when non-null. */
    void fn_802CC364();

    /* Prints "%s::Initialize\n", registers vehicle kind 9, AirBoltModel (fn_802C96A0), and
     * collision resources (0x53, 0x54) (name inferred). */
    static void Initialize();
    /* Prints "%s::Finalize\n" (name inferred). */
    static void Finalize();
    /* Allocates and returns a new AirBolt (name inferred). */
    static TVehicleBase *Create(int kind);

    static const char *s_name;

    /* 0x120 */ UnkBitFlags_80014E04 m_weaponFlags; /* name inferred; bit 0 = fire/lock-on input */
    /* 0x124 */ Matrix34 m_weaponMatrices[7];       /* name inferred; 0..5 muzzles, 6 base aim */
    /* 0x274 */ boost::shared_ptr<Weapon::WeaponLockonBase> m_weapon; /* name inferred */
    /* 0x27C */ s32 m_weaponState; /* name inferred; 0, 1, 2, 100 */
    /* 0x280 */ float m_cooldown;  /* name inferred */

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
