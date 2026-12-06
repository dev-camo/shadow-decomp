#ifndef GAME_COMMONBOMB_H
#define GAME_COMMONBOMB_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

class CharInfo;

extern "C" {
/* Creates a 0x50-byte CommonBomb task (Game/CommonBomb.cpp) at *position (copied without a null
 * check) under the task layer 11 with no owner (an empty weak pointer). type selects one of the
 * file's four blast types (radius, duration and effect id) without a range check: valid types are 0
 * through 3. mask is tested against the word at 0x5C of the owner of the attack object in the
 * callback parameter's field_0x8 (bit 2 for 4, bit 1 for 3, bit 0 for 1 or 6: a match skips the
 * store of 1 in the parameter's field_0x30). value is passed on to the task's attack object's
 * fn_80054DD0 (meaning unknown). The empty weak pointer and the task are constructed only when the
 * allocation of the task succeeds; nothing else is done when it fails, and nothing is returned. */
void fn_801DD0BC(const Fn8040Vector3 *position, int type, int mask, float value);
/* As fn_801DD0BC, with a copy of owner passed to the probe that the task creates (fn_800C7EA8).
 * The task is constructed only when its allocation succeeds. The const reference is inferred; the
 * code is that of a pointer parameter. */
void fn_801DD040(const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 *position, int type,
                 int mask, float value);
}

#endif
