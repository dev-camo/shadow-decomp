#ifndef GAME_COLLISION_CHARACOLLIGENERALCHARINFO_H
#define GAME_COLLISION_CHARACOLLIGENERALCHARINFO_H

#include "Game/Collision/CharaColliGeneral.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneralCharInfo (class name from RTTI, with CharaColliGeneral, CharaColliBaseCharInfo
 * and CharaColliBase as bases): a CharaColliGeneral that follows its owner, as
 * CharaColliBodyCharInfo does for CharaColliBody. The constructor (0x800C3E04) takes the position,
 * the rotation and the rotate order from the owner, and FollowOwner copies the ones that changed;
 * SetPosition and SetRotation do nothing. CharaColliManager::Create allocates 0x6C bytes for it
 * (0x800C82FC). */
class CharaColliGeneralCharInfo : public CharaColliGeneral {
  public:
    /* The owner must be alive: the constructor uses the results of its three lock() calls without a
     * null check. group and id are passed on unchanged to CharaColliGeneral's constructor (see
     * CharaColliBody's constructor for their types). */
    CharaColliGeneralCharInfo(boost::weak_ptr<CharInfo> owner, const Range::RangeDesc *descs,
                              u16 group, u16 id);
    /* Inline (form inferred: the bytes do not tell an empty inline destructor from an implicit
     * one): CharaColliGeneralBone's destructor expands it (0x800C3B04-0x800C3B20), and the
     * out-of-line copy that both vtables use (0x800C3C5C) is the one emitted last in
     * CharaColliGeneralBone's file, which comes first in the link. */
    virtual ~CharaColliGeneralCharInfo() {}

    /* Inline: the copies that the vtables use (0x800C384C and 0x800C3850) are emitted first in
     * CharaColliGeneralBone's file, which comes first in the link. */
    virtual void SetPosition(const Vector3 &position) {}
    virtual void SetRotation(const Angle3 &rotation) {}
    virtual void FollowOwner();
};
CHECK_SIZEOF_GC(CharaColliGeneralCharInfo, 0x6C);
CHECK_SIZEOF_PS2(CharaColliGeneralCharInfo, 0x70);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
