#ifndef GAME_PLAYERMOTIONEVENTARGS_H
#define GAME_PLAYERMOTIONEVENTARGS_H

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
struct CollisionResult;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PlayerBase;

/* The callback binders name this type in RTTI (e.g. Player::Behavior::WallHang's collision
 * callback at USA (GUPE8P) 0x80091528 and WallJump's at 0x80092500). Constructed at USA (GUPE8P)
 * 0x80099014 and destroyed at 0x80098FB8 in PlayerCharaColli.cpp. */
struct CollisionEventArgs {
    /* 0x0 */ boost::shared_ptr<PlayerBase> field_0x0;
    /* 0x8 */ SonicteamUSA::System::Collision::CollisionResult *field_0x8;
    /* 0xC */ boost::weak_ptr<CharInfo> field_0xC;
};
CHECK_SIZEOF(CollisionEventArgs, 0x14);
CHECK_OFFSETOF(CollisionEventArgs, field_0x8, 0x8);
CHECK_OFFSETOF(CollisionEventArgs, field_0xC, 0xC);

typedef boost::function1<void, CollisionEventArgs &> CollisionEventCallback;
CHECK_SIZEOF(CollisionEventCallback, 0xC);

/* The callback binders name this type in RTTI. The event loop copies the halfword id and payload
 * pointer into a temporary before dispatch; member names and this accessed view are inferred. */
struct MotionEventArgs {
    MotionEventArgs(u16 id, void *data) : field_0x0(id), field_0x4(data) {}

    /* 0x0 */ u16 field_0x0;
    /* 0x4 */ void *field_0x4;
};
/* Checks the accessed view; the full event extent remains unknown. */
CHECK_SIZEOF(MotionEventArgs, 0x8);

typedef boost::function1<void, MotionEventArgs &> MotionEventCallback;
CHECK_SIZEOF(MotionEventCallback, 0xC);

/* The argument of the callbacks that Player::Shadow::ShadowMotion's IK targets call (type name from
 * the RTTI of the callback binders). The target code builds it on the stack from the motion
 * node it is processing and the vector that receives the target position; member names and this
 * accessed view are inferred. */
struct IKEventArgs {
    /* 0x0 */ _stMtnCallbackParam *field_0x0;
    /* 0x4 */ Vector3 *field_0x4;
};
CHECK_SIZEOF(IKEventArgs, 0x8);

typedef boost::function1<void, IKEventArgs &> IKEventCallback;
CHECK_SIZEOF(IKEventCallback, 0xC);

} // namespace Player

#endif
