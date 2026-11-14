#ifndef GAME_CHARACOLLIBODYCHARINFO_H
#define GAME_CHARACOLLIBODYCHARINFO_H

#include "Game/CharaColliBody.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliBodyCharInfo (class name from RTTI, with CharaColliBody, CharaColliBaseCharInfo and
 * CharaColliBase as bases): a CharaColliBody that follows its owner. The constructor (0x800C17DC)
 * takes the position, the rotation and the word at 0x30 from the owner, and UnkSlot32 copies the
 * ones that changed; SetPosition and SetRotation do nothing. */
class CharaColliBodyCharInfo : public CharaColliBody {
  public:
    /* owner is passed by value: the creator at 0x800C81F4 copies its weak pointer into a
     * temporary for the call (0x800C8244). The owner must be alive: the constructor uses the
     * results of its three lock() calls without a null check (it reads the word at 0x30 at
     * 0x800C1844; CharaColliBody's constructor reads the position and rotation). arg0 and arg1
     * are passed on unchanged to CharaColliBody's constructor, whose comment covers their types. */
    CharaColliBodyCharInfo(boost::weak_ptr<CharInfo> owner, const UnkRangeDesc_80037668 *desc,
                           u16 arg0, s16 arg1);
    virtual ~CharaColliBodyCharInfo();

    virtual void SetPosition(const Fn8040Vector3 *position);
    virtual void SetRotation(const UnkRotation3 &rotation);
    virtual void UnkSlot32();
};
CHECK_SIZEOF(CharaColliBodyCharInfo, 0x64);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
