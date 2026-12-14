#ifndef GAME_UNKOBJECT_80051734_H
#define GAME_UNKOBJECT_80051734_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* One of the six 0x28-byte elements of fn_80051734's singleton (placeholder name after its
 * constructor, USA (GUPE8P) 0x8040DD24, which clears every member). The members are typed by the
 * constructor's stores; their meanings and signedness are not established. PJSCamera camera
 * modes test bits of the first three words with unsigned compares (for example at 0x801C56B8,
 * 0x801C56D8 and 0x801C1AD8) and read the two pairs of floats. */
struct UnkElement_8040DD24 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ s16 field_0x18;
    /* 0x1A */ s16 field_0x1A;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ s16 field_0x24;
    /* 0x26 */ s16 field_0x26;
};
CHECK_SIZEOF(UnkElement_8040DD24, 0x28);

/* Borrowed view of fn_80051734's singleton (placeholder name). Its constructor (0x8034A3AC)
 * constructs the six elements at 0x28 with __construct_array and 0x8040DD24, then clears the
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
    const UnkElement_8040DD24 &GetElement(int index) const {
        return field_0x28[index];
    }

    /* 0x000 */ u8 field_0x0[0x28];
    /* 0x028 */ UnkElement_8040DD24 field_0x28[6];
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
