#ifndef GAME_COLLISION_CHARACOLLIMOVEARGS_H
#define GAME_COLLISION_CHARACOLLIMOVEARGS_H

#include "Game/Math/RotateOrder.h"
#include "Game/Math/Geometry.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class CharaColliMoveRecord;

/* Position, rotation and rotate order sampled from a CharaColliMoveRecord by Sample (struct,
 * method, and field names inferred from CharaColliMoveArgs and bodies; constructor at USA (GUPE8P)
 * 0x80094F50, assignment at 0x80094CC0). */
struct CharaColliMovePose {
    /* Samples the current pose of record into this pose (USA (GUPE8P) 0x80333098; defined in
     * CharaColliMoveRecord.cpp). Passes this in ecx in the North American Xbox release
     * (0x157040), where it asserts that record is valid ("target is invalid" in Japanese at
     * 0x461AB8). When record.m_useRange is set and record.m_colli is live, record.m_range must be
     * non-null. */
    void Sample(const CharaColliMoveRecord &record);

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Angle3 m_rotation;
    /* 0x18 */ RotateOrder m_rotateOrder;
};
CHECK_SIZEOF_GC(CharaColliMovePose, 0x1C);

/* The argument of the callbacks that Player::CharaColliMove and Vehicle::CharaColliMove call
 * (type name from the RTTI strings of the callback binders, e.g. USA (GUPE8P) 0x804B1440 and
 * 0x804CD0D8; field names inferred from callbacks and Impl::Update). Its constructor (0x80094F04)
 * clears m_record, default-constructs m_owner, m_currentPose and m_prevPose; its destructor
 * (0x80094E08) destroys m_owner. */
struct CharaColliMoveArgs {
    CharaColliMoveArgs() : m_record(0) {}

    /* 0x00 */ CharaColliMoveRecord *m_record;
    /* 0x04 */ boost::shared_ptr<CharInfo> m_owner;
    /* 0x0C */ CharaColliMovePose m_currentPose;
    /* 0x28 */ CharaColliMovePose m_prevPose;
};
CHECK_SIZEOF_GC(CharaColliMoveArgs, 0x44);

/* The callback that Player::CharaColliMove and Vehicle::CharaColliMove store (typedef name
 * inferred). Its destructor (USA 0x8007FC44) and assignment (0x80094738) are the instances of the
 * function1 template. */
typedef boost::function1<void, CharaColliMoveArgs &> CharaColliMoveCallback;
CHECK_SIZEOF(CharaColliMoveCallback, 0xC);

#endif
