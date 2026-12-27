#ifndef GAME_VEHICLEATTACK_H
#define GAME_VEHICLEATTACK_H

#include "Game/AttackCallback.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
}
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {
class AttackImpl;
}

/* The attack part of a vehicle (placeholder name: the binary does not name the class): a scoped
 * pointer to a Vehicle::AttackImpl (defined in AttackImpl.cpp), to which every member forwards.
 * The constructor (0x801B4EBC) allocates the implementation object without checking the
 * allocation, which must succeed: every member dereferences it unchecked. The constructor leaves
 * the stored character uninitialized: fn_801B4DD0 must set it (to a live character info or null)
 * before fn_801B4D18 installs the filter. The attack object is held only weakly; the callbacks
 * installed in it hold a raw pointer to the implementation object and are never removed, so the
 * attack object must not call them after this object is destroyed. */
class UnkVehicleAttack_801B4EBC {
  public:
    UnkVehicleAttack_801B4EBC();
    ~UnkVehicleAttack_801B4EBC();

    /* Calls slot 2 (0x801B4C4C) or slot 1 (0x801B4CA0) of the probe with -1 when there is a
     * probe. */
    void fn_801B4C4C();
    void fn_801B4CA0();
    /* Clears the third callback (0x801B4CF4). */
    void fn_801B4CF4();
    /* Stores callback as the third callback, whether or not the attack object still exists;
     * installs the hit filter in the attack object (SetDamageCallback with 0) only when its weak
     * reference still locks (0x801B4D18). */
    void fn_801B4D18(const AttackCallback &callback);
    /* Stores callback0 and callback1 as the first two callbacks, whether or not the attack object
     * still exists; only when its weak reference still locks, sets it up with SetAttack: body blows
     * with the strength 3 and the damage 0, and two callbacks that forward to the stored ones
     * (0x801B4D3C). */
    void fn_801B4D3C(const AttackCallback &callback0, const AttackCallback &callback1);
    /* Releases the probe when there is one (0x801B4D60). It does not reset the weak reference to
     * the attack object or remove the callbacks installed in it. */
    void fn_801B4D60();
    /* Returns the probe (0x801B4D84). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> fn_801B4D84();
    /* Stores probe and keeps a weak reference to the attack object that
     * CharaColliManager::CreateAttack returns for it (0x801B4DAC). */
    void
    fn_801B4DAC(const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe);
    /* Stores character for the hit filter (0x801B4DD0). When param's attack object and its owner
     * still lock and character is not null, the attack is ignored (ATTACK_RESULT_IGNORED) and the
     * damage callback not called if the owner's m_userID equals character's or the owner is an NPC
     * (CATEGORY_NPC); otherwise the filter calls the damage callback when one is set. Every caller
     * passes its vehicle; character must stay live, or be null, while the filter can run. */
    void fn_801B4DD0(CharInfo *character);
    /* Returns the implementation object (0x801B4C44; name inferred). */
    Vehicle::AttackImpl *GetImpl() const;

    /* 0x0 */ boost::scoped_ptr<Vehicle::AttackImpl> m_impl;
};
CHECK_SIZEOF(UnkVehicleAttack_801B4EBC, 0x4);

#endif
