#ifndef GAME_UNK8018A374_H
#define GAME_UNK8018A374_H

#include "Game/UnkEnemySetData.h"
#include "Game/Geometry.h"
#include "layout_check.h"
#include <cstring>

/* Original type names unknown. The constructors of the three types are inline: their copies stand
 * right behind BkLarvaGenerator's constructor (0x8018A374, 0x8018A3CC and 0x8018A3D0, USA
 * (GUPE8P)), the first function that uses them, and Enemy's constructor calls the first one as
 * well. The empty ones precede separate clears of the 0x20- and 0x24-byte members. */
struct Unk8018A3D0 {
    Unk8018A3D0() {}

    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
};
CHECK_SIZEOF(Unk8018A3D0, 0x20);

struct Unk8018A3CC {
    Unk8018A3CC() {}

    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
};
CHECK_SIZEOF(Unk8018A3CC, 0x24);

struct Unk8018A374 {
    Unk8018A374() {
        memset(&field_0x0, 0, sizeof(field_0x0));
        memset(&field_0x20, 0, sizeof(field_0x20));
    }
    /* The PS2 release reads the move radius here (SLUS-21261, 0x3B95B0). All seven calls
     * pass the address of the boundary within the enemy. Name and const qualifier inferred. */
    float GetMoveRange() const {
        return field_0x0.field_0x18;
    }

    /* The reference and const qualifiers of the position parameters and the method-const
     * qualifiers of fn_801A6944 and fn_801A69A0 are inferred: the callers (such as fn_801A69A0's
     * at 0x8018B1E8) only pass addresses. */
    void fn_801A687C(const Vector3 &position);
    bool fn_801A68C0(const Vector3 &position);
    bool fn_801A6944(const Vector3 &position) const;
    bool fn_801A69A0(const Vector3 &position) const;
    /* setData is either the caller's own BkLarvaSetData member (0x2C bytes, passed at
     * 0x8018967C), into which SetAdapter::GetParams copies the owner's parameter block only when
     * the owner's size equals 0x2C, or the owner's block itself, whose pointer
     * SetAdapter::GetParamBlock returns (0x801A7328). Only the six common entries are read, and the
     * seventh entry differs per table: BK_CHAOS's table at 0x80555D78 has MaxLife at 0x18, and
     * BkChaosTask reaches 0x801A7328 from 0x802B07B0. Reference and const qualifiers inferred: the
     * callers pass addresses. */
    void fn_801A69FC(const Vector3 &position, const Angle3 &rotation,
                     const UnkEnemySetDataCommon &setData);

    /* 0x00 */ Unk8018A3D0 field_0x0;
    /* 0x20 */ Unk8018A3CC field_0x20;
};
CHECK_SIZEOF(Unk8018A374, 0x44);

#endif
