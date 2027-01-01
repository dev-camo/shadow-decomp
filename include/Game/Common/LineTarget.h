#ifndef GAME_COMMON_LINETARGET_H
#define GAME_COMMON_LINETARGET_H

#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

/* LineTarget (class name from the RTTI record at 0x805E8CF8, with Target as its base): the
 * 0x50-byte object that Create makes. Its constructor (0x801E2D18) runs Target's constructor at
 * 0x801E7490, sets the vtable at 0x8053D86C and default-constructs the segment at 0x38. */
class LineTarget : public Target {
  public:
    /* Creates a LineTarget for the character info, enters it in the target manager and returns it
     * (name inferred). When the allocation fails, the null pointer goes to AddTarget, which reads
     * the target's flags without a null test (0x801E7B0C). The reference comes from the North
     * American Xbox release, which passes one word for info (0x584F1). */
    static boost::shared_ptr<LineTarget> Create(const boost::weak_ptr<CharInfo> &info, int flags);
    /* The deleter of the shared pointers that Create returns, like Target::Delete. */
    static void Delete(LineTarget *target);

    LineTarget(const boost::weak_ptr<CharInfo> &info, int flags);
    /* Also stores the point, which lies on the segment, in m_position. */
    virtual Vector3 GetClosestPoint(const Vector3 *point);
    virtual ~LineTarget();

    /* Name inferred. Passing the segment by reference is inferred: the bytes pass its address. */
    void SetSegment(const Sonicteam::System::Geometry::Line &segment);

    /* The TurnOver gadget sets the segment between two frames of its model. */
    /* 0x38 */ Sonicteam::System::Geometry::Line m_segment;
};
CHECK_SIZEOF_GC(LineTarget, 0x50);
CHECK_SIZEOF_PS2(LineTarget, 0x70);

#endif
