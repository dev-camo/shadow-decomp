#ifndef GAME_COMMON_COMMONBOMB_H
#define GAME_COMMON_COMMONBOMB_H

#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

class CharInfo;

/* The types of blasts, from the smallest to the greatest. They are named after their effects in
 * COMMONEFFECT.EFD: Bomb_SMALL, Bomb, Bomb_BIG and Bomb_SUPER. */
enum CommonBombType {
    COMMON_BOMB_SMALL,
    COMMON_BOMB_NORMAL,
    COMMON_BOMB_BIG,
    COMMON_BOMB_SUPER,
    COMMON_BOMB_TYPE_COUNT
};

/* Whom a blast hits, by the category of the character (names inferred). */
enum CommonBombHitFlag {
    COMMON_BOMB_HIT_PLAYER = 0x1, /* and vehicles */
    COMMON_BOMB_HIT_ENEMY = 0x2,
    COMMON_BOMB_HIT_GADGET = 0x4,
    COMMON_BOMB_HIT_ALL = 0x7
};

/* Name inferred: creates a 0x50-byte CommonBomb task (CommonBomb.cpp) at *position (copied
 * without a null check) under the Gadget root with no owner (an empty weak pointer). type selects
 * the radius, the duration and the effect. hitFlags are CommonBombHitFlag bits, and damage is that
 * of the explosion. The empty weak pointer and the task are constructed only when the allocation of
 * the task succeeds; nothing else is done when it fails, and nothing is returned. */
void CreateCommonBomb(const Vector3 *position, CommonBombType type, int hitFlags, float damage);
/* The same with a copy of owner passed to the collision object that the task creates
 * (CreateSphere). The task is constructed only when its allocation succeeds. The const reference is
 * inferred; the code is that of a pointer parameter. */
void CreateCommonBomb(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
                      CommonBombType type, int hitFlags, float damage);

#endif
