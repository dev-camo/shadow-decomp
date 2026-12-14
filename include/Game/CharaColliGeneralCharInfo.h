#ifndef GAME_CHARACOLLIGENERALCHARINFO_H
#define GAME_CHARACOLLIGENERALCHARINFO_H

#include "Game/CharaColliGeneral.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneralCharInfo (class name from RTTI, with CharaColliGeneral, CharaColliBaseCharInfo
 * and CharaColliBase as bases): a CharaColliGeneral that follows its owner, as
 * CharaColliBodyCharInfo does for CharaColliBody. The constructor (0x800C3E04) takes the position,
 * the rotation and the word at 0x30 from the owner, and UnkSlot32 copies the ones that changed;
 * SetPosition and SetRotation do nothing. A creator allocates 0x6C bytes for it (0x800C82FC) and
 * constructs it directly. */
class CharaColliGeneralCharInfo : public CharaColliGeneral {
  public:
    /* The owner must be alive: the constructor uses the results of its three lock() calls without
     * a null check. arg0 and arg1 are passed on unchanged to CharaColliGeneral's constructor
     * (see CharaColliBody's constructor for their types). */
    CharaColliGeneralCharInfo(boost::weak_ptr<CharInfo> owner, const UnkRangeDesc_80037668 *descs,
                              u16 arg0, s16 arg1);
    /* Inline (form inferred: the bytes do not tell an empty inline destructor from an implicit
     * one): CharaColliGeneralBone's destructor expands it (0x800C3B04-0x800C3B20), and the
     * out-of-line copy that both vtables use (0x800C3C5C) is the one emitted last in
     * CharaColliGeneralBone's file, which comes first in the link. */
    virtual ~CharaColliGeneralCharInfo() {}

    /* Inline: the copies that the vtables use (0x800C384C and 0x800C3850) are emitted first in
     * CharaColliGeneralBone's file, which comes first in the link. */
    virtual void SetPosition(const Fn8040Vector3 *position) {}
    virtual void SetRotation(const UnkRotation3 &rotation) {}
    virtual void UnkSlot32();
};
CHECK_SIZEOF(CharaColliGeneralCharInfo, 0x6C);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
