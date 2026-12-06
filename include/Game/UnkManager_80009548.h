#ifndef GAME_UNKMANAGER_80009548_H
#define GAME_UNKMANAGER_80009548_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The object that fn_80009548 returns: a static object (at 0x8056EE14 in the USA release) that
 * the function constructs and registers for destruction on first use. Its class and the original
 * function names are unknown. */
class UnkManager_80009548;

namespace PJSCamera {
class PJSCameraFactory;
} // namespace PJSCamera

/* The object that the word at 0xF4 of the manager's entry points to (placeholder name after
 * fn_801C0B98, which returns it; the original class is unknown). PJSCamera::CameraModeFixEye passes
 * the vector at 0x0 to fn_8000A5D4 as the end point and the vector at 0x30 to fn_8000ACE4. Only
 * those two vectors, the bit set at 0x40 and the floats at 0x4C and 0x50 are mapped; the size is
 * not known. */
struct UnkEntryTarget_801C0B98 {
    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ u8 field_0xC[0x30 - 0xC];
    /* 0x30 */ Fn8040Vector3 field_0x30;
    /* 0x3C */ u8 field_0x3C[0x40 - 0x3C];
    /* A bit set of three words (bit n in word n / 32): the stage camera manager passes its address
     * to fn_8006CD78 to test bits 2 (0x801CA04C) and 0x3C (0x801CB468). */
    /* 0x40 */ u32 field_0x40[3];
    /* The stage camera manager compares the sum of the squares of these two floats with 0.0001
     * (0x801CB4D0-0x801CB4E8; meaning unknown). */
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
};
CHECK_OFFSETOF(UnkEntryTarget_801C0B98, field_0x30, 0x30);
CHECK_OFFSETOF(UnkEntryTarget_801C0B98, field_0x40, 0x40);
CHECK_OFFSETOF(UnkEntryTarget_801C0B98, field_0x4C, 0x4C);
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkEntryTarget_801C0B98, 0x54);

/* The member at 0xF8 of the manager's entry, whose address fn_801CFA4C returns (placeholder name
 * after that function; the original class is unknown). PJSCamera::AdjustLinerLocal's UnkSlot1
 * subtracts its vector at 0x40 from the adjuster's start point. Only that vector is mapped; the
 * size is not known. */
struct UnkEntryPart_801CFA4C {
    /* 0x00 */ u8 field_0x0[0x40];
    /* 0x40 */ Fn8040Vector3 field_0x40;
};
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x40, 0x40);
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkEntryPart_801CFA4C, 0x4C);

/* The entry of the manager that fn_8000D0F0 looks up by index (placeholder name; the original class
 * is unknown). Only the two vectors whose addresses fn_80010244 and fn_800101F8 return, the
 * matrix at 0x6C, the pointer at 0xF4 and the member at 0xF8 are mapped here; the size is not
 * known. */
struct UnkEntry_8000D0F0 {
    /* 0x00 */ u8 field_0x0[0x8];
    /* 0x08 */ Fn8040Vector3 field_0x8;
    /* 0x14 */ Fn8040Vector3 field_0x14;
    /* 0x20 */ u8 field_0x20[0x4C];
    /* 0x6C */ Fn8040Matrix34 field_0x6C;
    /* 0x9C */ u8 field_0x9C[0xF4 - 0x9C];
    /* Read by fn_801C0B98. */
    /* 0xF4 */ UnkEntryTarget_801C0B98 *field_0xF4;
    /* fn_801CFA4C returns its address. */
    /* 0xF8 */ UnkEntryPart_801CFA4C field_0xF8;
};
CHECK_OFFSETOF(UnkEntry_8000D0F0, field_0x8, 0x8);
CHECK_OFFSETOF(UnkEntry_8000D0F0, field_0x14, 0x14);
CHECK_OFFSETOF(UnkEntry_8000D0F0, field_0x6C, 0x6C);
CHECK_OFFSETOF(UnkEntry_8000D0F0, field_0xF4, 0xF4);
CHECK_OFFSETOF(UnkEntry_8000D0F0, field_0xF8, 0xF8);

