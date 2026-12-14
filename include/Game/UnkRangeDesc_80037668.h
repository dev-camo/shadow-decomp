#ifndef GAME_UNKRANGEDESC_80037668_H
#define GAME_UNKRANGEDESC_80037668_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The shape part of a range description (placeholder name): the range kind and the shape data
 * for that kind. The EnemyAttack request at USA (GUPE8P) 0x802B0068-0x802B0078 builds one with
 * kind 0 and a local UnkSphere_80035CEC as the data. */
struct UnkRangeShape_80037668 {
    /* The range that CharaColliBase::fn_80037668 creates: 0 sphere, 1 box, 2 capsule, 3 cylinder,
     * 4 plane (compared as a signed word). */
    /* 0x0 */ s32 kind;
    /* The shape data of that kind (its type depends on kind). The sphere range copies the data
     * into itself (USA (GUPE8P) 0x80035C60-0x80035C80); the other kinds are not checked. */
    /* 0x4 */ const void *data;
};
CHECK_SIZEOF(UnkRangeShape_80037668, 0x8);

/* The description that CharaColliBase::fn_80037668 turns into a range (placeholder name).
 * Descriptions come in lists that end with an entry whose shape.data is null: fn_800C86A8 tests
 * the second entry's data (USA (GUPE8P) 0x800C86B4) and, when it is not null, passes the list to
 * CharaColliGeneral's constructor (0x800C8808), which walks it in steps of 0x10 bytes until that
 * null entry (0x800C37B0). The boss collision tables' UnkBossParamRecordData entries have the
 * same layout (that constructor passes each one to fn_80037668 at 0x800C378C); the two types are
 * not merged yet. */
struct UnkRangeDesc_80037668 {
    /* 0x00 */ UnkRangeShape_80037668 shape;
    /* The sphere range passes both words to the RangeBase constructor (0x800292C4), which
     * stores them as its flags and field_0x20 (meaning unknown). EnemyAttack stores 0x40000 in
     * field_0x8. */
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
};
CHECK_SIZEOF(UnkRangeDesc_80037668, 0x10);

#endif
