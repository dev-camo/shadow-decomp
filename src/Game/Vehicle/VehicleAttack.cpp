/* Vehicle::Attack (VehicleAttack.h) and Vehicle::AttackImpl, which does its work (that class
 * name comes from the type name of the boost::bind objects that its members make). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). The names of the methods and members are inferred. */
#include "Game/System/Callback.h"
#include "Game/Vehicle/VehicleAttack.h"

#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/CharaColliManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

namespace Vehicle {

/* What Vehicle::Attack keeps: the vehicle, its collision object, the attack object of that
 * collision object and the vehicle's three callbacks. The attack object calls OnHitBefore,
 * OnHitAfter and OnDamage of this class, and those call the vehicle's callbacks.
 *
 * The callbacks installed in the attack object hold this object's raw pointer: the attack object
 * must not call them after this object is destroyed (the destructor releases the collision object
 * and clears the vehicle's callbacks, but does not remove the installed ones). The constructor
 * leaves m_vehicle unset until Attack::SetVehicle. */
class AttackImpl {
  public:
    AttackImpl();
    ~AttackImpl();

    /* Stores collision and has the manager create its attack object. */
    void SetCollision(const boost::shared_ptr<CharaColliBase> &collision);
    void ReleaseCollision();
    /* When the attack object still exists, gives it an attack with the vehicle's body (strength 3,
     * damage 0) and the callbacks OnHitBefore and OnHitAfter. Then stores the vehicle's two. */
    void SetHitCallbacks(const AttackCallback &hitBeforeCallback,
                         const AttackCallback &hitAfterCallback);
    void ClearHitCallbacks();
    /* When the attack object still exists, installs OnDamage in it, with the defense 0. Then stores
     * the vehicle's callback. */
    void SetDamageCallback(const AttackCallback &callback);
    void ClearDamageCallback();
    /* The attack object's callbacks before and after a hit: call the vehicle's when they are
     * set. */
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);
    /* The attack object's damage callback: calls the vehicle's when it is set. But when the attack
     * object that hits and its owner still exist, m_vehicle is not null, and that owner has the
     * vehicle's user number or is an NPC (CATEGORY_NPC), it answers ATTACK_RESULT_IGNORED instead.
     * The user numbers also agree when neither has a user (-1). m_vehicle must be null or point to
     * a live character info; it is tested for null only. */
    void OnDamage(AttackCallbackParam &param);

    /* 0x00 */ CharInfo *m_vehicle;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> m_collision;
    /* 0x0C */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x14 */ CallbackSlot<void, AttackCallbackParam &> m_hitBeforeCallback;
    /* 0x20 */ CallbackSlot<void, AttackCallbackParam &> m_hitAfterCallback;
    /* 0x2C */ CallbackSlot<void, AttackCallbackParam &> m_damageCallback;
};
CHECK_SIZEOF(Vehicle::AttackImpl, 0x38);

AttackImpl::AttackImpl() {}

AttackImpl::~AttackImpl() {
    ClearHitCallbacks();
    ClearDamageCallback();
    ReleaseCollision();
}

void AttackImpl::SetCollision(const boost::shared_ptr<CharaColliBase> &collision) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    m_collision = collision;
    m_attack = manager->CreateAttack(m_collision);
}

void AttackImpl::ReleaseCollision() {
    if (m_collision) {
        m_collision.reset();
    }
}

void AttackImpl::SetHitCallbacks(const AttackCallback &hitBeforeCallback,
                                 const AttackCallback &hitAfterCallback) {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();

    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_3, 0.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&AttackImpl::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&AttackImpl::OnHitAfter, this, _1)));
    }
    m_hitBeforeCallback = hitBeforeCallback;
    m_hitAfterCallback = hitAfterCallback;
}

void AttackImpl::ClearHitCallbacks() {
    m_hitBeforeCallback.Clear();
    m_hitAfterCallback.Clear();
}

void AttackImpl::SetDamageCallback(const AttackCallback &callback) {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();

    if (attack) {
        attack->SetDamageCallback(ATTACK_LEVEL_0,
                                  AttackCallback(boost::bind(&AttackImpl::OnDamage, this, _1)));
    }
    m_damageCallback = callback;
}

void AttackImpl::ClearDamageCallback() {
    m_damageCallback.Clear();
}

void AttackImpl::OnHitBefore(AttackCallbackParam &param) {
    if (!m_hitBeforeCallback.IsEmpty()) {
        m_hitBeforeCallback(param);
    }
}

void AttackImpl::OnHitAfter(AttackCallbackParam &param) {
    if (!m_hitAfterCallback.IsEmpty()) {
        m_hitAfterCallback(param);
    }
}

void AttackImpl::OnDamage(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

    if (attack && m_vehicle) {
        boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();

        if (attacker) {
            /* The attacker's number is read before m_vehicle is loaded. */
            int attackerUserID = attacker->GetUserID();

            if (attackerUserID == m_vehicle->GetUserID()) {
                param.m_result = ATTACK_RESULT_IGNORED;
                return;
            }
            if (attacker->GetCategory() == CharInfo::CATEGORY_NPC) {
                param.m_result = ATTACK_RESULT_IGNORED;
                return;
            }
        }
    }
    if (!m_damageCallback.IsEmpty()) {
        m_damageCallback(param);
    }
}

Attack::Attack() : m_impl(new AttackImpl) {}

Attack::~Attack() {}

void Attack::SetVehicle(CharInfo *vehicle) {
    GetImpl()->m_vehicle = vehicle;
}

void Attack::SetCollision(const boost::shared_ptr<CharaColliBase> &collision) {
    m_impl->SetCollision(collision);
}

boost::shared_ptr<CharaColliBase> Attack::GetCollision() {
    return m_impl->m_collision;
}

void Attack::ReleaseCollision() {
    m_impl->ReleaseCollision();
}

void Attack::SetHitCallbacks(const AttackCallback &hitBeforeCallback,
                             const AttackCallback &hitAfterCallback) {
    m_impl->SetHitCallbacks(hitBeforeCallback, hitAfterCallback);
}

void Attack::SetDamageCallback(const AttackCallback &callback) {
    m_impl->SetDamageCallback(callback);
}

void Attack::ClearDamageCallback() {
    m_impl->ClearDamageCallback();
}

void Attack::EnableCollision() {
    if (GetImpl()->m_collision) {
        m_impl->m_collision->Enable(-1);
    }
}

void Attack::DisableCollision() {
    if (GetImpl()->m_collision) {
        m_impl->m_collision->Disable(-1);
    }
}

/* An ordinary member, not an inline accessor: the original emits it first in the file, before its
 * three callers, as this compiler emits the last-defined function first; an inline accessor's
 * out-of-line copy would follow its first caller instead. */
AttackImpl *Attack::GetImpl() const {
    return m_impl.get();
}

} // namespace Vehicle
