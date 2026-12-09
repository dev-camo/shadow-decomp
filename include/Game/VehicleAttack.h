#ifndef GAME_VEHICLEATTACK_H
#define GAME_VEHICLEATTACK_H

#include "Game/CharaColliAttack.h"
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
 * allocation, which must succeed: every member dereferences it unchecked. */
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
    /* Installs the hit filter on the attack object and stores callback for the hits that pass
     * it (0x801B4D18). */
    void fn_801B4D18(const AttackCallback &callback);
    /* Sets up the attack object with callbacks that forward to callback0 and callback1 and
     * stores them (0x801B4D3C). */
    void fn_801B4D3C(const AttackCallback &callback0, const AttackCallback &callback1);
    /* Releases the probe (0x801B4D60). */
    void fn_801B4D60();
    /* Returns the probe (0x801B4D84). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> fn_801B4D84();
    /* Stores probe and takes its attack object from the world (0x801B4DAC). */
    void
    fn_801B4DAC(const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe);
    /* Stores character for the hit filter, which drops hits by an attacker with the same word at
     * 0x54 (0x801B4DD0). Every caller passes its vehicle; character must stay live, or be null,
     * while the attack object can call the filter. */
    void fn_801B4DD0(CharInfo *character);
    /* Returns the implementation object (0x801B4C44; name inferred). */
    Vehicle::AttackImpl *GetImpl() const;

    /* 0x0 */ boost::scoped_ptr<Vehicle::AttackImpl> m_impl;
};
CHECK_SIZEOF(UnkVehicleAttack_801B4EBC, 0x4);

#endif
