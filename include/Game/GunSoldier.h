#ifndef GAME_GUNSOLDIER_H
#define GAME_GUNSOLDIER_H

#include "Game/SoldierCommonBase.h"
#include "layout_check.h"

namespace GunSoldier {

/* Original RTTI name. Its RTTI base list (0x8052FFD0, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x360. Only the members that the GunSoldierAI file uses are
 * declared. */
class GunSoldierBase : public SoldierCommonBase {
  public:
    /* Out of line (0x80198638, USA; this class's vtable lists it at 0x08). Before
     * SoldierCommonBase's destructor it passes the EnemyShield that the weak pointer at 0x348
     * observes to fn_801A7478 when the pointer has not expired and resets it, deletes the object at
     * 0x350 through the vtable pointer at its offset 0x64 when there is one and clears the pointer,
     * and destroys the member at 0x35C and the weak pointer at 0x348. */
    virtual ~GunSoldierBase();
    /* Both pass a constant to fn_801A9578 with the object at 0x118: fn_80197280 the word at USA
     * 0x805F56D0, fn_801972A8 0x200201 (behaviour from their bodies). */
    void fn_80197280();
    void fn_801972A8();

    // Unclassified storage; no accesses are identified here.
    /* 0x2E8 */ unsigned char field_0x2E8[0x5C];
    // The GunSoldierAI NearAttack and Attack states store bit 0 of
    // lbl_8057D6A0.field_0x88.field_0x0 here.
    /* 0x344 */ int field_0x344;
    // Unclassified storage; no accesses are identified here.
    /* 0x348 */ unsigned char field_0x348[0xE];
    // Set by GunSoldierAI's slot 0x60; while it is set, its slots 0x38 and 0x3C enter the Thanks
    // state.
    /* 0x356 */ unsigned char field_0x356;
    // The GunSoldierAI Hinshi state's Enter passes the status value 9 when it is set and 10
    // otherwise.
    /* 0x357 */ unsigned char field_0x357;
    // The GunSoldierAI Attack state clears it in its Enter and Exit and when its attack ends.
    /* 0x358 */ unsigned char field_0x358;
    // Unclassified storage; no accesses are identified here.
    /* 0x359 */ unsigned char field_0x359[0x7];

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    GunSoldierBase(const GunSoldierBase &);
    GunSoldierBase &operator=(const GunSoldierBase &);
};
CHECK_SIZEOF(GunSoldierBase, 0x364);

} // namespace GunSoldier

#endif
