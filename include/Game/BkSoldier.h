#ifndef GAME_BKSOLDIER_H
#define GAME_BKSOLDIER_H

#include "Game/SoldierCommonBase.h"
#include "layout_check.h"

/* Original RTTI name. Its RTTI base list (0x8052DB18, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x37C. Only the members that the BkSoldierAI file uses are
 * declared. */
class BkSoldierBase : public SoldierCommonBase {
  public:
    /* Out of line (0x8018E658, USA; this class's vtable lists it at 0x08). Before
     * SoldierCommonBase's destructor it calls fn_8018D2D0 unless a virtual call on an object
     * reached through the pointer at 0x100 returns true, passes the EnemyShield that the weak
     * pointer at 0x34C observes to fn_801A7478 when the pointer has not expired and resets it,
     * deletes the object at 0x354 through the vtable pointer at its offset 0x64 when there is one
     * and clears the pointer, passes 21 to fn_80415808 with the fn_802CD420 result of the
     * EnemyRender at 0x1BC when both are set, and destroys the weak pointer to a
     * Vehicle::TVehicleBase at 0x368 and the one at 0x34C. */
    virtual ~BkSoldierBase();
    /* Both pass the object whose pointer is at 0x354, when there is one, to fn_801AAB68
     * (fn_8018D34C) or fn_801AABD4 (fn_8018D3B0) when fn_801AAC68 returns true for it, otherwise to
     * fn_801AA8EC or fn_801AA9E8 when fn_801AAC40 does (behaviour from their bodies). */
    void fn_8018D34C();
    void fn_8018D3B0();

    // Unclassified storage; no accesses are identified here.
    /* 0x2E8 */ unsigned char field_0x2E8[0x60];
    // The BkSoldierAI NearAttack and Attack states store bit 0 of
    // lbl_8057D6A0.field_0x88.field_0x0 here.
    /* 0x348 */ int field_0x348;
    // Unclassified storage; fn_8018D34C and fn_8018D3B0 read a pointer at 0x354.
    /* 0x34C */ unsigned char field_0x34C[0xD];
    // The BkSoldierAI Attack and AttackVacuum states set it when their attack starts and clear it
    // when it ends; Attack also clears it in its Enter and Exit.
    /* 0x359 */ unsigned char field_0x359;
    // Unclassified storage; no accesses are identified here.
    /* 0x35A */ unsigned char field_0x35A[0x22];

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    BkSoldierBase(const BkSoldierBase &);
    BkSoldierBase &operator=(const BkSoldierBase &);
};
CHECK_SIZEOF(BkSoldierBase, 0x380);

#endif