extern "C" {
/* Returns the object, constructing it on first use. */
UnkManager_80009548 *fn_80009548(void);
/* Looks up the entry with the given index (fn_8000D0F0) and passes value and arg2 to fn_8000EDD0,
 * whose result it hands to the entry's member at 0xEC (behaviour inferred from its body). BkWorm
 * passes 0.5, 0 and 0; the position of the float among the integer parameters is inferred. */
void fn_8000D8EC(UnkManager_80009548 *manager, float value, int arg2, int index);
/* Behaviour inferred from the CityLaser gadget's call only: three floats and an integer (0). */
void fn_8000D664(UnkManager_80009548 *manager, int arg1, float arg2, float arg3, float arg4);
/* Returns the address of the vector 0x8 bytes into the entry with the given index (behaviour
 * inferred from its body, which looks the entry up with fn_8000D0F0). */
Fn8040Vector3 *fn_80009370(UnkManager_80009548 *manager, int index);
/* Returns position as projected for view, the address of an entry's vector at 0x8 (behaviour
 * inferred: it builds a matrix from view and transforms position with it, then divides x and y by
 * z times the tangents of the floats 0x1C and 0x20 bytes after view, each times lbl_805F1794, x
 * negated, and by the two floats that fn_80272DB0 gives for arg2). EnemyBaseAI's slot 0x1C tests
 * whether a result lies within -1 to 1 in x and y and not above 0 in z. */
Fn8040Vector3 fn_8000F57C(const Fn8040Vector3 *view, const Fn8040Vector3 *position, int arg2);
/* Returns the angles that fn_8000A610 computes from the entry with the given index (behaviour
 * inferred). The BDTrue and HINTRING gadgets use them as rotation angles. */
UnkRotation3 fn_80109B80(UnkManager_80009548 *manager, int index);
/* Returns the address of the vector 0x8 bytes into the entry with the given index (behaviour
 * inferred from its body). BDHologram and RainEffect pass 0 for index. */
Fn8040Vector3 *fn_80010244(UnkManager_80009548 *manager, int index);
/* Looks up the entry with the given index (behaviour inferred from its callers: fn_80010244 and
 * fn_800101F8 return the addresses 0x8 and 0x14 bytes into the entry). */
boost::shared_ptr<UnkEntry_8000D0F0> fn_8000D0F0(UnkManager_80009548 *manager, int index);
/* Returns angles whose x and y come from the direction of the difference of the vector at view and
 * the vector 0xC bytes after it, and whose z is the float 0x18 bytes after view, copied unchanged
 * (behaviour inferred from its body). fn_80109B80 passes field_0x8 of an entry, so the second
 * vector is field_0x14 and the float is the word at 0x20 of the entry. */
UnkRotation3 fn_8000A610(const Fn8040Vector3 *view);
/* Returns the address of the vector 0x14 bytes into the entry with the given index (behaviour
 * inferred from its body). RainEffect passes 0 for index and subtracts the translation of the
 * entry's matrix at 0x6C from the vector. */
Fn8040Vector3 *fn_800101F8(UnkManager_80009548 *manager, int index);
/* Returns the pointer at 0xF4 of the entry with the given index (behaviour from its body). It lies
 * among PJSCamera::CameraModeFixEye's functions. The UnkSlot1 of CameraModeFixEye2,
 * CameraModeFixLook and CameraModeFixLook2 (0x801C0D18, 0x801C116C, 0x801C1434), fn_801C4594
 * (0x801C4738, called from CameraModeGeneral's constructor), fn_801C97A8 (0x801C9854) and virtual
 * functions of PJSCamera::AdjustLinerLocal (0x801CF838) and PJSCamera::AdjustCosRot (0x80358CE8)
 * call it too. */
UnkEntryTarget_801C0B98 *fn_801C0B98(UnkManager_80009548 *manager, int index);
/* Returns the address of the member at 0xF8 of the entry with the given index (behaviour from its
 * body). It lies among PJSCamera::AdjustLinerLocal's functions; the UnkSlot1 of that class and of
 * PJSCamera::AdjustCosRot (0x80358E24, call at 0x80358E44) call it. */
UnkEntryPart_801CFA4C *fn_801CFA4C(UnkManager_80009548 *manager, int index);
/* Passes the address of the member at 0xEC of the entry with the given index to fn_8000D578
 * (behaviour inferred from its body; purpose unknown). The Tornado gadget's towing task calls it
 * with 0 when it is destroyed, after fn_8000D664 with 0 when it was created. */
void fn_8000D534(UnkManager_80009548 *manager, int index);
/* For each entry of the vector at 0x4 whose object has a non-zero first byte, passes the object and
 * dt to fn_80270618 (behaviour from its body; purpose unknown). Every visited entry must hold a live
 * object: the object pointer is read and its first byte tested without a null check, so an entry
 * left null by a failed allocation in fn_8000D1E0 is not skipped. PJSCamera::PJSCameraPostTask
 * calls it from its Update. */
void fn_8000D170(UnkManager_80009548 *manager, float dt);
/* When the word at 0x0 is null: stores factory there, adds two entries to the vector at 0x4
 * (through fn_8000D2B4, inferred to append), each a 0x144-byte object
 * constructed by fn_8026FCFC with index 0 or 1 when its allocation succeeds (null otherwise), and
 * passes 0 to fn_8000D270. Otherwise does nothing (behaviour from its body). The factory parameter
 * type comes from the task group's constructor, its only caller here. */
void fn_8000D1E0(UnkManager_80009548 *manager, PJSCamera::PJSCameraFactory *factory);
void fn_8000D270(UnkManager_80009548 *manager, int index);
/* Returns where position appears on the screen from the entry with the given index (behaviour
 * inferred from its body): it transforms position by the matrix at 0x3C of the entry
 * (fn_8000F808), divides the result's x and y by its z times the tangents of half the two angles of
 * the record that fn_8000F7BC returns (x by the negated product) and by the two floats that
 * fn_80272DB0 gives, converts them to screen coordinates with fn_8000F4A0 and returns those as x
 * and y with the result's negated z as z. It takes no manager. */
Fn8040Vector3 fn_8000F654(const Fn8040Vector3 &position, int index);
}

/* The matrix of the entry with the given index (name inferred; an inline function: other code
 * calls its out-of-line copy at 0x800D4E3C). */
inline Fn8040Matrix34 *GetEntryMatrix(UnkManager_80009548 *manager, int index) {
    /* The original returns the address after the temporary is destroyed, so it relies on the
     * manager holding another reference to the entry. */
    UnkEntry_8000D0F0 *entry = fn_8000D0F0(manager, index).get();

    return &entry->field_0x6C;
}

#endif
