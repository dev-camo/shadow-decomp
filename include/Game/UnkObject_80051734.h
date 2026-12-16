#ifndef GAME_UNKOBJECT_80051734_H
#define GAME_UNKOBJECT_80051734_H

#include "Game/Singleton.h"
#include "Game/fn_8040DB6C.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Borrowed view of fn_80051734's singleton (placeholder name). Its constructor (0x8034A3AC)
 * constructs the six states at 0x28 with __construct_array and fn_8040DD24, then clears the
 * 0x20 bytes at 0x0, the byte at 0x118 and the word at 0x11C and stores 1 at 0x120. fn_800A871C
 * indexes the two words at 0x11C. The other members and the native lifetime are not recovered. */
class UnkObject_80051734 {
  public:
    /* USA (GUPE8P) 0x8034A3AC and 0x8034A334. */
    UnkObject_80051734();
    ~UnkObject_80051734();

    /* Returns element index of field_0x28 (name inferred; TStageKeyNoInput::Update queries
     * element 4 through an inline accessor that evaluates UnkObjectSingleton_80051734::Instance()
     * before loading 0.0f). */
    const Fn8040DD24State &GetElement(int index) const {
        return field_0x28[index];
    }

    /* 0x000 */ u8 field_0x0[0x28];
    /* 0x028 */ Fn8040DD24State field_0x28[6];
    /* 0x118 */ u8 field_0x118[0x11C - 0x118];
    /* 0x11C */ u32 field_0x11C[2];

  private:
    /* Reconstruction safeguards: copy and assignment are not recovered. */
    UnkObject_80051734(const UnkObject_80051734 &);
    UnkObject_80051734 &operator=(const UnkObject_80051734 &);
};
CHECK_OFFSETOF(UnkObject_80051734, field_0x28, 0x28);
CHECK_OFFSETOF(UnkObject_80051734, field_0x11C, 0x11C);
/* The 0x124 bytes of its .bss object (0x80575D34 in the USA release). */
CHECK_SIZEOF(UnkObject_80051734, 0x124);

/* Singleton accessor kept in Game/fn_80051528.cpp (USA (GUPE8P) 0x80051734; placeholder
 * typedef). */
typedef Sonicteam::System::Singleton<UnkObject_80051734,
                                     Sonicteam::System::CreateStatic<UnkObject_80051734> >
    UnkObjectSingleton_80051734;

extern "C" {
void fn_80349F28(UnkObject_80051734 *object);
}

#endif
