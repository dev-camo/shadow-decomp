#ifndef GAME_UNKMANAGER_8006D6A8_H
#define GAME_UNKMANAGER_8006D6A8_H

#include "Game/UnkTable_8016C764.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The manager that fn_8006D6A8 returns (placeholder name: the original class name is unknown;
 * fn_8006D6A8 is declared in UnkActor_800740E4.h). Only the words at 0x20 and 0x24, the bytes
 * at 0x28 and 0x29 and the mission table at 0x30 are mapped, and the size is not known. */
class UnkManager_8006D6A8 {
  public:
    /* 0x00 */ u8 field_0x0[0x20];
    /* 0x20 */ int field_0x20; /* the BDHologram gadget passes it to fn_801FAAC4 */
    /* 0x24 */ int field_0x24;
    /* 0x28 */ u8 field_0x28;
    /* Mission::Mission's fn_8016AF4C opens its failure display only while it is clear. */
    /* 0x29 */ u8 field_0x29;
    /* 0x2A */ u8 field_0x2A[0x30 - 0x2A];
    /* The mission table (TGameDefaultParam's MISSIONCOUNT keys replace entries in it). */
    /* 0x30 */ UnkTable_8016C764 field_0x30;

  private:
    /* Reconstruction safeguards: the view is only borrowed through fn_8006D6A8 and covers only a
     * prefix of the object, and the native constructor, destructor and copy contract are not
     * recovered, so construction, copying, assignment and destruction are declared private and
     * left undefined. */
    UnkManager_8006D6A8();
    UnkManager_8006D6A8(const UnkManager_8006D6A8 &);
    UnkManager_8006D6A8 &operator=(const UnkManager_8006D6A8 &);
    ~UnkManager_8006D6A8();
};
CHECK_OFFSETOF(UnkManager_8006D6A8, field_0x20, 0x20);
CHECK_OFFSETOF(UnkManager_8006D6A8, field_0x29, 0x29);
CHECK_OFFSETOF(UnkManager_8006D6A8, field_0x30, 0x30);

/* Passes each non-null word at 0x8, 0x10 and 0x18 to fn_8016B170, calls fn_80336FB4 for the
 * address 0x88 bytes into lbl_8057D6A0 when the byte at 0x28 is set, and copies the word at 0x20
 * to 0x24 (behaviour from its body). */
extern "C" {
void fn_8016DFF8(UnkManager_8006D6A8 *manager);
/* Unless one of the missions at 0x8, 0x10 and 0x18 is not null and has a word at 0xC other than
 * 2, passes 15 and false to fn_80175EEC with fn_80074470's manager (behaviour from its body; the
 * void return is inferred). */
void fn_8016D9D8(UnkManager_8006D6A8 *manager);
/* Stores index at 0x20 and passes it to fn_800749FC with fn_8006F754's object; then, when the byte
 * at 0x28 is set and the byte at 0x29 is clear, sets the byte at 0x14A of lbl_8057D6A0 to 1 when
 * the low byte of Mission::fn_8016AA90's result (a virtual call) for the mission at 0x8 + 8 * index
 * is non-zero and to 0 otherwise, or clears it when that mission is null (behaviour from its body; the parameter name and the void return are
 * inferred). */
void fn_8016DE3C(UnkManager_8006D6A8 *manager, int index);
}

#endif
