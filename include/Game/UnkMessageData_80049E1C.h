#ifndef GAME_UNKMESSAGEDATA_80049E1C_H
#define GAME_UNKMESSAGEDATA_80049E1C_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x74-byte object that fn_80049E1C and fn_80049BC0 search (placeholder name; the original
 * class is unknown). UnkManager_80109D64 holds a weak pointer to it. Only the float at 0x64 is
 * mapped; StageSequence::PlayHard allocates 0x74 bytes via the constructor at USA 0x8004ABD0 and
 * destroys it via USA 0x8004AB88. */
class UnkMessageData_80049E1C {
  public:
    UnkMessageData_80049E1C(const char *name, bool arg1);
    ~UnkMessageData_80049E1C();

    /* 0x00 */ u8 field_0x0[0x64];
    /* folderPause stores a constant here before it calls fn_80049BC0 (meaning unknown). */
    /* 0x64 */ float field_0x64;
    /* 0x68 */ u8 field_0x68[0x74 - 0x68];

  private:
    /* Copy contract is not recovered, so copying and assignment are declared private and left
     * undefined. */
    UnkMessageData_80049E1C(const UnkMessageData_80049E1C &);
    UnkMessageData_80049E1C &operator=(const UnkMessageData_80049E1C &);
};
CHECK_SIZEOF(UnkMessageData_80049E1C, 0x74);

/* An entry that fn_80049BC0 and fn_80049E1C find (placeholder name; 0x14 bytes, only field_0x10
 * mapped). */
struct UnkMessageEntry_80049BC0 {
    /* 0x00 */ u8 field_0x0[0x10];
    /* Voice/sound ID read by StageAction::GoalAction (meaning inferred). */
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkMessageEntry_80049BC0, 0x14);

extern "C" {
/* Loads message data by name (or clears when name is null) and returns a shared pointer to it
 * (USA 0x8017792C). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_8017792C(const char *name);
/* Returns a copy of the shared pointer at 0x20 of the object that the pointer at 0x805EF320 (USA)
 * holds, or an empty pointer when that pointer is null (behaviour from its body; the pointee type
 * is inferred: the copy is made by the copy constructor that fn_801FAC44 uses on the locked weak
 * pointer of UnkManager_80109D64). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_80177C80(void);
/* Looks up an entry in data by id/arg2/arg3 (USA 0x80049E1C; returns null if not found). */
UnkMessageEntry_80049BC0 *fn_80049E1C(UnkMessageData_80049E1C *data, int id, int arg2, int arg3);
/* Returns null at once when byte 0xA of lbl_8057D6A0 is clear. Otherwise it passes data, arg1,
 * arg2, arg3, 0 and arg4 to fn_80049D38, and when that returns null and arg2 is not 0, calls it
 * again with 0 for arg2 and goes on with arg2 as 0. It returns null when the lookup found nothing;
 * otherwise it passes arg6 and arg7 to fn_8004A074 and returns the entry of the table at 0x5C of
 * data whose word at 0x4 is 1000 times arg1 plus 100 times arg2 plus arg3, or null when the table
 * pointer is null or has no such entry (behaviour from its body, which does not read arg5; the
 * parameter order between the integers and the floats and the meanings are not known). */
UnkMessageEntry_80049BC0 *fn_80049BC0(UnkMessageData_80049E1C *data, int arg1, int arg2, int arg3,
                                      int arg4, int arg5, float arg6, float arg7);
}

#endif
