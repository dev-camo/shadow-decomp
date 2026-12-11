#ifndef GAME_UNKOBJECT_802BE4C0_H
#define GAME_UNKOBJECT_802BE4C0_H

#include "Game/CSD/csdmProject.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The object that fn_802BE410 works on (placeholder name, after its constructor). In USA
 * (GUPE8P) it holds a Chao::CSD::CProject, so it has a destructor; in Japan (GUPJ8P) and PAL
 * (GUPP8P) it holds a pointer to one instead: the constructor only stores a float at 0x4 and
 * clears the pointer, fn_802BE410 allocates the 0x4C-byte CProject through Chao::CSD's allocator
 * and fn_802BE810 deletes it, and the object is 0xC bytes with no destructor. */
class UnkObject_802BE4C0 {
  public:
    UnkObject_802BE4C0();

    /* 0x0 */ u8 field_0x0[0x4];
    /* 0x4 */ float field_0x4;
#if defined(VERSION_GUPE8P)
    /* 0x8 */ Chao::CSD::CProject field_0x8;
#else
    /* 0x8 */ Chao::CSD::CProject *field_0x8;
#endif
};
#if defined(VERSION_GUPE8P)
CHECK_SIZEOF(UnkObject_802BE4C0, 0x54);
#else
CHECK_SIZEOF(UnkObject_802BE4C0, 0xC);
#endif

extern "C" {
void fn_802BE410(UnkObject_802BE4C0 *object);
#if !defined(VERSION_GUPE8P)
/* Japan and PAL only (named after its Japan address; PAL 0x802BE804): deletes the CProject at 0x8
 * through its virtual destructor when there is one, then clears the pointer and the byte at 0x0. */
void fn_802BE810(UnkObject_802BE4C0 *object);
#endif
}

#endif
