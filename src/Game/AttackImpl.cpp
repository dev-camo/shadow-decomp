/* Vehicle::AttackImpl (class name from the type name of the boost::bind objects its members make)
 * and UnkVehicleAttack_801B4EBC, the class that keeps one in a scoped pointer and forwards to it
 * (its name is not in the binary). The vehicles use it to give their collision probe an attack
 * object and to route that object's callbacks. The original file name is unknown; this unit is
 * named after the one class whose name is known. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Member names are placeholders or
 * inferred from behaviour. */
#include "Game/VehicleAttack.h"

#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/UnkWorld_80021B08.h"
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

/* Matching workaround: defined inline here rather than in include/Game/CharaColliAttack.h, so that
 * the other translation units including that header keep their anonymous @NNN numbering (in the
 * header, the bodies' boost::function instantiations renumber their literals). Only this file
 * calls these three members; revisit if another unit calls them directly. */
inline bool UnkAttackCallback_8005A98C::IsEmpty() const {
    return field_0x0.empty();
}

inline void UnkAttackCallback_8005A98C::Invoke(AttackCallbackParam &param) {
    if (!field_0x0.empty()) {
        field_0x0(param);
    }
}

inline void UnkAttackCallback_8005A98C::Clear() {
    field_0x0.clear();
}

namespace Vehicle {

/* The object that UnkVehicleAttack_801B4EBC keeps: the character info that fn_801B4DD0 stores
 * (every caller passes the vehicle that owns the UnkVehicleAttack_801B4EBC), the collision probe,
 * the probe's attack object and three callbacks (names inferred). The first two callbacks receive
 * the attack object's two callbacks (fn_801B5688); the third receives the attack object's other
 * callback unless fn_801B4F04 filters the hit out (fn_801B5108). The callbacks installed in the
 * attack object hold this object's raw pointer: the attack object must not call them after this
 * object is destroyed (the destructor releases the probe and clears the stored callbacks, but does
 * not remove the installed ones). The constructor leaves field_0x0 unset until fn_801B4DD0. */
class AttackImpl {
  public:
    AttackImpl();
    ~AttackImpl();

    /* Stores probe and asks the world for its attack object (0x801B5858). */
    void fn_801B5858(const boost::shared_ptr<CharaColliBase> &probe);
    /* Releases the probe when there is one (0x801B5828). */
    void fn_801B5828();
    /* When the attack object still exists, sets it up with fn_80054DD0 (3, 0.0f, 1 and
     * callbacks that forward to the first two callbacks), then stores the two callbacks
     * (0x801B5688). */
    void fn_801B5688(const AttackCallback &callback0, const AttackCallback &callback1);
    /* Clears the first two callbacks (0x801B545C). */
    void fn_801B545C();
    /* When the attack object still exists, installs fn_801B4F04 as its callback with
     * fn_80096B64 (0), then stores callback as the third callback (0x801B5108). */
    void fn_801B5108(const AttackCallback &callback);
    /* Clears the third callback (0x801B50C4). */
    void fn_801B50C4();
    /* Pass param to the first (0x801B507C) and second (0x801B5034) callback when it is set. */
    void fn_801B507C(AttackCallbackParam &param);
    void fn_801B5034(AttackCallbackParam &param);
    /* When param's attack object and its owner (the attacker) still lock and field_0x0 is not
     * null: if the attacker's word at 0x54 equals field_0x0's or the attacker's word at 0x5C is 2,
     * stores 8 in param's word at 0x54 and returns without calling the third callback. In every
     * other case, calls the third callback with param when one is set (0x801B4F04). field_0x0
     * must be null or point to a live character info; it is tested for null only. */
    void fn_801B4F04(AttackCallbackParam &param);

    /* 0x00 */ CharInfo *field_0x0;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> m_probe;  /* name inferred */
    /* 0x0C */ boost::weak_ptr<CharaColliAttack> m_attack; /* name inferred */
    /* 0x14 */ UnkAttackCallback_8005A98C field_0x14;
    /* 0x20 */ UnkAttackCallback_8005A98C field_0x20;
    /* 0x2C */ UnkAttackCallback_8005A98C field_0x2C;
};
CHECK_SIZEOF(Vehicle::AttackImpl, 0x38);

AttackImpl::AttackImpl() {}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<Vehicle::AttackImpl> out of
 * line in scoped_ptr::~scoped_ptr under -inline noauto (as for ~VehicleBaseImpl in
 * TVehicleBase.cpp). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
AttackImpl::~AttackImpl() {
    fn_801B545C();
    fn_801B50C4();
    fn_801B5828();
}
#pragma auto_inline reset

void AttackImpl::fn_801B5858(const boost::shared_ptr<CharaColliBase> &probe) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    m_probe = probe;
    m_attack = fn_800C4374(world, m_probe);
}

