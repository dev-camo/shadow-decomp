#ifndef GAME_COMMONBOMB_H
#define GAME_COMMONBOMB_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

class CharInfo;

extern "C" {
/* Creates a 0x50-byte CommonBomb task (Game/CommonBomb.cpp) at *position (copied without a null
 * check) under the task root 11 with no owner (an empty weak pointer). type selects one of the
 * file's four blast types (radius, duration and effect id) without a range check: valid types are 0
 * through 3. mask is tested against the category of the owner of the attack object in the callback
 * parameter's field_0x8 (bit 2 for CATEGORY_GADGET, bit 1 for CATEGORY_ENEMY, bit 0 for
 * CATEGORY_PLAYER and CATEGORY_VEHICLE: a match skips the store of 1 in the parameter's
 * field_0x30). value is passed on to the task's attack object's fn_80054DD0 (meaning unknown). The
 * empty weak pointer and the task are constructed only when the allocation of the task succeeds;
 * nothing else is done when it fails, and nothing is returned. */
void fn_801DD0BC(const Vector3 *position, int type, int mask, float value);
/* As fn_801DD0BC, with a copy of owner passed to the probe that the task creates (CreateSphere).
 * The task is constructed only when its allocation succeeds. The const reference is inferred; the
 * code is that of a pointer parameter. */
void fn_801DD040(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position, int type,
                 int mask, float value);
}

#endif
