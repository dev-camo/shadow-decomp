#ifndef GAME_UNKSOUNDMANAGER_80053164_H
#define GAME_UNKSOUNDMANAGER_80053164_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>

/* The manager returned by fn_80053164 (placeholder names: the original class and function names
 * are unknown). fn_80053164 constructs it on first use, registers its destructor and caches its
 * address in a static pointer (behaviour inferred). */
class UnkSoundManager_80053164;

extern "C" {
UnkSoundManager_80053164 *fn_80053164(void);
/* Plays sound id at position; returns false for id 0xFFFF (behaviour inferred; arg3 and arg4 are
 * passed on and not understood). The weapons pass ids from 0x2000 upwards. */
bool fn_801D54F4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position, int arg3,
                 u16 arg4);
/* Another way to play sound id: gets an object from fn_801D5B74 (with 0 for its last two
 * arguments), passes it to fn_801D9780 and stores arg2 as its byte at 0x6 and arg3 as its word at
 * 0x18; returns false for id 0xFFFF or when there is no object (behaviour inferred; arg2 and arg3
 * are not understood). */
bool fn_801D560C(UnkSoundManager_80053164 *manager, u16 id, int arg2, int arg3);
/* Plays sound id at position (behaviour inferred); returns false for id 0xFFFF or when fn_801D5B74
 * gives no object. owner is a key identifying the caller, not a typed object: it is only compared
 * with a sound object's word at 0x18 and stored there, and callers pass themselves, other values
 * or 0. When owner is not null and fn_801D5A64 finds a sound for id and owner, it moves that sound
 * to position (fn_801D956C), stores arg5 as its byte at 0x6 and, unless fn_801D9608 returns 1,
 * passes arg4 and arg6 to fn_801D95A4; either way it returns true without starting another sound.
 * Otherwise it starts a new sound with fn_801D5B74 (bit 1 of arg4 selects that call's flag),
 * passes it to fn_801D9780, passes arg4 with the position to fn_801D9688 and arg4 with arg6 to
 * fn_801D9714, and stores arg5 as its byte at 0x6 and owner as its word at 0x18. arg4 to arg6 are
 * not understood. arg5 is wider than a byte: ElecFan converts a computed value to a signed byte
 * and sign-extends it when it passes it (the width is otherwise unknown). */
bool fn_801D53C4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position,
                 const void *owner, u16 arg4, int arg5, s16 arg6);
/* Plays sound 0xE00B through fn_801D5B74 and returns whether it started (behaviour inferred; the
 * RING gadget calls it when a ring is collected). It returns false without playing while the
 * float at 0x18 of manager is greater than the float at 0x805F5DD8, and when fn_801D5B74 returns
 * null; otherwise it sets that float to the float at 0x805F5DDC and gives the sound a byte from a
 * two-entry table at 0x8053CE14, taking the entries in turn. */
bool fn_801D5300(UnkSoundManager_80053164 *manager);
/* Passes id, arg2 and arg3 to fn_801D7A50 and ignores manager (behaviour from its body; purpose
 * unknown, the return type is inferred). Weapon::ChaosSpear::ChaosSpear passes 0xF and 0x10 with -1
 * and -1. */
void fn_801D51A0(UnkSoundManager_80053164 *manager, int id, s8 arg2, int arg3);
/* Calls fn_801D7DA0 and ignores manager (behaviour from its body; the return type is inferred).
 * ActStageController's fn_801D3838 calls it for its indices other than 3 and 4. */
void fn_801D5118(UnkSoundManager_80053164 *manager);
/* Passes name to fn_801D7E10 and ignores manager (behaviour from its body; the return type is
 * inferred). ActStageController's fn_801D3888 passes it ADX file names. */
void fn_801D5138(UnkSoundManager_80053164 *manager, const char *name);
/* Passes name to fn_801D7F2C and then, with the object that fn_800BB74C returns, to fn_801E4F70;
 * it ignores manager (behaviour from its body; the return type is inferred). ActStageController
 * passes it ADX file names, among them the stage's song. */
void fn_801D524C(UnkSoundManager_80053164 *manager, const char *name);
/* Each of the following passes its arguments to one virtual function of the object at manager's
 * word 0 when that word is not null, and does nothing otherwise (behaviour from their bodies; the
 * purposes, the parameter types and the void returns are inferred from the callers in
 * Game/fn_801D88EC.cpp, which pass the two numbers of a sound slot's voice as high and low). The
 * slot in the vtable is given for each. */
void fn_801D5D10(UnkSoundManager_80053164 *manager, s8 high, s8 low, s8 arg3, s8 arg4); /* 0x50 */
void fn_801D5D48(UnkSoundManager_80053164 *manager, s8 high, s8 low);                   /* 0x48 */
void fn_801D5D80(UnkSoundManager_80053164 *manager, s16 pitch, s8 high, s8 low);        /* 0x4C */
void fn_801D5DB8(UnkSoundManager_80053164 *manager, s8 volume, s8 high, s8 low);        /* 0x38 */
void fn_801D5DF0(UnkSoundManager_80053164 *manager, s8 rear, s8 high, s8 low);          /* 0x44 */
void fn_801D5E28(UnkSoundManager_80053164 *manager, s8 pan, s8 high, s8 low);           /* 0x3C */
void fn_801D5E60(UnkSoundManager_80053164 *manager, s8 high, s8 low);                   /* 0x30 */
void fn_801D5E98(UnkSoundManager_80053164 *manager, s8 arg1, s8 arg2, u8 arg3, s8 high, s8 low,
                 float arg6); /* 0x24 */
}

#endif