void AttackImpl::fn_801B5828() {
    if (m_probe) {
        m_probe.reset();
    }
}

void AttackImpl::fn_801B5688(const AttackCallback &callback0, const AttackCallback &callback1) {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();

    if (attack) {
        attack->fn_80054DD0(3, 0.0f, 1,
                            AttackCallback(boost::bind(&AttackImpl::fn_801B507C, this, _1)),
                            AttackCallback(boost::bind(&AttackImpl::fn_801B5034, this, _1)));
    }
    field_0x14.field_0x0 = callback0;
    field_0x20.field_0x0 = callback1;
}

void AttackImpl::fn_801B545C() {
    field_0x14.Clear();
    field_0x20.Clear();
}

void AttackImpl::fn_801B5108(const AttackCallback &callback) {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();

    if (attack) {
        attack->fn_80096B64(0, AttackCallback(boost::bind(&AttackImpl::fn_801B4F04, this, _1)));
    }
    field_0x2C.field_0x0 = callback;
}

void AttackImpl::fn_801B50C4() {
    field_0x2C.Clear();
}

void AttackImpl::fn_801B507C(AttackCallbackParam &param) {
    if (!field_0x14.IsEmpty()) {
        field_0x14.Invoke(param);
    }
}

void AttackImpl::fn_801B5034(AttackCallbackParam &param) {
    if (!field_0x20.IsEmpty()) {
        field_0x20.Invoke(param);
    }
}

void AttackImpl::fn_801B4F04(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();

    if (attack && field_0x0 != 0) {
        boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();

        if (attacker) {
            /* The attacker's word is read before the pointer at 0x0 is loaded. */
            s32 attackerWord = attacker->field_0x54;

            if (attackerWord == field_0x0->field_0x54) {
                param.field_0x54 = 8;
                return;
            }
            if (attacker->field_0x5C == 2) {
                param.field_0x54 = 8;
                return;
            }
        }
    }
    if (!field_0x2C.IsEmpty()) {
        field_0x2C.Invoke(param);
    }
}

} // namespace Vehicle

UnkVehicleAttack_801B4EBC::UnkVehicleAttack_801B4EBC() : m_impl(new Vehicle::AttackImpl) {}

UnkVehicleAttack_801B4EBC::~UnkVehicleAttack_801B4EBC() {}

void UnkVehicleAttack_801B4EBC::fn_801B4DD0(CharInfo *character) {
    GetImpl()->field_0x0 = character;
}

void UnkVehicleAttack_801B4EBC::fn_801B4DAC(const boost::shared_ptr<CharaColliBase> &probe) {
    m_impl->fn_801B5858(probe);
}

boost::shared_ptr<CharaColliBase> UnkVehicleAttack_801B4EBC::fn_801B4D84() {
    return m_impl->m_probe;
}

void UnkVehicleAttack_801B4EBC::fn_801B4D60() {
    m_impl->fn_801B5828();
}

void UnkVehicleAttack_801B4EBC::fn_801B4D3C(const AttackCallback &callback0,
                                            const AttackCallback &callback1) {
    m_impl->fn_801B5688(callback0, callback1);
}

void UnkVehicleAttack_801B4EBC::fn_801B4D18(const AttackCallback &callback) {
    m_impl->fn_801B5108(callback);
}

void UnkVehicleAttack_801B4EBC::fn_801B4CF4() {
    m_impl->fn_801B50C4();
}

void UnkVehicleAttack_801B4EBC::fn_801B4CA0() {
    if (GetImpl()->m_probe) {
        m_impl->m_probe->UnkSlot1(-1);
    }
}

void UnkVehicleAttack_801B4EBC::fn_801B4C4C() {
    if (GetImpl()->m_probe) {
        m_impl->m_probe->UnkSlot2(-1);
    }
}

/* An ordinary member, not an inline accessor: the original emits it first in the file, before its
 * three callers, as this compiler emits the last-defined function first; an inline accessor's
 * out-of-line copy would follow its first caller instead. */
Vehicle::AttackImpl *UnkVehicleAttack_801B4EBC::GetImpl() const {
    return m_impl.get();
}
