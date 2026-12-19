#ifndef GAME_TPJSEVENTACTIONSCENE_H
#define GAME_TPJSEVENTACTIONSCENE_H

#include <dolphin/types.h>
#include "layout_check.h"

struct RpAtomic;

/* One model part of an event actor (placeholder name): 20 of them follow the actor's header.
 * Only the members the scene code uses are mapped. */
struct UnkActorPart_80170A9C {
    /* 0x00 */ u8 field_0x0[0x8];
    /* The part's clump. */
    /* 0x08 */ struct RpClump *field_0x8;
    /* 0x0C */ u8 field_0xC[0xA8 - 0xC];
    /* Set to -1 by the actor's constructor (meaning unknown). */
    /* 0xA8 */ s32 field_0xA8;
};
CHECK_SIZEOF(UnkActorPart_80170A9C, 0xAC);

/* The 0x84-byte block at 0x20 of an event actor (placeholder name), cleared as one object by the
 * actor's constructor. */
struct UnkActorMotion_80170A9C {
    /* 0x00 */ u8 field_0x0[0x80];
    /* Set to -1 by the actor's constructor after the clear (meaning unknown). */
    /* 0x80 */ s32 field_0x80;
};
CHECK_SIZEOF(UnkActorMotion_80170A9C, 0x84);

/* An actor of an event scene (placeholder name; the scene code allocates 0xFBC bytes and
 * constructs it with fn_80170A9C). Members are mapped from the constructor and the scene code. */
class UnkActor_80170A9C {
  public:
    /* Clears the actor and stores its name and arg2 (behaviour from its body). */
    UnkActor_80170A9C(const char *name, s32 arg2);

    /* Set to 4 by the constructor (meaning unknown). */
    /* 0x000 */ s32 field_0x0;
    /* 0x004 */ u8 field_0x4[0x8];
    /* 0x00C */ u8 field_0xC[0x14];
    /* 0x020 */ UnkActorMotion_80170A9C field_0x20;
    /* 0x0A4 */ u8 field_0xA4[0x10];
    /* 0x0B4 */ UnkActorPart_80170A9C field_0xB4[20];
    /* 0xE24 */ const char *field_0xE24;
    /* 0xE28 */ bool field_0xE28;
    /* 0xE2C */ s32 field_0xE2C;
    /* 0xE30 */ float field_0xE30;
    /* 0xE34 */ s32 field_0xE34;
    /* 0xE38 */ bool field_0xE38;
    /* 0xE3C */ u8 field_0xE3C[0x180];
};
CHECK_SIZEOF(UnkActor_80170A9C, 0xFBC);

/* fn_80456C54 callbacks over a clump's atomics (see the scene code). */
RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data);
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data);

#endif
