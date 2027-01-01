#ifndef GAME_COLLISION_CHARACOLLIBODYCHARINFO_H
#define GAME_COLLISION_CHARACOLLIBODYCHARINFO_H

#include "Game/Collision/CharaColliBody.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliBodyCharInfo (class name from RTTI, with CharaColliBody, CharaColliBaseCharInfo and
 * CharaColliBase as bases): a CharaColliBody that follows its owner. The constructor (0x800C17DC)
 * takes the position, the rotation and the rotate order from the owner, and FollowOwner copies the
 * ones that changed; SetPosition and SetRotation do nothing. */
class CharaColliBodyCharInfo : public CharaColliBody {
  public:
    /* owner is passed by value: CharaColliManager::Create copies its weak pointer into a temporary
     * for the call (0x800C8244). The owner must be alive: the constructor uses the results of its
     * three lock() calls without a null check (it reads the rotate order at 0x800C1844;
     * CharaColliBody's constructor reads the position and rotation). group and id are passed on
     * unchanged to CharaColliBody's constructor, whose comment covers their types. */
    CharaColliBodyCharInfo(boost::weak_ptr<CharInfo> owner, const Range::RangeDesc *desc, u16 group,
                           u16 id);
    virtual ~CharaColliBodyCharInfo();

    virtual void SetPosition(const Vector3 &position);
    virtual void SetRotation(const Angle3 &rotation);
    virtual void FollowOwner();
};
CHECK_SIZEOF_GC(CharaColliBodyCharInfo, 0x64);
CHECK_SIZEOF_PS2(CharaColliBodyCharInfo, 0x70);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
