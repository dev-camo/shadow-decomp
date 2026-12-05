#ifndef GAME_UNKMESSAGEDATA_80049E1C_H
#define GAME_UNKMESSAGEDATA_80049E1C_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The object that fn_80049E1C and fn_80049BC0 search (placeholder name; the original class is
 * unknown). UnkManager_80109D64 holds a weak pointer to it. Only the float at 0x64 is mapped and
 * the size is not known. */
class UnkMessageData_80049E1C {
  public:
    /* 0x00 */ u8 field_0x0[0x64];
    /* folderPause stores a constant here before it calls fn_80049BC0 (meaning unknown). */
    /* 0x64 */ float field_0x64;

  private:
    /* Reconstruction safeguards: the view covers only a prefix of the object, whose native
     * constructor, destructor and copy contract are not recovered, so construction, copying,
     * assignment and destruction are declared private and left undefined. */
    UnkMessageData_80049E1C();
    UnkMessageData_80049E1C(const UnkMessageData_80049E1C &);
    UnkMessageData_80049E1C &operator=(const UnkMessageData_80049E1C &);
    ~UnkMessageData_80049E1C();
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkMessageData_80049E1C, 0x68);

/* An entry that fn_80049BC0 finds (placeholder name; 0x14 bytes, layout not recovered). */
struct UnkMessageEntry_80049BC0;

extern "C" {
/* Returns a copy of the shared pointer at 0x20 of the object that the pointer at 0x805EF320 (USA)
 * holds, or an empty pointer when that pointer is null (behaviour from its body; the pointee type
 * is inferred: the copy is made by the copy constructor that fn_801FAC44 uses on the locked weak
 * pointer of UnkManager_80109D64). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_80177C80(void);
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
