#ifndef GAME_COLLISION_CHARACOLLIGENERALBONE_H
#define GAME_COLLISION_CHARACOLLIGENERALBONE_H

#include "Game/Collision/CharaColliGeneralCharInfo.h"
#include "Game/Motion/MotionControl.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneralBone (class name from RTTI, with CharaColliGeneralCharInfo, CharaColliGeneral,
 * CharaColliBaseCharInfo and CharaColliBase as bases): a CharaColliGeneralCharInfo whose ranges
 * follow nodes of a motion. The constructor (0x800C3B4C) looks up one transform per range, and
 * UpdateBoneTransforms passes each transform's matrix to its range.
 * CharaColliManager::CreateGeneralBone allocates 0x70 bytes for it (0x800C7FAC). */
class CharaColliGeneralBone : public CharaColliGeneralCharInfo {
  public:
    /* motion is the control whose transforms the ranges follow: each range's id is the node id
     * passed to stMtnGetNodeTransform (0x800C3BF4). owner, descs, group and id are passed on
     * unchanged to CharaColliGeneralCharInfo's constructor. */
    CharaColliGeneralBone(boost::weak_ptr<CharInfo> owner, const Range::RangeDesc *descs,
                          _stMtnPlayWork *motion, u16 group, u16 id);
    virtual ~CharaColliGeneralBone();

    virtual void UpdateTransform();
    virtual void UpdateBoundingRadius();
    /* Also places the ranges, first at the owner and then at their bones, and updates the bounding
     * radius. */
    virtual void FollowOwner();
    /* Passes each range the matrix of its transform (behaviour inferred from 0x800C3A18). */
    virtual void UpdateBoneTransforms();

    /* One transform per range, in the order of m_ranges; an entry is null when motion is null or
     * has no node with the range's id, as stMtnGetNodeTransform then returns null (name inferred).
     * The entries point into the motion's nodes, which must outlive this object; the destructor
     * frees only the array. The constructor allocates the array for the 16-bit description count
     * and fills it by walking the whole range list, so that count must fit in a u16 and match the
     * list. UpdateBoneTransforms walks the array alongside m_ranges, so the list must keep the
     * length and order it had in the constructor. A non-null motion must have valid root and node
     * definitions: MotionFindNodeTransform reads the first node's definition before it tests the
     * children. */
    /* 0x6C */ MotionTransform **m_transforms;
};
CHECK_OFFSETOF_GC(CharaColliGeneralBone, m_transforms, 0x6C);
CHECK_SIZEOF_GC(CharaColliGeneralBone, 0x70);
CHECK_SIZEOF_PS2(CharaColliGeneralBone, 0x80);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
