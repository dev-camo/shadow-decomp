#ifndef GAME_UNKATOMICDATA_80037E0C_H
#define GAME_UNKATOMICDATA_80037E0C_H

#include "layout_check.h"
#include "rw/rpworld.h"

/* The render callback that a game render callback calls after its own work, with the data that
 * its installer keeps for the game callback (placeholder name). fn_80037BB0 (Game/fn_800379DC.cpp)
 * stores the colour it applies, the installer at USA (GUPE8P) 0x800381C4 the material parameters
 * that its render callbacks read, the installer at 0x80038A24 a render manager entry index (an
 * integer passed as the pointer), and the installer at 0x80164168 leaves data unset. The link
 * borrows data: it is not copied, so the installer's object must outlive the callback's use. The
 * debug display callers of fn_80037B84, for example, pass a local colour, and fn_80037C4C reads the
 * copy that fn_80037BB0 stored in the plugin, not the link's data. */
struct UnkAtomicRenderLink_80037D04 {
    /* 0x0 */ void *data;
    /* 0x4 */ RpAtomicCallBackRender renderCallBack;
};
CHECK_SIZEOF(UnkAtomicRenderLink_80037D04, 0x8);

/* The game's atomic plugin data (plugin ID 0x1FF, placeholder name). fn_80037E0C registers it with
 * this size; the stream callbacks save all but the render link, as UnkAtomicStreamData_80037E0C. */
struct UnkAtomicData_80037E0C {
    /* 0x00 */ RwRGBA color; /* fn_80037C4C applies it to every material of the geometry */
    /* 0x04 */ RwInt32 field_0x4;
    /* 0x08 */ RwInt32 field_0x8;
    /* The render callback at USA (GUPE8P) 0x801641EC passes the first word to
     * UnkRenderManager_800289B0::SelectEntry unless it is -1 and reads the third as a pointer. */
    /* 0x0C */ RwInt32 field_0xC[3];
    /* 0x18 */ UnkAtomicRenderLink_80037D04 renderLink;
};
CHECK_SIZEOF(UnkAtomicData_80037E0C, 0x20);

/* The plugin's stream record (placeholder name): the first 0x18 bytes of the plugin data, then two
 * words in place of the render link. The original writes those two words as they are on the stack
 * and the reader ignores them. The record is 0x20 bytes on every host, while the in-memory link
 * holds two pointers. */
struct UnkAtomicStreamData_80037E0C {
    /* 0x00 */ RwRGBA color;
    /* 0x04 */ RwInt32 field_0x4;
    /* 0x08 */ RwInt32 field_0x8;
    /* 0x0C */ RwInt32 field_0xC[3];
    /* 0x18 */ RwUInt32 reserved[2];
};
CHECK_SIZEOF(UnkAtomicStreamData_80037E0C, 0x20);

/* The accessors return FALSE or NULL and change nothing when the plugin is not registered. None of
 * them checks atomic. */
extern "C" {

/* Copies *color into the atomic's data (behaviour from its body). */
RwBool fn_80037DCC(RpAtomic *atomic, const RwRGBA *color);

/* Copies size / 4 words from params into field_0xC (behaviour from its body). size is a byte count
 * and is not checked: 16 or more bytes overwrite the render link (13 to 15 still copy three
 * words). The type of params is inferred: the caller at USA (GUPE8P) 0x80164168 passes its own
 * argument through with size 12. */
RwBool fn_80037D80(RpAtomic *atomic, const void *params, RwInt32 size);

/* Returns field_0xC (behaviour from its body). */
RwInt32 *fn_80037D5C(RpAtomic *atomic);

/* Copies *link into the atomic's render link (behaviour from its body). */
RwBool fn_80037D28(RpAtomic *atomic, UnkAtomicRenderLink_80037D04 *link);

/* Returns the atomic's render link (behaviour from its body). */
UnkAtomicRenderLink_80037D04 *fn_80037D04(RpAtomic *atomic);
}

#endif
