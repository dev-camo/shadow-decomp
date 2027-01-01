#ifndef GAME_COMMON_PICKUPCHARINFO_H
#define GAME_COMMON_PICKUPCHARINFO_H

#include "Game/System/Callback.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CharCommandUnit;
class Target;

/* PickupCharInfo (class name from RTTI, with CharInfo as its only base): the 0x80-byte character
 * info of an object that the player can pick up (inferred from the commands its owners handle). Its
 * constructor (0x801E4368) passes arg0 to the CharInfo constructor, sets the vtable, constructs the
 * members and stores a new CharCommandUnit in the pointer at 0x64 (an empty pointer when the
 * allocation fails). The HEALING_UNIT gadget keeps one in a shared pointer. */
class PickupCharInfo : public CharInfo {
  public:
    /* PickupCharInfo::SetGrabPositionArgs (name from the RTTI string of a handler bound to
     * it): what the grab position handler at 0x74 receives. This view declares only the word that
     * the HEALING_UNIT gadget's handler reads, a pointer to the matrix it copies (the rest of the
     * record, if any, is not recovered, so the size check below covers this view only). */
    struct SetGrabPositionArgs {
        /* 0x0 */ const Matrix34 *m_matrix;
    };

    /* The handler at 0x74 (name inferred). */
    typedef boost::function1<void, SetGrabPositionArgs &> SetGrabPositionHandler;

    PickupCharInfo(Id id);
    /* Defined elsewhere (0x801E429C). */
    virtual ~PickupCharInfo();
    /* The override at 0x801E424C. */
    virtual void ReceiveCommand(CharCommand *command);

    /* Moves the target to position (Target::SetPosition). Requires m_target and position to be
     * non-null (0x801E413C; the name and the pointer spelling are inferred). */
    void SetTargetPosition(const Vector3 *position);
    /* Stores in m_target a target for owner with flags, PickUp and LookAt, then sets the target's
     * range. Requires Target::Create to return a non-null target, because the range is set without
     * a test (0x801E4160; the names and the const reference are inferred). */
    void CreateTarget(const boost::weak_ptr<CharInfo> &owner, float range, int flags);
    /* Passes matrix to the grab position handler when one is set (0x801E41C4). The name is inferred
     * from the handler's argument, SetGrabPositionArgs, and so is the const. */
    void SetGrabPosition(const Matrix34 *matrix);

    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
    /* 0x6C */ boost::shared_ptr<Target> m_target;
    /* 0x74 */ CallbackSlot<void, SetGrabPositionArgs &> m_grabHandler;
};
CHECK_SIZEOF_GC(PickupCharInfo, 0x80);
CHECK_SIZEOF_PS2(PickupCharInfo, 0xA0);
CHECK_SIZEOF(PickupCharInfo::SetGrabPositionArgs, 0x4);

#endif
