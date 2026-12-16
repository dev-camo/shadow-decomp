#ifndef GAME_EGGSHADOWANDROID_H
#define GAME_EGGSHADOWANDROID_H

#include "Game/Enemy.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "layout_check.h"

namespace EggShadowAndroid {

/* EggShadowAndroid::EggShadowAndroid (class name from RTTI, with EnemyWalkerCommon as its only
 * base): the enemy part of the boss. Its RTTI base list (USA (GUPE8P) 0x80553B88) places the
 * virtual EnemyReferer at 0x330. Only what its AI uses is declared here: the virtual overrides,
 * the remaining members and the methods' bodies belong to the enemy's own file (around
 * 0x8029499C-0x8029DBAC, USA), which is not decompiled yet. Method names are address
 * placeholders; the descriptions come from their bodies. */
class EggShadowAndroid : public EnemyWalkerCommon {
  public:
    /* Builds a flag set (UnkPlayerFlags_8007A4D4) from bits 0 and 1 of field_0x2AC, adds a
     * constant vector to the character info's field_0x24 and passes the flags with the position,
     * field_0x18, field_0x24 and another constant vector to fn_80093728, then calls fn_8040CE60
     * on field_0x24. */
    void fn_8029C648();
    /* Returns the byte at 0x2A8. */
    bool fn_8029C75C();
    /* fn_8029C764 and fn_8029C7D0 work on the effect whose weak pointer is at 0x2BC,
     * fn_8029C870 and fn_8029C8DC on the one at 0x2B4; each first tests whether the pointer has
     * expired. */
    void fn_8029C764();
    void fn_8029C7D0();
    void fn_8029C870();
    void fn_8029C8DC();
    /* Releases the object at 0x2A4 (fn_8029D83C) and clears the pointer, when it is set. */
    void fn_8029C97C();
    /* When the pointer at 0x2A4 is null, stores in it a new 0x30-byte object (constructor
     * fn_8029D9AC) built with this enemy. */
    void fn_8029C9BC();
    /* Resets the shared pointer at 0x328 when it is set. */
    void fn_8029CDD0();

    /* 0x270 */ u8 field_0x270[0x28C - 0x270];
    /* The AI's fn_8019D4D8 chooses EnemyBaseAI's Wait state when this is 0 and its GoHome state
     * otherwise. */
    /* 0x28C */ int field_0x28C;
    /* 0x290 */ u8 field_0x290[0x2AC - 0x290];
    /* Bit 1 is set from the RejectHoming state's Enter to its Exit; fn_8029C648 reads bits 0
     * and 1. */
    /* 0x2AC */ UnkBitFlags_80014E04 field_0x2AC;
    /* Bit 0 is set by the Falling, HomingJump, RejectHoming and Jump states' Enter and cleared
     * by their Exit. */
    /* 0x2B0 */ UnkBitFlags_80014E04 field_0x2B0;
    /* 0x2B4 */ u8 field_0x2B4[0x330 - 0x2B4];
};
CHECK_SIZEOF(EggShadowAndroid, 0x334);

} // namespace EggShadowAndroid

/* Original address-named accessors (C linkage like Enemy.h's). Both return the address of a
 * vector in the enemy's character info: field_0x18 (fn_8028F324; the DOL's only copy is at
 * 0x8028F324, USA) and field_0x24 (fn_8029C750, in the enemy's file). Their bodies call the
 * shared pointer's operator->, so they are not expanded at their callers. */
extern "C" {
Fn8040Vector3 *fn_8028F324(Enemy *enemy);
Fn8040Vector3 *fn_8029C750(Enemy *enemy);
}

#endif
