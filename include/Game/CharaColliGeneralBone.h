#ifndef GAME_CHARACOLLIGENERALBONE_H
#define GAME_CHARACOLLIGENERALBONE_H

#include "Game/CharaColliGeneralCharInfo.h"
#include "Game/MotionControl.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneralBone (class name from RTTI, with CharaColliGeneralCharInfo, CharaColliGeneral,
 * CharaColliBaseCharInfo and CharaColliBase as bases): a CharaColliGeneralCharInfo whose ranges
 * follow nodes of a motion. The constructor (0x800C3B4C) looks up one transform per range, and
 * UnkSlot34 passes each transform's matrix to its range. CharaColliManager::CreateGeneralBone
 * allocates 0x70 bytes for it (0x800C7FAC). */
class CharaColliGeneralBone : public CharaColliGeneralCharInfo {
  public:
    /* motion is the control whose transforms the ranges follow: each range's word at 0x20 is the
     * node id passed to stMtnGetNodeTransform (0x800C3BF4). owner, descs, arg0 and arg1 are passed
     * on unchanged to CharaColliGeneralCharInfo's constructor. */
    CharaColliGeneralBone(boost::weak_ptr<CharInfo> owner, const UnkRangeDesc_80037668 *descs,
                          _stMtnPlayWork *motion, u16 arg0, u16 arg1);
    virtual ~CharaColliGeneralBone();

    virtual void UnkSlot29();
    virtual void UnkSlot31();
    virtual void UnkSlot32();
    /* Passes each range the matrix of its transform (behaviour inferred from 0x800C3A18). */
    virtual void UnkSlot34();

    /* One transform per range, in the order of m_ranges; an entry is null when motion is null or
     * has no node with the range's id, as stMtnGetNodeTransform then returns null (name inferred).
     * The entries point into the motion's nodes, which must outlive this object; the destructor
     * frees only the array. The constructor allocates the array for the 16-bit description count
     * and fills it by walking the whole range list, so that count must fit in a u16 and match the
     * list. UnkSlot34 walks the array alongside m_ranges, so the list must keep the length and
     * order it had in the constructor. A non-null motion must have valid root and node definitions:
     * MotionFindNodeTransform reads the first node's definition before it tests the children. */
    /* 0x6C */ MotionTransform **m_transforms;
};
CHECK_OFFSETOF(CharaColliGeneralBone, m_transforms, 0x6C);
CHECK_SIZEOF(CharaColliGeneralBone, 0x70);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
