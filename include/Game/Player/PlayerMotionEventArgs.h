#ifndef GAME_PLAYER_PLAYERMOTIONEVENTARGS_H
#define GAME_PLAYER_PLAYERMOTIONEVENTARGS_H

#include "Game/Motion/MotionEventId.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
struct Vector3;
struct _stMtnCallbackParam;

namespace SonicteamUSA {
namespace System {
namespace Collision {
class CollisionResult;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PlayerBase;

/* What a player's collision reports to the behaviours (PlayerBase::m_collisionEventHandler): the
 * player, what it has hit, and the character that it has hit, if there is one. Type name from the
 * RTTI of the callback binders, for example that of Player::Behavior::WallHang; the member names
 * are inferred. MoveWithCollision fills it in. */
struct CollisionEventArgs {
    /* 0x0 */ boost::shared_ptr<PlayerBase> player;
    /* 0x8 */ SonicteamUSA::System::Collision::CollisionResult *result;
    /* 0xC */ boost::weak_ptr<CharInfo> charInfo;
};
CHECK_SIZEOF(CollisionEventArgs, 0x14);
CHECK_OFFSETOF(CollisionEventArgs, result, 0x8);
CHECK_OFFSETOF(CollisionEventArgs, charInfo, 0xC);

typedef boost::function1<void, CollisionEventArgs &> CollisionEventCallback;
CHECK_SIZEOF(CollisionEventCallback, 0xC);

/* An event of the player's motion, as PlayerMotion::DispatchMotionEvents reports it to the
 * behaviours (PlayerBase::m_motionEventHandler). The payload depends on the event. Type name from
 * the RTTI of the callback binders; the member names are inferred. */
struct MotionEventArgs {
    MotionEventArgs(u16 id, void *data) : eventId(id), payload(data) {}

    /* 0x0 */ u16 eventId; /* MotionEventId */
    /* 0x4 */ void *payload;
};
CHECK_SIZEOF(MotionEventArgs, 0x8);

/* What a motion of the player has come to: the int that the data of MOTION_EVENT_ATTRIBUTE starts
 * with. The names are inferred from the motions that have these events and from the handlers. */
enum MotionAttribute {
    MOTION_ATTRIBUTE_ACTION = 1,         /* the hands have the object, or a blow is over */
    MOTION_ATTRIBUTE_RELEASE_OBJECT = 3, /* the hands let go of the object that is thrown */
    MOTION_ATTRIBUTE_STEP = 4,
    MOTION_ATTRIBUTE_LANDING = 5,
    MOTION_ATTRIBUTE_SKATING_STEP = 6
};

typedef boost::function1<void, MotionEventArgs &> MotionEventCallback;
CHECK_SIZEOF(MotionEventCallback, 0xC);

/* The argument of the callbacks that PlayerMotion::SetIKTarget takes: the node that the motion
 * control is working on, and the position that the callback has to give. Type name from the RTTI of
 * the callback binders; the member names are inferred. */
struct IKEventArgs {
    /* 0x0 */ _stMtnCallbackParam *param;
    /* 0x4 */ Vector3 *targetPosition;
};
CHECK_SIZEOF(IKEventArgs, 0x8);

typedef boost::function1<void, IKEventArgs &> IKEventCallback;
CHECK_SIZEOF(IKEventCallback, 0xC);

} // namespace Player

#endif
