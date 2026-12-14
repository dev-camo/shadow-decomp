#ifndef GAME_UNKMESSAGEDATA_80049E1C_H
#define GAME_UNKMESSAGEDATA_80049E1C_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RwTexDictionary;
struct Rt2dBrush;
struct Rt2dFont;
struct UnkMessageTable_80049E1C;

/* Font slot inside UnkMessageData_80049E1C (placeholder name; layout from fn_8004A584/A604/A7B4). */
struct UnkMessageFontSlot_80049E1C {
    /* 0x0 */ Rt2dFont *font;
    /* 0x4 */ int *charTable;
};
CHECK_SIZEOF(UnkMessageFontSlot_80049E1C, 0x8);

/* The 0x74-byte object that fn_80049E1C and fn_80049BC0 search (placeholder name; the original
 * class is unknown; member names m_txd, m_fonts, m_activeFont, m_brush and m_table are inferred
 * from use). UnkManager_80109D64 holds a weak pointer to it. StageSequence::PlayHard allocates
 * 0x74 bytes via the constructor at USA 0x8004ABD0 and destroys it via USA 0x8004AB88. */
class UnkMessageData_80049E1C {
  public:
    UnkMessageData_80049E1C(const char *name, bool arg1);
    ~UnkMessageData_80049E1C();

    /* 0x00 */ RwTexDictionary *m_txd;
    /* 0x04 */ UnkMessageFontSlot_80049E1C m_fonts[10];
    /* 0x54 */ Rt2dFont *m_activeFont;
    /* 0x58 */ Rt2dBrush *m_brush;
    /* 0x5C */ UnkMessageTable_80049E1C *m_table;
    /* 0x60 */ u8 field_0x60;
    /* 0x61 */ bool field_0x61;
    /* 0x62 */ u8 field_0x62[2];
    /* folderPause and MessageTask store a value from a float table here before they call
     * fn_80049BC0 (meaning unknown). */
    /* 0x64 */ float field_0x64;
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ s32 field_0x70;

  private:
    /* Copy contract is not recovered, so copying and assignment are declared private and left
     * undefined. */
    UnkMessageData_80049E1C(const UnkMessageData_80049E1C &);
    UnkMessageData_80049E1C &operator=(const UnkMessageData_80049E1C &);
};
CHECK_SIZEOF(UnkMessageData_80049E1C, 0x74);

/* An entry of the sorted table at 0x5C of UnkMessageData_80049E1C (placeholder name): fn_80049E1C
 * and fn_80049BC0 return one, and fn_80049E1C steps through the table in 0x14-byte strides. */
struct UnkMessageEntry_80049BC0 {
    /* On-disk byte offset from the start of UnkMessageTable_80049E1C, fixed up in place by
     * fn_8004A684 into a pointer to the UTF-16 message text. */
    /* 0x00 */ u16 *field_0x0;
    /* The key fn_80049E1C searches for: 1000 times the first number plus 100 times the second
     * plus the third. */
    /* 0x04 */ s32 field_0x4;
    /* MessageTask compares it between entries and stores the shown entry's value in the
     * manager's field_0x28, which fn_801FAC44 and fn_801FAF00 compare it with (meaning unknown). */
    /* 0x08 */ s32 field_0x8;
    /* MessageTask ends the shown message once its elapsed time reaches this value divided by 60,
     * or 180 divided by 60 when it is 0. */
    /* 0x0C */ s32 field_0xC;
    /* fn_80049BC0 stores it through its arg4 when arg4 is not null; MessageTask passes it to
     * fn_801D51A0 when it is not negative, and StageAction::GoalAction reads it as a voice/sound id
     * (meaning inferred). */
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkMessageEntry_80049BC0, 0x14);

/* Header of the .fnt message table at UnkMessageData_80049E1C::m_table (placeholder name). */
struct UnkMessageTable_80049E1C {
    /* 0x0 */ s32 count;
    /* 0x4 */ UnkMessageEntry_80049BC0 entries[1];
};

extern "C" {
/* Loads message data by name (or clears when name is null) and returns a shared pointer to it
 * (USA 0x8017792C). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_8017792C(const char *name);
/* Returns a copy of the shared pointer at 0x20 of the object that the pointer at 0x805EF320 (USA)
 * holds, or an empty pointer when that pointer is null (behaviour from its body; the pointee type
 * is inferred: the copy is made by the copy constructor that fn_801FAC44 uses on the locked weak
 * pointer of UnkManager_80109D64). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_80177C80(void);
/* Returns the entry of the table at 0x5C of data whose field_0x4 is 1000 times arg1 plus 100
 * times arg2 plus arg3 (a binary search over the count in the table's first word), or null when
 * the table pointer is null or has no such entry (behaviour from its body; the names are not
 * known). */
UnkMessageEntry_80049BC0 *fn_80049E1C(UnkMessageData_80049E1C *data, int arg1, int arg2, int arg3);
/* Returns null at once when byte 0xA of lbl_8057D6A0 is clear. Otherwise it passes data, arg1,
 * arg2, arg3, 0 and arg4 to fn_80049D38, and when that returns null and arg2 is not 0, calls it
 * again with 0 for arg2 and goes on with arg2 as 0. It returns null when the lookup found nothing;
 * otherwise it passes arg5 and arg6 to fn_8004A074 and returns the entry of the table at 0x5C of
 * data whose word at 0x4 is 1000 times arg1 plus 100 times arg2 plus arg3, or null when the table
 * pointer is null or has no such entry (behaviour from its body, which does not read arg7; the
 * meanings are not known). fn_80049D38 stores the field_0x10 of the entry it finds through arg4
 * when arg4 is not null; folderPause passes null and MessageTask the address of a local. arg7
 * follows the floats: MessageTask's call loads its byte argument after both floats (USA (GUPE8P)
 * 0x801FB514), the order that declaration order gives. */
UnkMessageEntry_80049BC0 *fn_80049BC0(UnkMessageData_80049E1C *data, int arg1, int arg2, int arg3,
                                      s32 *arg4, float arg5, float arg6, int arg7);
}

#endif
