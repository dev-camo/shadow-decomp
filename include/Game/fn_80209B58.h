#ifndef GAME_FN_80209B58_H
#define GAME_FN_80209B58_H

#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class Task;

/* Launch parameters passed to SpawnThrowBomb and ThrowBomb::Launch (placeholder name; callers
 * include EggBalloon, GunBeetle, EggLastMech, EggPierrot, and HeavyDog0510CtrlUnit). The default
 * constructor (0x80145B58) copies the zero vector lbl_805E07A0 into both vectors, stores 5 and 4
 * in the floats and sets the flag; field_0x0 is the start position, field_0xC the initial
 * velocity, field_0x18 the fuse time, field_0x1C the explosion radius, and field_0x20 enables
 * explode-on-touch (meanings inferred from ThrowBombImpl::Launch). */
struct UnkParams_80145B58 {
    UnkParams_80145B58()
        : field_0x0(lbl_805E07A0), field_0xC(lbl_805E07A0), field_0x18(5.0f), field_0x1C(4.0f),
          field_0x20(true) {}
    /* The constructor at 0x80194C1C: copies field_0x0 and field_0xC from the two vectors, stores
     * field_0x18 and field_0x20 and a constant in field_0x1C (behaviour from its body; the
     * reference spellings are inferred). */
    UnkParams_80145B58(const Vector3 &vector0, const Vector3 &vector1, float arg2, bool arg3);

    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ bool field_0x20;
};
CHECK_SIZEOF(UnkParams_80145B58, 0x24);

extern "C" {
/* Creates a 0xD4-byte ThrowBombImpl with kind (constructor 0x8020CAAC), passes params to Launch,
 * and creates a 0x30-byte ThrowBombTask under parent for it (0x80209CA8) when that allocation
 * succeeds (behaviour from its body; name inferred). Of the shared pointers created here only the
 * task's outlives the call.
 * Unchecked: Launch is called through the new pointer before the task is allocated, so a failed
 * object allocation calls through null; if only the task's allocation fails, the object is
 * destroyed when the function returns. */
void SpawnThrowBomb(Task *parent, int kind, const UnkParams_80145B58 *params);
}

#endif
